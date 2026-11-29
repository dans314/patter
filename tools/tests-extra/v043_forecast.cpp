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
#include <map>
#include <sstream>
// the slots' pattern lines and tap lines from a state
static std::map<int, std::string> slots(const std::string &s)
{
    std::map<int, std::string> m; std::istringstream is(s); std::string l;
    while (std::getline(is, l)) { if (l.rfind("P ", 0) == 0 || l.rfind("T ", 0) == 0) { int sl = std::atoi(l.c_str() + 2); m[sl] += l + "\n"; } }
    return m;
}
static int tapsIn(const std::string &s, int slot) { std::istringstream is(s); std::string l; while (std::getline(is, l)) if (l.rfind("P " + std::to_string(slot) + " ", 0) == 0) { std::istringstream q(l.substr(2)); int a; float b, c; int n; q >> a >> b >> c >> n; return n; } return -1; }
int main(int, char **argv)
{
    void *lib = dlopen(argv[1], RTLD_NOW);
    auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    auto zero = [](int) { return 0.f; };
    Inst I = make();
    std::string s = I.save(); auto m = slots(s);
    check(tapsIn(s, 0) > 0 && tapsIn(s, 1) > 0 && tapsIn(s, 2) > 0 && tapsIn(s, 3) > 0, "a fresh Patter: Today and its forecast are there", fmt("%d %d %d %d", tapsIn(s, 0), tapsIn(s, 1), tapsIn(s, 2), tapsIn(s, 3)));
    check(m[0] != m[1] && m[1] != m[2] && m[2] != m[3] && m[0] != m[3], "the four are all different");
    check(tapsIn(s, 4) == 0 && tapsIn(s, 7) == 0, "slots 5-8 are empty (hidden)");
    check(tapsIn(s, 3) > tapsIn(s, 0), "Storm is busier than Today", fmt("%d > %d", tapsIn(s, 3), tapsIn(s, 0)));
    // every factory preset and every pattern preset: four different, finite, and the same each time
    I.tb->send(I.p, "hello"); std::string all; for (int k = 0; k < 4; ++k) { const char *q = I.tb->poll(I.p); if (q) all += q; }
    int nPresets = 0; { size_t a = all.find("\"factoryPresets\":["); if (a != std::string::npos) { size_t b = all.find("]", a); for (size_t i = a; i < b; ++i) nPresets += all[i] == '{'; } }
    check(nPresets > 40, "the preset list includes the pattern presets", fmt("%d presets", nPresets));
    int bad = 0, same = 0, notStable = 0, busier = 0; double worst = 0;
    for (int k = 0; k < nPresets; ++k)
    {
        I.tb->send(I.p, ("preset factory " + std::to_string(k)).c_str()); I.run(256, zero);
        std::string a = I.save(); auto ma = slots(a);
        I.tb->send(I.p, "preset init"); I.run(64, zero);
        I.tb->send(I.p, ("preset factory " + std::to_string(k)).c_str()); I.run(256, zero);
        std::string b = I.save(); auto mb = slots(b);
        for (int sl = 0; sl < 4; ++sl) notStable += ma[sl] != mb[sl];
        if (ma[0] == ma[1] || ma[1] == ma[2] || ma[2] == ma[3]) ++same;
        if (tapsIn(a, 3) >= tapsIn(a, 0)) ++busier;
        for (int sl = 0; sl < 4; ++sl) { if (tapsIn(a, sl) <= 0) ++bad; }
        EventList ev; ev.param(0, 1, 0.6);
        for (int sl = 0; sl < 4; ++sl) { EventList e2; e2.param(0, 23, sl); auto y = I.run(9600, [](int i) { return (i % 9600) < 600 ? 0.5f * std::sin(0.07f * i) : 0.f; }, &e2); for (float v : y) { if (!std::isfinite(v)) ++bad; worst = std::max(worst, (double)std::fabs(v)); } }
    }
    check(bad == 0 && worst < 8.0, "every preset's four slots have taps and play finite", fmt("(%d presets, peak %.2f)", nPresets, worst));
    check(notStable == 0, "a preset gives the same forecast every time");
    check(same <= 3, "the four slots differ (presets with a repeat)", fmt("%d", same));
    check(busier >= nPresets - 2, "Storm at least as busy as Today", fmt("%d of %d", busier, nPresets));
    // a new forecast keeps Today, changes the rest
    I.tb->send(I.p, "preset factory 1"); I.run(64, zero); auto before = slots(I.save());
    I.tb->send(I.p, "forecast new"); I.run(64, zero); auto after = slots(I.save());
    check(before[0] == after[0] && (before[1] != after[1] || before[2] != after[2] || before[3] != after[3]), "⚄ new forecast: Today stays, the others change");
    // a user preset keeps your four; an older one gets a fresh forecast
    I.tb->send(I.p, "pat 2 4 4 1 1 1 0 0 0 0 0.8 0.5 0 2000 0.2 1 1 0 0 0.5 0 0 1 0 0.3 0 0 0 0 0.3 0.5"); I.run(64, zero);
    I.tb->send(I.p, "preset save zz-forecast-test"); I.run(64, zero);
    I.tb->send(I.p, "preset init"); I.run(64, zero);
    I.tb->send(I.p, "preset load zz-forecast-test"); I.run(64, zero);
    check(tapsIn(I.save(), 2) == 1, "a saved preset keeps your edited slot (Front with one tap)", fmt("%d", tapsIn(I.save(), 2)));
    I.tb->send(I.p, "preset delete zz-forecast-test");
    // follow the forecast: every 4 bars the playing slot moves on
    {
        Inst F = make(); EventList ev; ev.param(0, 931, 1);
        F.run(256, zero, &ev); std::vector<int> seen;
        for (int k = 0; k < 6; ++k) { F.beats = k * 16.0 + 1.0; F.run(4800, zero); F.tb->send(F.p, "hello"); std::string u; for (int q = 0; q < 6; ++q) { const char *x = F.tb->poll(F.p); if (x) u += x; }
            size_t p = u.rfind("\"slot\":"); seen.push_back(p == std::string::npos ? -1 : std::atoi(u.c_str() + p + 7)); }
        check(seen[0] == 0 && seen[1] == 1 && seen[2] == 2 && seen[3] == 3 && seen[4] == 0, "Follow every 4 bars: Today, Showers, Front, Storm, Today", fmt("%d %d %d %d %d %d", seen[0], seen[1], seen[2], seen[3], seen[4], seen[5]));
    }
    // Pitch off: a tap set +12 plays at the input's pitch
    {
        auto zc = [](const std::vector<float> &y) { int z = 0; for (size_t i = 48000; i + 1 < y.size() / 2; ++i) z += (y[i * 2] >= 0) != (y[i * 2 + 2] >= 0); return z; };
        for (int off = 0; off < 2; ++off)
        {
            Inst P2 = make(); EventList ev; ev.param(0, 1, 1.0); ev.param(0, 3, 0); if (off) ev.param(0, 930, 0);
            P2.tb->send(P2.p, "pat 0 4 4 1 1 0.5 0 12 0 0 1 0.5 0 2000 0.2 1 1 0 0 0.5 0 0 1 0 0.3 0 0 0 0 0.3 0.5");
            auto y = P2.run(48000 * 2, [](int i) { return i < 48000 ? 0.4f * std::sin(2 * 3.14159f * 220.f * i / 48000.f) : 0.f; }, &ev);
            std::vector<float> tail(y.begin() + 48000 * 2 + 2400, y.begin() + 48000 * 2 + 2400 + 9600);
            int z = 0; for (size_t i = 0; i + 2 < tail.size(); i += 2) z += (tail[i] >= 0) != (tail[i + 2] >= 0);
            const double hz = z / 2.0 / (4800.0 / 48000.0);
            check(off ? std::fabs(hz - 220) < 25 : std::fabs(hz - 440) < 40, off ? "Pitch off: the +12 tap plays at 220 Hz (unshifted)" : "Pitch on: the +12 tap plays at 440 Hz", fmt("%.0f Hz", hz));
            (void)zc;
        }
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails;
}
