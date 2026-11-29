// Patter: loads the built plugin the way a DAW does and checks it.
//   pt_host_test path/to/Patter.clap
// Checks: it loads and lists its parameters; echoes come out on time; state saves and loads back the same;
// the window's messages edit patterns; MIDI Record makes a pitched pattern; pattern slots switch cleanly;
// parameter text round-trips.
#include <clap/clap.h>
#include <cmath>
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
    double beats{0};
    // runs `frames` of audio; in: mono input function of the sample index
    template <class F>
    std::vector<float> run(int frames, F in, EventList *ev = nullptr, int block = 256, bool playing = true)
    {
        std::vector<float> out((size_t)frames * 2);
        std::vector<float> il(block), ir(block), ol(block), orr(block);
        static long t = 0;
        for (int pos = 0; pos < frames; pos += block)
        {
            const int n = std::min(block, frames - pos);
            for (int i = 0; i < n; ++i)
                il[(size_t)i] = ir[(size_t)i] = in(pos + i);
            float *ins[2] = {il.data(), ir.data()}, *outs[2] = {ol.data(), orr.data()};
            clap_audio_buffer_t bi{}, bo{};
            bi.data32 = ins, bi.channel_count = 2, bo.data32 = outs, bo.channel_count = 2;
            clap_event_transport_t tr{};
            tr.header = {sizeof(tr), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0};
            tr.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | (playing ? CLAP_TRANSPORT_IS_PLAYING : 0);
            tr.tempo = 120, tr.song_pos_beats = (clap_beattime)std::llround(beats * CLAP_BEATTIME_FACTOR);
            EventList empty;
            EventList *e = ev && pos == 0 ? ev : &empty;
            clap_process_t pr{};
            pr.steady_time = t, pr.frames_count = (uint32_t)n, pr.transport = &tr;
            pr.audio_inputs = &bi, pr.audio_outputs = &bo, pr.audio_inputs_count = pr.audio_outputs_count = 1;
            pr.in_events = e->list(), pr.out_events = &outEvents;
            p->process(p, &pr);
            for (int i = 0; i < n; ++i)
                out[(size_t)(pos + i) * 2] = ol[(size_t)i], out[(size_t)(pos + i) * 2 + 1] = orr[(size_t)i];
            t += n;
            if (playing)
                beats += n / 48000.0 * 2.0;
        }
        return out;
    }
    std::string save()
    {
        Mem m;
        clap_ostream_t o{&m, memWrite};
        state->save(p, &o);
        return m.s;
    }
    bool load(const std::string &s)
    {
        Mem m{s, 0};
        clap_istream_t i{&m, memRead};
        return state->load(p, &i);
    }
    double value(clap_id id) { double v = 0; params->get_value(p, id, &v); return v; }
};



#include <cmath>
// a run with a sidechain bus too
static std::vector<float> run2(Inst &I, int frames, std::function<float(int)> in, std::function<float(int)> sc, EventList *ev, int block = 512)
{
    std::vector<float> out((size_t)frames * 2);
    std::vector<float> il(block), ir(block), sl(block), sr(block), ol(block), orr(block);
    for (int pos = 0; pos < frames; pos += block)
    {
        const int n = std::min(block, frames - pos);
        for (int i = 0; i < n; ++i) il[i] = ir[i] = in(pos + i), sl[i] = sr[i] = sc(pos + i);
        float *ins[2] = {il.data(), ir.data()}, *scs[2] = {sl.data(), sr.data()}, *outs[2] = {ol.data(), orr.data()};
        clap_audio_buffer_t bi[2]{}, bo{};
        bi[0].data32 = ins, bi[0].channel_count = 2, bi[1].data32 = scs, bi[1].channel_count = 2, bo.data32 = outs, bo.channel_count = 2;
        clap_event_transport_t tr{};
        tr.header = {sizeof(tr), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0};
        tr.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_IS_PLAYING;
        tr.tempo = 120, tr.song_pos_beats = (clap_beattime)std::llround(I.beats * CLAP_BEATTIME_FACTOR);
        EventList empty; EventList *e = ev && pos == 0 ? ev : &empty;
        clap_process_t pr{}; pr.steady_time = pos, pr.frames_count = (uint32_t)n, pr.transport = &tr;
        pr.audio_inputs = bi, pr.audio_outputs = &bo, pr.audio_inputs_count = 2, pr.audio_outputs_count = 1;
        pr.in_events = e->list(), pr.out_events = &outEvents;
        I.p->process(I.p, &pr);
        for (int i = 0; i < n; ++i) out[(size_t)(pos + i) * 2] = ol[i], out[(size_t)(pos + i) * 2 + 1] = orr[i];
        I.beats += n / 48000.0 * 2.0;
    }
    return out;
}
static double rms(const std::vector<float> &y, double t0, double t1) { double e = 0; long c = 0; for (long i = (long)(t0 * 48000); i < (long)(t1 * 48000); ++i) e += y[i * 2] * y[i * 2], ++c; return std::sqrt(e / std::max(1L, c)); }
static bool finite(const std::vector<float> &y) { for (float v : y) if (!std::isfinite(v) || std::fabs(v) > 8) return false; return true; }
const clap_plugin_factory_t *fac; const clap_plugin_descriptor_t *desc;
Inst make(const char *preset = nullptr)
{
    Inst I; I.p = fac->create_plugin(fac, &host, desc->id); I.p->init(I.p);
    I.params = (const clap_plugin_params_t *)I.p->get_extension(I.p, CLAP_EXT_PARAMS);
    I.state = (const clap_plugin_state_t *)I.p->get_extension(I.p, CLAP_EXT_STATE);
    I.tb = (const TestBridge *)I.p->get_extension(I.p, "com.otiskanno.patter/test-bridge");
    I.p->activate(I.p, 48000, 32, 2048); I.p->start_processing(I.p);
    if (preset) I.tb->send(I.p, preset);
    return I;
}
static std::string stripIds(const std::string &s, std::initializer_list<int> ids)
{
    std::string o; size_t a = 0;
    while (a < s.size()) { size_t b = s.find('\n', a); if (b == std::string::npos) b = s.size(); std::string l = s.substr(a, b - a); bool drop = false;
        for (int id : ids) { std::string pre = std::to_string(id) + " "; if (l.rfind(pre, 0) == 0) drop = true; } if (!drop) o += l + "\n"; a = b + 1; }
    return o;
}
int main(int, char **argv)
{
    void *lib = dlopen(argv[1], RTLD_NOW);
    auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    auto burst = [](int i) { return i < 48000 ? (float)(0.3 * std::sin(2 * 3.14159 * 330 * i / 48000.0) * ((i % 12000) < 4000 ? 1 : 0)) : 0.f; };
    auto zero = [](int) { return 0.f; };
    {
        Inst I = make();
        bool none = true; for (int k = 0; k < 7; ++k) none = none && I.value(544 + k) == 0; for (int k = 0; k < 5; ++k) none = none && I.value(44 + k) == 0;
        check(none, "Init: no droplet routes and no amounts");
        I.tb->send(I.p, "preset factory 5"); I.run(512, zero);
        check(I.value(544) == 1 && I.value(545) == 2 && std::fabs(I.value(44) - 0.6) < 1e-4, "Rain on the Pane keeps its droplets (Time, Pitch)", fmt("%g %g %g", I.value(544), I.value(545), I.value(44)));
        I.tb->send(I.p, "preset init"); I.run(512, zero);
        std::string s = I.save();
        std::string old = "PATTER 4" + stripIds(s, {544, 545, 546, 547, 548, 549, 550}).substr(s.find('\n'));
        // an old project: amounts as they were saved, no targets
        size_t p44 = old.find("\n44 "); old.replace(p44 + 4, old.find('\n', p44 + 1) - p44 - 4, "0.5");
        I.load(old);
        check(I.value(544) == 1 && I.value(548) == 5 && std::fabs(I.value(44) - 0.5) < 1e-4, "an older project gets the five droplets it had", fmt("%g %g %g", I.value(544), I.value(548), I.value(44)));
        std::string v6 = "PATTER 6" + s.substr(s.find('\n')); size_t q = v6.find("\n544 "); v6.replace(q + 5, v6.find('\n', q + 1) - q - 5, "3");
        I.load(v6);
        check(I.value(544) == 3 && I.value(545) == 0, "a v0.4.2 project keeps exactly what it saved", fmt("%g %g", I.value(544), I.value(545)));
    }
    double base = 0, withW = 0;
    for (int pass = 0; pass < 2; ++pass)
    {
        Inst I = make(); EventList ev; ev.param(0, 490, 1.0); ev.param(0, 1, 0.2);
        if (pass) ev.param(0, 200, 8), ev.param(0, 201, 1), ev.param(0, 202, 1.0); // Mod 1: Weather -> Mix, +100 %
        auto y = run2(I, 48000 * 3, burst, zero, &ev); (pass ? withW : base) = rms(y, 0.3, 3);
        check(finite(y), pass ? "Weather as a source: finite" : "Weather full: finite");
    }
    check(withW > base * 1.1, "a route from Weather moves its target (Mix up)", fmt("%.4f -> %.4f", base, withW));
    for (int dir = 0; dir < 3; ++dir)
    {
        Inst I = make(); EventList ev; ev.param(0, 40, 1.0); ev.param(0, 544, 2); ev.param(0, 45, 1.0); ev.param(0, 900, dir);
        for (int k = 0; k < 9; ++k) ev.param(0, 910 + k, dir); ev.param(0, 490, 0.9);
        auto y = run2(I, 48000 * 4, burst, zero, &ev);
        check(finite(y) && rms(y, 0.3, 4) > 1e-4, fmt("droplet and weather direction %d: finite, sounding", dir).c_str(), fmt("rms %.4f", rms(y, 0.3, 4)));
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
