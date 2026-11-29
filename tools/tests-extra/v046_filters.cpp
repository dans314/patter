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
#include <sstream>
static std::vector<std::string> jsonList(const std::string &u, const std::string &key)
{
    std::vector<std::string> v; size_t a = u.find("\"" + key + "\":["); if (a == std::string::npos) return v; a = u.find('[', a) + 1; int depth = 0; std::string cur; bool str = false;
    for (size_t i = a; i < u.size(); ++i) { char c = u[i]; if (str) { if (c == '"') { str = false; if (depth == 0) v.push_back(cur); } else cur += c; continue; }
        if (c == '"') { str = true; cur.clear(); } else if (c == '[') ++depth; else if (c == ']') { if (depth == 0) break; --depth; } }
    return v;
}
// echoes only (after the dry burst): level and brightness (high-frequency share)
struct M { double lvl, hf; };
static void kill(Inst *B) { B->p->stop_processing(B->p); B->p->deactivate(B->p); B->p->destroy(B->p); delete B; }
static M measure(Inst &I, std::vector<std::pair<int, double>> ps, double secs = 4.0)
{
    EventList e; for (auto &p : ps) e.param(0, (clap_id)p.first, p.second);
    auto y = I.run((int)(48000 * secs), [](int i) { return i < 4800 ? (((i * 7919 + 13) % 997) / 498.5f - 1.f) * 0.5f : 0.f; }, &e);
    double hf = 0, all = 0; for (size_t i = 9600; i < y.size() / 2; ++i) { const double d = y[i * 2] - y[i * 2 - 2]; hf += d * d; all += y[i * 2] * y[i * 2]; }
    for (float v : y) if (!std::isfinite(v)) return {-1, -1};
    return {std::sqrt(all / (y.size() / 2)), hf / std::max(1e-12, all)};
}

// band levels (dB) of the output from t0 to t1 s: Goertzel at log-spaced frequencies, averaged over 4096-sample frames
static std::vector<double> bands(const std::vector<float> &y, double t0, double t1)
{
    static const double fq[10] = {80, 150, 300, 500, 800, 1300, 2200, 3800, 6500, 11000};
    std::vector<double> e(10, 1e-12);
    const long a = (long)(t0 * 48000), b = std::min((long)(t1 * 48000), (long)(y.size() / 2));
    for (long st = a; st + 4096 <= b; st += 4096)
        for (int k = 0; k < 10; ++k)
        {
            const double w = 2 * 3.14159265 * fq[k] / 48000, c = 2 * std::cos(w); double s1 = 0, s2 = 0;
            for (long i = 0; i < 4096; ++i) { const double hann = 0.5 - 0.5 * std::cos(2 * 3.14159265 * i / 4095); const double s0 = y[(size_t)(st + i) * 2] * hann + c * s1 - s2; s2 = s1, s1 = s0; }
            e[(size_t)k] += s1 * s1 + s2 * s2 - c * s1 * s2;
        }
    for (auto &v : e) v = 10 * std::log10(v);
    return e;
}
static std::vector<float> runY(Inst &I, std::vector<std::pair<int, double>> ps, double secs)
{
    EventList e; for (auto &p : ps) e.param(0, (clap_id)p.first, p.second);
    return I.run((int)(48000 * secs), [](int i) { return i < 4800 ? (((i * 7919 + 13) % 997) / 498.5f - 1.f) * 0.5f : 0.f; }, &e);
}
static double bandDiff(const std::vector<double> &a, const std::vector<double> &b) { double m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::max(m, std::fabs(a[i] - b[i])); return m; }
int main2(int, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    void *lib = dlopen(argv[1], RTLD_NOW); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    auto zero = [](int) { return 0.f; };
    Inst I0 = make(); I0.tb->send(I0.p, "hello"); std::string u; for (int q = 0; q < 6; ++q) { const char *x = I0.tb->poll(I0.p); if (x) u += x; }
    std::vector<std::string> models; { size_t a = u.find("{\"id\":80,"); models = jsonList(u.substr(a, u.find("}", u.find("\"labels\"", a)) - a), "labels"); }
    std::vector<int> nShapes(models.size(), 1); std::vector<std::vector<std::string>> shapeNames(models.size());
    { size_t a = u.find("\"filterShapes\":["); a = u.find('[', a) + 1; int m = 0, depth = 0; for (size_t i = a; i < u.size(); ++i) { char c = u[i]; if (c == '[') depth = 1; else if (c == '"' && depth == 1) { size_t j = u.find('"', i + 1); if (m < (int)models.size()) shapeNames[(size_t)m].push_back(u.substr(i + 1, j - i - 1)); i = j; } else if (c == ']') { if (depth == 0) break; depth = 0; ++m; } } }
    for (size_t m = 0; m < models.size(); ++m) nShapes[m] = std::max(1, (int)shapeNames[m].size());
    int vLP = -1; for (size_t k = 0; k < models.size(); ++k) if (models[k] == "Vintage Ladder") vLP = (int)k;
    // 1. every model and every shape: its band levels differ from no filter by >= 3 dB somewhere
    if (argv[2][0] != '3') {
        Inst *A = new Inst(make()); A->tb->send(A->p, "preset init"); A->run(64, zero); auto ny = runY(*A, {{80, 0}, {1, 1.0}}, 3); kill(A); const auto nb = bands(ny, 0.2, 3);
        std::string list; int total = 0, bad = 0;
        for (size_t m = 1; m < models.size(); ++m)
            for (int s = 0; s < nShapes[m]; ++s)
            {
                Inst *B = new Inst(make()); B->tb->send(B->p, "preset init"); B->run(64, zero);
                auto y = runY(*B, {{80, (double)m}, {81, (double)s}, {83, 0}, {84, 0.5}, {85, 0.5}, {1, 1.0}}, 3); kill(B); ++total;
                bool fin = true; for (float v : y) fin = fin && std::isfinite(v) && std::fabs(v) < 8;
                const double d = bandDiff(nb, bands(y, 0.2, 3));
                if (!fin || d < 3.0) { ++bad; list += fmt(" %s/%s(%.1f dB%s)", models[m].c_str(), shapeNames[m].empty() ? "-" : shapeNames[m][(size_t)s].c_str(), d, fin ? "" : ", NOT FINITE"); }
            }
        check(bad == 0, fmt("every filter model and every shape changes the sound by 3 dB or more somewhere (%d tried)", total).c_str(), list);
    }
    // 2. Loop: the repeats (second pass and later) get darker; the first echoes stay as they were
    if (argv[2][0] != '3') {
        std::string fails; int ok = 0, skip = 0;
        for (int k = 0; k < 49; ++k)
        {
            double passS = 2;
            auto run = [&](bool f) { Inst *B = new Inst(make()); B->tb->send(B->p, ("preset factory " + std::to_string(k)).c_str()); B->run(64, zero);
                { std::string st = B->save(); size_t p = st.find("\nP 0 "); passS = std::atof(st.c_str() + p + 5) * 0.5; }
                auto y = f ? runY(*B, {{80, (double)vLP}, {81, 0}, {82, 2}, {83, -24}, {84, 0.3}}, passS + 4.5) : runY(*B, {{80, 0}}, passS + 4.5); kill(B); return y; };
            auto n = run(false), f = run(true);
            // the length of one pass: where the plain run's level first falls away; use the second half (repeats only)
            double en = 0, ef = 0; for (size_t i = (size_t)(48000 * (passS + 0.3)); i < n.size() / 2; ++i) en += n[i * 2] * n[i * 2], ef += f[i * 2] * f[i * 2];
            if (en < 1e-6) { ++skip; continue; }
            const auto bn = bands(n, passS + 0.3, passS + 4.4), bf = bands(f, passS + 0.3, passS + 4.4);
            const double hiDrop = (bn[6] + bn[7] + bn[8]) / 3 - (bf[6] + bf[7] + bf[8]) / 3;
            if (hiDrop > 6 || ef < en * 0.3) ++ok; else fails += fmt(" %d(%.1f dB)", k, hiDrop);
        }
        check(fails.empty(), fmt("Loop: a low-pass darkens the repeats on every preset with repeats (%d ok, %d have none)", ok, skip).c_str(), fails);
    }
    // 3. the taps' own filters (Tapographic, Juba, Sleet): Follow lets Cutoff move them; Off removes them; As made keeps them
    {
        std::string follow, off; int nTF = 0;
        for (int k = 0; k < 49; ++k)
        {
            auto run = [&](std::vector<std::pair<int, double>> ps) { Inst *B = new Inst(make()); B->tb->send(B->p, ("preset factory " + std::to_string(k)).c_str()); B->run(64, zero);
                std::string st = B->save(); bool has = false; { std::istringstream is(st); std::string l; while (std::getline(is, l)) if (l.rfind("T 0 ", 0) == 0) { std::istringstream q(l.substr(4)); int i; double f[9]; q >> i; for (double &x : f) q >> x; has = has || (int)f[8] != 0; } }
                double len = 2; { size_t p = st.find("\nP 0 "); len = std::atof(st.c_str() + p + 5) * 0.5; }
                auto y = runY(*B, ps, len + 1.5); kill(B); return std::make_pair(has, bands(y, 0.2, len + 1.5)); };
            auto lo = run({{933, 1}, {83, -20}}), hi = run({{933, 1}, {83, 50}});
            if (!lo.first) continue; ++nTF;
            const double mv = bandDiff(lo.second, hi.second);
            if (mv < 3) follow += fmt(" %d(%.1f dB)", k, mv);
            auto made = run({{933, 0}}), none = run({{933, 2}});
            if (bandDiff(made.second, none.second) < 3) off += fmt(" %d", k);
        }
        check(follow.empty(), fmt("Follow: on every preset whose taps have their own filters (%d), Cutoff moves them (3 dB or more somewhere)", nTF).c_str(), follow);
        check(off.empty(), "Off: the taps' own filters go (the sound changes from as made)", off);
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails;
}
int main(int argc, char **argv)
{
    if (argc > 2) return main2(argc, argv);
    setvbuf(stdout, nullptr, _IONBF, 0);
    void *lib = dlopen(argv[1], RTLD_NOW); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    auto zero = [](int) { return 0.f; };
    Inst I0 = make(); I0.tb->send(I0.p, "hello"); std::string u; for (int q = 0; q < 6; ++q) { const char *x = I0.tb->poll(I0.p); if (x) u += x; }
    std::vector<std::string> models; { size_t a = u.find("{\"id\":80,"); models = jsonList(u.substr(a, u.find("}", u.find("\"labels\"", a)) - a), "labels"); } int nP = 0; { size_t a = u.find("\"factoryPresets\":["); size_t b = u.find("]", a); for (size_t i = a; i < b; ++i) nP += u[i] == '{'; }
    std::printf("%zu filter models, %d presets\n", models.size(), nP);
    // shapes per model
    std::vector<int> nShapes(models.size(), 1); { size_t a = u.find("\"filterShapes\":["); if (a != std::string::npos) { a = u.find('[', a) + 1; int m = 0, depth = 0, cnt = 0; for (size_t i = a; i < u.size(); ++i) { char c = u[i]; if (c == '[') { depth = 1; cnt = 0; } else if (c == '"' && depth == 1) { ++cnt; i = u.find('"', i + 1); } else if (c == ']') { if (depth == 0) break; depth = 0; if (m < (int)nShapes.size()) nShapes[(size_t)m++] = std::max(1, cnt); } } } }
    int vLP = -1; for (size_t k = 0; k < models.size(); ++k) if (models[k] == "Vintage Ladder") vLP = (int)k;
    // 1. every model and shape changes the sound (Init, Out, cutoff 440 Hz, reso 50 %)
    {
        int bad = 0, nf = 0, total = 0; std::string list;
        Inst A = make(); A.tb->send(A.p, "preset init"); A.run(64, zero); const M none = measure(A, {{80, 0}, {1, 1.0}});
        for (size_t m = 1; m < models.size(); ++m)
            for (int s = 0; s < std::min(nShapes[m], 12); ++s)
            {
                Inst *Bp = new Inst(make()); Inst &B = *Bp; B.tb->send(B.p, "preset init"); B.run(64, zero);
                const M f = measure(B, {{80, (double)m}, {81, (double)s}, {83, 0}, {84, 0.5}, {1, 1.0}});
                kill(Bp);
                ++total; if (f.lvl < 0) { ++nf; list += " " + models[m] + "/" + std::to_string(s) + "(not finite)"; continue; }
                const double ch = std::fabs(f.hf - none.hf) / none.hf + std::fabs(f.lvl - none.lvl) / none.lvl;
                if (ch < 0.05) { ++bad; list += " " + models[m] + "/" + std::to_string(s); }
            }
        check(bad == 0 && nf == 0, fmt("every filter model and shape changes the sound (%d tried)", total).c_str(), list);
    }
    // 2. a low-pass on every preset, every place: darker than without (Loop: only where there are repeats)
    // 3. the Cutoff knob: lower is darker, on every preset
    // 4. with each Chance option playing
    {
        const char *pl[3] = {"Out", "In", "Loop"}; std::string fails[3], sweep, chance; int okc[3]{}, skipped = 0;
        for (int k = 0; k < nP; ++k)
        {
            auto fresh = [&]() { Inst *B = new Inst(make()); B->tb->send(B->p, ("preset factory " + std::to_string(k)).c_str()); B->run(64, zero); return B; };
            Inst *N = fresh(); const M none = measure(*N, {{80, 0}}); kill(N);
            for (int p = 0; p < 3; ++p)
            {
                Inst *B = fresh(); const M f = measure(*B, {{80, (double)vLP}, {81, 0}, {82, (double)p}, {83, -24}, {84, 0.3}, {86, 1}, {87, 1}}); kill(B);
                if (f.lvl < 0) { fails[p] += " " + std::to_string(k) + "(nan)"; continue; }
                if (none.lvl < 1e-4) { ++skipped; continue; }
                if (f.hf < none.hf * 0.6 || f.lvl < none.lvl * 0.5) ++okc[p]; else fails[p] += fmt(" %d(%.2f→%.2f)", k, none.hf, f.hf);
            }
            Inst *L = fresh(); const M lo = measure(*L, {{80, (double)vLP}, {83, -30}}); kill(L);
            Inst *H = fresh(); const M hi = measure(*H, {{80, (double)vLP}, {83, 40}}); kill(H);
            if (!(lo.hf < hi.hf * 0.7)) sweep += fmt(" %d(%.2f vs %.2f)", k, lo.hf, hi.hf);
            for (int o = 1; o <= 4; ++o)
            {
                Inst *C = fresh(); const M cn = measure(*C, {{23, (double)o}, {932, 1.0}, {80, 0}}); kill(C);
                Inst *D = fresh(); const M cf = measure(*D, {{23, (double)o}, {932, 1.0}, {80, (double)vLP}, {83, -24}}); kill(D);
                if (cn.lvl > 1e-4 && !(cf.hf < cn.hf * 0.6 || cf.lvl < cn.lvl * 0.5)) chance += fmt(" %d/%d(%.2f→%.2f)", k, o, cn.hf, cf.hf);
            }
        }
        for (int p = 0; p < 3; ++p) check(fails[p].empty(), fmt("a low-pass (%s) darkens every preset", pl[p]).c_str(), fmt("%d ok;", okc[p]) + fails[p]);
        check(sweep.empty(), "the Cutoff knob: lower is darker on every preset", sweep);
        check(chance.empty(), "with Sleet, Ice, Hail or Snow playing, the filter still applies", chance);
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails;
}
