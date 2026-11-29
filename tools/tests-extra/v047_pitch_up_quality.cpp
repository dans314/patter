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
// one tap at 1/8 (0.25 s), pitched up; a 220 Hz tone: how much of the echo is at the right pitch
static double purity(const char *path, double semis, double grain)
{
    void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(path);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    Inst I = make(48000, 256);
    char m[400]; std::snprintf(m, sizeof m, "pat 0 4 4 1 1 0.5 0 %g 0 0 1 0.5 0 2000 0.2 1 1 0 0 0.5 0 0 1 0 0.3 0 0 0 0 0.3 0.5", semis); I.tb->send(I.p, m);
    EventList e; e.param(0, 1, 1.0); e.param(0, 3, 0); e.param(0, 403, grain);
    auto y = I.run(48000 * 2, [](int i) { return i < 48000 ? (float)(0.4 * std::sin(2 * 3.14159265 * 220 * i / 48000.0)) : 0.f; }, &e, 256); I.kill();
    const double f = 220 * std::pow(2, semis / 12);
    auto g = [&](double fq) { double s1 = 0, s2 = 0, c = 2 * std::cos(2 * 3.14159265 * fq / 48000); for (int i = 18000; i < 42000; ++i) { const double s0 = y[(size_t)i * 2] + c * s1 - s2; s2 = s1, s1 = s0; } return s1 * s1 + s2 * s2 - c * s1 * s2; };
    double all = 0; for (int i = 18000; i < 42000; ++i) all += y[(size_t)i * 2] * y[(size_t)i * 2];
    return g(f) / (all * 24000 / 2 + 1e-12); // share of the echo at the target pitch
}
int main(int, char **argv)
{
    for (double st : {12.0, 24.0}) for (double gr : {12.0, 40.0, 80.0})
        std::printf("+%2.0f st, Grain %2.0f ms: at the right pitch  v0.4.6 %3.0f %%   now %3.0f %%\n", st, gr, 100 * purity(argv[1], st, gr), 100 * purity(argv[2], st, gr));
}
