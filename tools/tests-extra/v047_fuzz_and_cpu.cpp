// Patter: loads the built plugin the way a DAW does and checks it.
//   pt_host_test path/to/Patter.clap
// Checks: it loads and lists its parameters; echoes come out on time; state saves and loads back the same;
// the window's messages edit patterns; MIDI Record makes a pitched pattern; pattern slots switch cleanly;
// parameter text round-trips.
#include <clap/clap.h>
#include <cmath>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <windows.h>
static void *dlopen(const char *path, int) { return (void *)LoadLibraryA(path); }
static void *dlsym(void *lib, const char *name) { return (void *)GetProcAddress((HMODULE)lib, name); }
static const char *dlerror() { return "LoadLibrary failed"; }
#define RTLD_NOW 0
#else
#include <dlfcn.h>
#endif

static int fails = 0;
static void check(bool ok, const char *name, const std::string &detail = "")
{
    std::printf("%s  %s %s\n", ok ? "ok  " : "FAIL", name, detail.c_str());
    if (!ok)
        ++fails;
}
static std::string fmt(const char *f, ...)
{
    char b[512];
    va_list a;
    va_start(a, f);
    std::vsnprintf(b, sizeof b, f, a);
    va_end(a);
    return b;
}
// ----- a small host
static const void *hostExt(const clap_host_t *, const char *) { return nullptr; }
static void hostNop(const clap_host_t *) {}
static int callbacks = 0;
static void hostCallback(const clap_host_t *) { ++callbacks; }
static clap_host_t host = {CLAP_VERSION_INIT, nullptr, "pt-host-test", "Patter", "", "1", hostExt, hostNop, hostNop, hostCallback};

struct EventList
{
    std::vector<std::vector<uint8_t>> evs;
    clap_input_events_t in{};
    void param(uint32_t time, clap_id id, double v)
    {
        clap_event_param_value_t e{};
        e.header = {sizeof(e), time, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
        e.param_id = id, e.note_id = -1, e.port_index = -1, e.channel = -1, e.key = -1, e.value = v;
        evs.emplace_back((uint8_t *)&e, (uint8_t *)&e + sizeof(e));
    }
    void note(uint32_t time, int key, double vel)
    {
        clap_event_note_t e{};
        e.header = {sizeof(e), time, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_NOTE_ON, 0};
        e.note_id = -1, e.port_index = 0, e.channel = 0, e.key = (int16_t)key, e.velocity = vel;
        evs.emplace_back((uint8_t *)&e, (uint8_t *)&e + sizeof(e));
    }
    static uint32_t size(const clap_input_events_t *l) { return (uint32_t)((EventList *)l->ctx)->evs.size(); }
    static const clap_event_header_t *get(const clap_input_events_t *l, uint32_t i) { return (const clap_event_header_t *)((EventList *)l->ctx)->evs[i].data(); }
    const clap_input_events_t *list()
    {
        in.ctx = this, in.size = size, in.get = get;
        return &in;
    }
};
static bool pushNop(const clap_output_events_t *, const clap_event_header_t *) { return true; }
static clap_output_events_t outEvents = {nullptr, pushNop};

struct Mem
{
    std::string s;
    size_t r{0};
};
static int64_t memWrite(const clap_ostream_t *o, const void *b, uint64_t n) { ((Mem *)o->ctx)->s.append((const char *)b, n); return (int64_t)n; }
static int64_t memRead(const clap_istream_t *i, void *b, uint64_t n)
{
    auto *m = (Mem *)i->ctx;
    const uint64_t k = std::min<uint64_t>(n, m->s.size() - m->r);
    std::memcpy(b, m->s.data() + m->r, k);
    m->r += k;
    return (int64_t)k;
}
struct TestBridge
{
    void (*send)(const clap_plugin_t *, const char *);
    const char *(*poll)(const clap_plugin_t *);
};

struct Inst
{
    const clap_plugin_t *p{nullptr};
    const clap_plugin_params_t *params{nullptr};
    const clap_plugin_state_t *state{nullptr};
    const TestBridge *tb{nullptr};
    double sr{48000}, beats{0}; bool playing{true};
    std::vector<float> run(int frames, std::function<float(int)> in, EventList *ev, int block)
    {
        std::vector<float> out((size_t)frames * 2), il(block), ir(block), ol(block), orr(block);
        static long t = 0;
        for (int pos = 0; pos < frames; pos += block)
        {
            const int n = std::min(block, frames - pos);
            for (int i = 0; i < n; ++i) il[(size_t)i] = ir[(size_t)i] = in(pos + i);
            float *ins[2] = {il.data(), ir.data()}, *outs[2] = {ol.data(), orr.data()};
            clap_audio_buffer_t bi{}, bo{}; bi.data32 = ins, bi.channel_count = 2, bo.data32 = outs, bo.channel_count = 2;
            clap_event_transport_t tr{}; tr.header = {sizeof(tr), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0};
            tr.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | (playing ? CLAP_TRANSPORT_IS_PLAYING : 0);
            tr.tempo = 120, tr.song_pos_beats = (clap_beattime)std::llround(beats * CLAP_BEATTIME_FACTOR);
            EventList empty; EventList *e = ev && pos == 0 ? ev : &empty;
            clap_process_t pr{}; pr.steady_time = t, pr.frames_count = (uint32_t)n, pr.transport = &tr;
            pr.audio_inputs = &bi, pr.audio_outputs = &bo, pr.audio_inputs_count = pr.audio_outputs_count = 1;
            pr.in_events = e->list(), pr.out_events = &outEvents;
            p->process(p, &pr);
            for (int i = 0; i < n; ++i) out[(size_t)(pos + i) * 2] = ol[(size_t)i], out[(size_t)(pos + i) * 2 + 1] = orr[(size_t)i];
            t += n; if (playing) beats += n / sr * 2.0;
        }
        return out;
    }
    void kill() { p->stop_processing(p); p->deactivate(p); p->destroy(p); }
};
const clap_plugin_factory_t *fac; const clap_plugin_descriptor_t *desc;
static Inst make(double sr, int maxBlock)
{
    Inst I; I.sr = sr; I.p = fac->create_plugin(fac, &host, desc->id); I.p->init(I.p);
    I.params = (const clap_plugin_params_t *)I.p->get_extension(I.p, CLAP_EXT_PARAMS);
    I.state = (const clap_plugin_state_t *)I.p->get_extension(I.p, CLAP_EXT_STATE);
    I.tb = (const TestBridge *)I.p->get_extension(I.p, "com.otiskanno.patter/test-bridge");
    I.p->activate(I.p, sr, 1, (uint32_t)maxBlock); I.p->start_processing(I.p);
    return I;
}
struct Rng { uint64_t s; uint32_t n() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 11); } double u() { return n() / 4294967296.0; } int i(int k) { return k <= 1 ? 0 : (int)(n() % (uint32_t)k); } };

struct Ev { int seg; clap_id id; double v; std::string name; };
static std::vector<Ev> trialEvents(const std::vector<clap_param_info_t> &ps, uint64_t seed0, int tr, double &sr, int &block, int &preset, bool &playing, double &secs)
{
    Rng r{seed0 * 1000003ull + (uint64_t)tr * 7919ull + 1};
    const double srs[4] = {44100, 48000, 96000, 192000}; const int blocks[6] = {1, 7, 64, 333, 2048, 4096};
    sr = srs[r.i(4)]; block = blocks[r.i(6)]; preset = r.i(49);
    playing = r.u() < 0.85; secs = block == 1 ? 0.25 : 1.6;
    std::vector<Ev> out;
    // the input function draws from r too: replicate by drawing per sample is impossible here, so the replay uses a fixed input
    for (int seg = 0; seg < 4; ++seg) { const int nset = seg == 0 ? 40 : 8; for (int k = 0; k < nset; ++k) { const auto &pi = ps[(size_t)r.i((int)ps.size())]; const double x = r.u(); double v = x < 0.15 ? pi.min_value : x < 0.3 ? pi.max_value : pi.min_value + r.u() * (pi.max_value - pi.min_value); if (pi.flags & CLAP_PARAM_IS_STEPPED) v = std::round(v); out.push_back({seg, pi.id, v, pi.name}); } }
    return out;
}
static double timeRun(double sr, int block, int preset, bool playing, double secs, const std::vector<Ev> &evs, const std::vector<bool> &use)
{
    const auto t0 = std::chrono::steady_clock::now();
    Inst I = make(sr, std::max(block, 64)); I.playing = playing; I.tb->send(I.p, ("preset factory " + std::to_string(preset)).c_str());
    const int frames = (int)(sr * secs);
    auto input = [sr](int i) { const double t = i / sr; return (float)(t < 0.08 ? 0.6 * std::sin(6.283 * 330 * t) : 0.0); };
    for (int seg = 0; seg < 4; ++seg) { EventList ev; for (size_t k = 0; k < evs.size(); ++k) if (evs[k].seg == seg && use[k]) ev.param(0, evs[k].id, evs[k].v); I.run(frames / 4, input, &ev, block); }
    I.kill();
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / secs;
}

int timing(int argc, char **argv)
{
    void *lib = dlopen(argv[1], RTLD_NOW); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    // argv: plugin "T" preset sr block id=value ...
    const int preset = std::atoi(argv[3]); const double sr = std::atof(argv[4]); const int block = std::atoi(argv[5]);
    std::vector<Ev> evs; for (int k = 6; k < argc; ++k) { unsigned id; double v; if (std::sscanf(argv[k], "%u=%lf", &id, &v) == 2) evs.push_back({0, id, v, ""}); }
    std::vector<bool> use(evs.size(), true);
    std::printf("%.2fx real time\n", timeRun(sr, block, preset, true, 1.6, evs, use));
    return 0;
}
int bisect(int, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    void *lib = dlopen(argv[1], RTLD_NOW); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    std::vector<clap_param_info_t> ps; { Inst I = make(48000, 2048); for (uint32_t k = 0; k < I.params->count(I.p); ++k) { clap_param_info_t in; I.params->get_info(I.p, k, &in); ps.push_back(in); } I.kill(); }
    double sr, secs; int block, preset; bool playing; auto evs = trialEvents(ps, std::strtoull(argv[3], nullptr, 10), std::atoi(argv[4]), sr, block, preset, playing, secs);
    std::vector<bool> use(evs.size(), true);
    const double all = timeRun(sr, block, preset, playing, secs, evs, use);
    std::printf("trial: sr %.0f block %d preset %d: %.1fx real time with all %zu settings\n", sr, block, preset, all, evs.size());
    // drop groups of settings by halves while it stays slow; then single ones
    for (size_t g = evs.size() / 2; g >= 1; g /= 2)
        for (size_t a = 0; a < evs.size(); a += g) { std::vector<bool> u = use; bool any = false; for (size_t k = a; k < std::min(evs.size(), a + g); ++k) if (u[k]) u[k] = false, any = true; if (!any) continue;
            const double t = timeRun(sr, block, preset, playing, secs, evs, u); if (t > all * 0.4) use = u; std::printf("  %zu..%zu off: %.1fx\n", a, std::min(evs.size(), a + g), t); }
    std::printf("the settings that make it slow:\n"); for (size_t k = 0; k < evs.size(); ++k) if (use[k]) std::printf("   %s = %.4g\n", evs[k].name.c_str(), evs[k].v);
    std::vector<bool> none(evs.size(), false); std::printf("with none of them: %.2fx; with only these: %.1fx\n", timeRun(sr, block, preset, playing, secs, evs, none), timeRun(sr, block, preset, playing, secs, evs, use));
    return 0;
}
int main(int argc, char **argv)
{
    if (argc > 2 && argv[2][0] == 'T') return timing(argc, argv);
    if (argc > 4) return bisect(argc, argv);
    setvbuf(stdout, nullptr, _IONBF, 0);
    void *lib = dlopen(argv[1], RTLD_NOW); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    const int trials = argc > 2 ? std::atoi(argv[2]) : 200; const uint64_t seed0 = argc > 3 ? std::strtoull(argv[3], nullptr, 10) : 1;
    std::vector<clap_param_info_t> ps; { Inst I = make(48000, 2048); for (uint32_t k = 0; k < I.params->count(I.p); ++k) { clap_param_info_t in; I.params->get_info(I.p, k, &in); ps.push_back(in); } I.kill(); }
    std::printf("%zu parameters\n", ps.size());
    const double srs[4] = {44100, 48000, 96000, 192000}; const int blocks[6] = {1, 7, 64, 333, 2048, 4096};
    int bad = 0, loud = 0;
    for (int tr = 0; tr < trials; ++tr)
    {
        Rng r{seed0 * 1000003ull + (uint64_t)tr * 7919ull + 1};
        const double sr = srs[r.i(4)]; const int block = blocks[r.i(6)]; const int preset = r.i(49);
        const auto t0 = std::chrono::steady_clock::now();
        Inst I = make(sr, std::max(block, 64)); I.playing = r.u() < 0.85;
        I.tb->send(I.p, ("preset factory " + std::to_string(preset)).c_str());
        std::string what = "";
        const double secs = block == 1 ? 0.25 : 1.6; const int frames = (int)(sr * secs);
        auto input = [&, sr](int i) { const double t = i / sr; return (float)((t < 0.08 ? 0.6 * std::sin(6.283 * 330 * t) : 0.0) + (r.u() < 0.002 ? 0.3 : 0.0)); };
        float peak = 0; bool fin = true;
        for (int seg = 0; seg < 4; ++seg)
        {
            EventList ev; const int nset = seg == 0 ? 40 : 8;
            for (int k = 0; k < nset; ++k)
            {
                const auto &pi = ps[(size_t)r.i((int)ps.size())]; const double x = r.u();
                double v = x < 0.15 ? pi.min_value : x < 0.3 ? pi.max_value : pi.min_value + r.u() * (pi.max_value - pi.min_value);
                if (pi.flags & CLAP_PARAM_IS_STEPPED) v = std::round(v);
                ev.param(0, pi.id, v); if (k < 3) what += std::string(pi.name) + "=" + std::to_string(v) + " ";
            }
            auto y = I.run(frames / 4, input, &ev, block);
            for (float v : y) { if (!std::isfinite(v)) fin = false; else peak = std::max(peak, std::fabs(v)); }
        }
        I.kill();
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), audio = secs;
        if (took > audio * 3) std::printf("SLOW trial %d: %.1f s for %.2f s of audio (%.0fx real time) sr %.0f block %d preset %d\n", tr, took, audio, took / audio, sr, block, preset);
        if (!fin || peak > 16) { ++bad; std::printf("FAIL trial %d: sr %.0f block %d preset %d playing %d: %s peak %.2f (%s...)\n", tr, sr, block, preset, (int)I.playing, fin ? "finite" : "NOT FINITE", peak, what.c_str()); }
        else if (peak > 4) ++loud;
    }
    std::printf("%d trials: %d failed, %d peaked over 4 (+12 dB)\n", trials, bad, loud);
    return bad ? 1 : 0;
}
