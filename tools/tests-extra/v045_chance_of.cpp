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
struct TapRow { double on, beats, nudge, semi, cents, mode, level, pan, filt, cutoff, reso, length, chance, cond, height, distance; int nl; std::map<int, double> locks; int ratchet; };
static std::map<int, std::vector<TapRow>> parse(const std::string &s)
{
    std::map<int, std::vector<TapRow>> m; std::istringstream is(s); std::string l;
    while (std::getline(is, l))
    {
        if (l.rfind("P ", 0) == 0) { std::istringstream q(l.substr(2)); int sl; q >> sl; m[sl]; continue; }
        if (l.rfind("T ", 0) != 0) continue;
        std::istringstream q(l.substr(2)); int sl, i; q >> sl >> i; TapRow t{}; double rear;
        q >> t.on >> t.beats >> t.nudge >> t.semi >> t.cents >> t.mode >> t.level >> t.pan >> t.filt >> t.cutoff >> t.reso >> t.length >> t.chance >> t.cond >> t.height >> t.distance >> rear >> t.nl;
        for (int k = 0; k < t.nl; ++k) { int a; double v; q >> a >> v; t.locks[a] = v; }
        q >> t.ratchet; m[sl].push_back(t);
    }
    return m;
}
// how different an option is from the preset as made (0 the same .. 1 nothing alike)
static double unlike(const std::vector<TapRow> &a, const std::vector<TapRow> &b)
{
    if (a.empty() || b.empty()) return 1;
    int diff = 0; const size_t n = std::max(a.size(), b.size());
    for (size_t i = 0; i < n; ++i)
    {
        if (i >= a.size() || i >= b.size()) { ++diff; continue; }
        const TapRow &x = a[i], &y = b[i];
        if (std::fabs(x.beats - y.beats) > 1e-3 || std::fabs(x.nudge - y.nudge) > 1e-3 || std::fabs(x.semi - y.semi) > 0.01 || x.mode != y.mode || x.filt != y.filt || x.ratchet != y.ratchet ||
            std::fabs(x.length - y.length) > 0.01 || x.nl != y.nl || std::fabs(x.distance - y.distance) > 0.01 || std::fabs(x.level - y.level) > 0.05)
            ++diff;
    }
    return (double)diff / (double)n;
}
int main(int, char **argv)
{
    void *lib = dlopen(argv[1], RTLD_NOW);
    auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    auto zero = [](int) { return 0.f; };
    Inst I = make();
    auto m = parse(I.save());
    check(m[0].size() && m[1].size() && m[2].size() && m[3].size() && m[4].size(), "a fresh Patter: as made and its four options");
    check(m[5].empty() && m[7].empty(), "slots 6-8 stay empty (hidden)");
    I.tb->send(I.p, "hello"); std::string all; for (int k = 0; k < 4; ++k) { const char *q = I.tb->poll(I.p); if (q) all += q; }
    int nP = 0; { size_t a = all.find("\"factoryPresets\":["); size_t b = all.find("]", a); for (size_t i = a; i < b; ++i) nP += all[i] == '{'; }
    int sameAsMade[5]{}, traits[5]{}, bad = 0, unstable = 0; double least[5] = {1, 1, 1, 1, 1}, worst = 0; std::string leastName[5];
    for (int k = 0; k < nP; ++k)
    {
        I.tb->send(I.p, ("preset factory " + std::to_string(k)).c_str()); I.run(256, zero);
        std::string a = I.save(); auto p = parse(a);
        I.tb->send(I.p, "preset init"); I.run(64, zero); I.tb->send(I.p, ("preset factory " + std::to_string(k)).c_str()); I.run(256, zero);
        if (I.save() != a) ++unstable;
        for (int o = 1; o <= 4; ++o)
        {
            const double u = unlike(p[0], p[o]);
            if (u < least[o]) least[o] = u, leastName[o] = std::to_string(k);
            if (u < 0.5) ++sameAsMade[o];
            if (p[o].empty()) ++bad;
            bool ok = !p[o].empty();
            for (auto &t : p[o])
            {
                if (o == 1) ok = ok && t.filt != 0;                                // Sleet: every tap its own filter
                if (o == 4) ok = ok && t.mode == 1 && t.distance >= 0.74;          // Snow: Smooth, far
            }
            if (o == 2) { bool sk = false; for (auto &t : p[o]) sk = sk || t.nudge > 0.1; ok = ok && sk; }                       // Ice: skids
            if (o == 3) { bool rt = false, dr = true; for (auto &t : p[o]) rt = rt || t.ratchet > 1, dr = dr && t.locks.count(2); ok = ok && rt && dr; } // Hail: bounces, drive
            traits[o] += ok;
            if (!ok) std::printf("     preset %d option %d: no signature (%zu taps, as made %zu)\n", k, o, p[o].size(), p[0].size());
        }
        for (int o = 0; o <= 4; ++o) { EventList e; e.param(0, 23, o); e.param(0, 932, 1.0); e.param(0, 1, 0.6);
            auto y = I.run(9600, [](int i) { return (i % 9600) < 600 ? 0.5f * std::sin(0.07f * i) : 0.f; }, &e);
            for (float v : y) { if (!std::isfinite(v)) ++bad; worst = std::max(worst, (double)std::fabs(v)); } }
    }
    check(bad == 0 && worst < 8.0, "every preset: all five play, finite", fmt("(%d presets, peak %.2f)", nP, worst));
    check(unstable == 0, "a preset gives the same four every time");
    const char *nm[5] = {"", "Sleet", "Ice", "Hail", "Snow"};
    for (int o = 1; o <= 4; ++o)
    {
        check(sameAsMade[o] == 0, fmt("%s is clearly unlike the preset as made, on every preset", nm[o]).c_str(), fmt("(least different: %.0f %% of its taps changed, preset %s)", least[o] * 100, leastName[o].c_str()));
        check(traits[o] == nP, fmt("%s has its own signature on every preset", nm[o]).c_str(), fmt("%d of %d", traits[o], nP));
    }
    // the % : 0 never, 100 always, 50 about half the passes
    auto passes = [&](double pct) {
        Inst C = make(); EventList e; e.param(0, 23, 2); e.param(0, 932, pct); C.run(256, zero, &e);
        int on = 0, n = 0, last = -2;
        for (int k = 0; k < 400; ++k) { C.run(2400, zero); C.tb->send(C.p, "hello"); std::string u; for (int q = 0; q < 6; ++q) { const char *x = C.tb->poll(C.p); if (x) u += x; }
            size_t p = u.rfind("\"play\":"); int pl = p == std::string::npos ? -1 : std::atoi(u.c_str() + p + 7); size_t c = u.rfind("\"pos\":"); double pos = c == std::string::npos ? 0 : std::atof(u.c_str() + c + 6);
            if (pos < 0.1 && last != k - 1) { ++n, on += pl == 2; last = k; } }
        return n ? (double)on / n : -1.0; };
    const double p0 = passes(0), p1 = passes(1), p5 = passes(0.5);
    check(p0 == 0 && p1 == 1 && p5 > 0.2 && p5 < 0.8, "Chance %: 0 never, 100 always, 50 about half the passes", fmt("%.2f %.2f %.2f", p0, p1, p5));
    // Follow: Sleet, Ice, Hail, Snow every 4 bars
    {
        Inst F = make(); EventList ev; ev.param(0, 931, 1); ev.param(0, 932, 1.0); F.run(256, zero, &ev); std::vector<int> seen;
        for (int k = 0; k < 5; ++k) { F.beats = k * 16.0 + 1.0; F.run(4800, zero); F.tb->send(F.p, "hello"); std::string u; for (int q = 0; q < 6; ++q) { const char *x = F.tb->poll(F.p); if (x) u += x; }
            size_t p = u.rfind("\"slot\":"); seen.push_back(p == std::string::npos ? -1 : std::atoi(u.c_str() + p + 7)); }
        check(seen[0] == 1 && seen[1] == 2 && seen[2] == 3 && seen[3] == 4 && seen[4] == 1, "Follow every 4 bars: Sleet, Ice, Hail, Snow, Sleet", fmt("%d %d %d %d %d", seen[0], seen[1], seen[2], seen[3], seen[4]));
    }
    // while it plays: Snow is darker than the same pattern as made (its High Cut and Room)
    {
        auto bright = [&](int slot, double hc = -1) { Inst B = make(); B.tb->send(B.p, "preset factory 0"); B.run(64, zero); B.tb->send(B.p, ("pat " + std::to_string(slot) + " 4 4 1 1 0.5 0 0 0 0.85 0.5 0 2000 0.2 1 1 0 0 0.5 0 0 1 0 0.3 0 0 0 0 0.3 0.5").c_str());
            EventList e; e.param(0, 23, slot); e.param(0, 932, 1.0); e.param(0, 1, 1.0); if (hc > 0) e.param(0, 6, hc); auto y = B.run(48000 * 7, [](int i) { return i < 2000 ? ((i * 7919) % 200) / 100.f - 1.f : 0.f; }, &e);
            double hf = 0, all = 0; for (size_t i = 96000; i < y.size() / 2; ++i) { const double d = y[i * 2] - y[i * 2 - 2]; hf += d * d; all += y[i * 2] * y[i * 2]; } return hf / std::max(1e-9, all); };
        const double made = bright(0), snow = bright(4); std::printf("     metric check: high cut 2 kHz as made %.3f\n", bright(0, 2000));
        { Inst B = make(); EventList e; e.param(0, 23, 4); e.param(0, 932, 1.0); B.run(4800, zero, &e); B.tb->send(B.p, "hello"); std::string u; for (int q = 0; q < 6; ++q) { const char *x = B.tb->poll(B.p); if (x) u += x; } size_t p = u.rfind("\"play\":"); std::printf("     play %s\n", u.substr(p, 12).c_str()); }
        check(snow < made * 0.85, "Snow (while it plays) is darker than the same taps as made", fmt("%.3f vs %.3f", snow, made));
    }
    // a new roll keeps the preset as made, changes the four
    I.tb->send(I.p, "preset factory 1"); I.run(64, zero); auto b0 = parse(I.save());
    I.tb->send(I.p, "forecast new"); I.run(64, zero); auto b1 = parse(I.save());
    check(unlike(b0[0], b1[0]) == 0 && (unlike(b0[1], b1[1]) > 0 || unlike(b0[3], b1[3]) > 0), "⚄: the preset as made stays, the options change");
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails;
}
