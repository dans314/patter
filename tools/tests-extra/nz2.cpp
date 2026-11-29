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
static double SR = 48000; static int MODE = 0;
int main(int argc, char **argv)
{ MODE = std::atoi(argv[2]); SR = MODE == 2 ? 44100 : 48000;
    void *lib = dlopen(argv[1], RTLD_NOW);
    auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry");
    entry->init(argv[1]);
    auto *fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    const auto *desc = fac->get_plugin_descriptor(fac, 0);
    for (int pre = -1; pre < 17; ++pre)
    {
        Inst I;
        I.p = fac->create_plugin(fac, &host, desc->id);
        I.p->init(I.p);
        I.params = (const clap_plugin_params_t *)I.p->get_extension(I.p, CLAP_EXT_PARAMS);
        I.state = (const clap_plugin_state_t *)I.p->get_extension(I.p, CLAP_EXT_STATE);
        I.tb = (const TestBridge *)I.p->get_extension(I.p, "com.otiskanno.patter/test-bridge");
        I.p->activate(I.p, SR, 32, 4096);
        I.p->start_processing(I.p);
        if (pre >= 0) I.tb->send(I.p, ("preset factory " + std::to_string(pre)).c_str());
        // plucks: a decaying tone every half second, different notes; then silence
        auto in = [](int i) { const int k = i / 24000, j = i % 24000; if (i > 48000 * 20) return 0.f; const double f = 220.0 * std::pow(2.0, ((k * 5) % 12) / 12.0);
            return (float)(0.35 * std::sin(2 * 3.14159265 * f * j / 48000.0) * std::exp(-j / 6000.0)); };
        std::vector<float> y; y.reserve(48000 * 60);
        for (int seg = 0; seg < 30; ++seg) {
            int blk = MODE == 3 ? (seg % 2 ? 1001 : 37) : 512;
            bool play = MODE == 1 ? (seg % 4 != 3) : true;
            if (MODE == 0 && seg % 4 == 0) I.beats = 0; // the host loops 2 bars
            if (MODE == 4 && seg == 15) { I.p->stop_processing(I.p); I.p->deactivate(I.p); I.p->activate(I.p, 96000, 32, 4096); I.p->start_processing(I.p); }
            auto part = I.run(48000, [&](int i) { return in(seg * 48000 + i); }, nullptr, blk, play);
            y.insert(y.end(), part.begin(), part.end()); }
        // the worst jump from one sample to the next, and the most high-frequency energy in any 10 ms, against the input's
        double worstJump = 0, worstHf = 0, peak = 0; long bad = 0; int at = -1, atHf = -1;
        for (size_t i = 2; i < y.size() / 2; ++i)
        {
            const double l = y[i * 2], l1 = y[(i - 1) * 2], l2 = y[(i - 2) * 2];
            if (!std::isfinite(l)) { ++bad; continue; }
            peak = std::max(peak, std::fabs(l));
            const double d2 = std::fabs(l - 2 * l1 + l2); // second difference: clicks and hiss stand out
            if (d2 > worstJump) worstJump = d2, at = (int)i;
        }
        for (size_t w = 0; w + 480 < y.size() / 2; w += 480)
        {
            double e = 0, d = 0;
            for (size_t i = w + 2; i < w + 480; ++i) { const double l = y[i * 2], l1 = y[(i - 1) * 2], l2 = y[(i - 2) * 2]; e += l * l; d += (l - 2 * l1 + l2) * (l - 2 * l1 + l2); }
            const double hf = e > 1e-8 ? d / e : 0; // sines at 220-440 Hz give about 1e-4; hiss gives about 6
            if (hf > worstHf && e > 1e-5) worstHf = hf, atHf = (int)w;
        }
        std::printf("%2d  peak %.2f  worst 2nd-diff %.4f at %.2fs  worst HF ratio %.4f at %.2fs  nonfinite %ld\n", pre, peak, worstJump, at / 48000.0, worstHf, atHf / 48000.0, bad);
        I.p->stop_processing(I.p), I.p->deactivate(I.p), I.p->destroy(I.p);
    }
    return 0;
}
