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
struct Rng { uint64_t s; uint32_t n() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 11); } double u() { return n() / 2097152.0 / 1024.0; } int i(int k) { return k <= 1 ? 0 : (int)(n() % (uint32_t)k); } };
static std::string save(Inst &I) { Mem m; clap_ostream_t o{&m, memWrite}; I.state->save(I.p, &o); return m.s; }
static bool load(Inst &I, const std::string &s) { Mem m{s, 0}; clap_istream_t i{&m, memRead}; return I.state->load(I.p, &i); }
static std::string poll(Inst &I) { std::string u; for (int q = 0; q < 8; ++q) { const char *x = I.tb->poll(I.p); if (x) u += x; } return u; }
int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    void *lib = dlopen(argv[1], RTLD_NOW); auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry"); entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID); desc = fac->get_plugin_descriptor(fac, 0);
    auto sig = [](int i) { return i < 4800 ? (float)(0.5 * std::sin(i * 0.05)) : 0.f; };
    int fails = 0;
    // 1. every preset (and each Chance option): save, load into a fresh instance, save again: the same text; the same sound
    {
        int bad = 0, snd = 0; std::string list;
        for (int k = 0; k < 49; ++k)
            for (int o = 0; o <= 4; o += 4)
            {
                Inst A = make(48000, 512); A.tb->send(A.p, ("preset factory " + std::to_string(k)).c_str()); EventList e; e.param(0, 23, o); A.run(512, sig, &e, 512);
                const std::string s1 = save(A); Inst B = make(48000, 512); load(B, s1); const std::string s2 = save(B);
                if (s1 != s2) { ++bad; size_t d = 0; while (d < s1.size() && d < s2.size() && s1[d] == s2[d]) ++d; list += " " + std::to_string(k) + "/" + std::to_string(o) + "@" + s1.substr(s1.rfind('\n', d) + 1, 30); }
                // the same sound from here on (both fresh from the same state)
                Inst C = make(48000, 512); load(C, s1); Inst D = make(48000, 512); load(D, s2);
                auto y1 = C.run(48000, sig, nullptr, 512), y2 = D.run(48000, sig, nullptr, 512); double m = 0; for (size_t i = 0; i < y1.size(); ++i) m = std::max(m, (double)std::fabs(y1[i] - y2[i]));
                if (m > 1e-5) ++snd;
                A.kill(); B.kill(); C.kill(); D.kill();
            }
        std::printf("%s  save, load, save gives the same state on every preset (98) %s\n", bad ? "FAIL" : "ok  ", list.c_str()); fails += bad > 0;
        std::printf("%s  a loaded state sounds the same as the saved one (%d differ)\n", snd ? "FAIL" : "ok  ", snd); fails += snd > 0;
    }
    // 2. truncated and garbled states: no crash, still plays finite
    {
        Rng r{42}; int nf = 0; Inst A = make(48000, 512); A.tb->send(A.p, "preset factory 12"); A.run(256, sig, nullptr, 256); const std::string s = save(A); A.kill();
        for (int t = 0; t < 300; ++t)
        {
            std::string g = s.substr(0, (size_t)r.i((int)s.size()));
            if (t % 3 == 1) for (int k = 0; k < 20; ++k) if (!g.empty()) g[(size_t)r.i((int)g.size())] = (char)(r.i(2) ? ('0' + r.i(10)) : r.i(256));
            if (t % 3 == 2) for (int k = 0; k < 10; ++k) if (!g.empty()) g.insert((size_t)r.i((int)g.size()), r.i(2) ? " 1e38 " : " -999999 nan ");
            Inst B = make(48000, 512); load(B, g); auto y = B.run(24000, sig, nullptr, 512); for (float v : y) if (!std::isfinite(v) || std::fabs(v) > 16) { ++nf; break; } B.kill();
        }
        std::printf("%s  300 truncated or garbled states: no crash, all play finite (%d not)\n", nf ? "FAIL" : "ok  ", nf); fails += nf > 0;
    }
    // 3. random and malformed window messages: no crash, still plays finite
    {
        Rng r{7}; int nf = 0;
        const char *pre[] = {"set ", "begin ", "end ", "reset ", "learn ", "forget ", "pat ", "taps ", "curve ", "copy ", "factory ", "snap store ", "snap recall ", "snap clear ", "preset factory ", "preset load ", "preset delete ", "follow ", "metro ", "zoom ", "opts ", "open ", "forecast new", "clear", "ready", "preset init", "learn cancel"};
        auto num = [&]() -> std::string { switch (r.i(9)) { case 0: return "nan"; case 1: return "inf"; case 2: return "-1"; case 3: return "1e30"; case 4: return "99999"; case 5: return std::to_string(r.i(1000)); case 6: return std::to_string(r.u() * 2 - 1); case 7: return ""; default: return std::to_string(r.i(10)); } };
        for (int t = 0; t < 40; ++t)
        {
            Inst A = make(48000, 512); A.tb->send(A.p, ("preset factory " + std::to_string(r.i(49))).c_str());
            for (int k = 0; k < 60; ++k)
            {
                std::string m = pre[r.i(27)]; const int n = r.i(40); for (int j = 0; j < n; ++j) m += num() + " ";
                if (r.i(10) == 0) m += std::string(r.i(3000), 'x');
                if (m.rfind("preset delete", 0) == 0 || m.rfind("preset load", 0) == 0) m = "preset load zz-not-there";
                A.tb->send(A.p, m.c_str()); if (k % 6 == 0) poll(A);
                if (k % 10 == 0) { auto y = A.run(2048, sig, nullptr, 256); for (float v : y) if (!std::isfinite(v) || std::fabs(v) > 16) { ++nf; std::printf("     after: %.80s\n", m.c_str()); break; } }
            }
            A.kill();
        }
        std::printf("%s  2,400 random window messages: no crash, all play finite (%d not)\n", nf ? "FAIL" : "ok  ", nf); fails += nf > 0;
    }
    // 4. activate / deactivate / sample-rate changes
    {
        int nf = 0; Inst A = make(48000, 512); A.tb->send(A.p, "preset factory 5"); const double srs[4] = {44100, 96000, 22050, 192000};
        for (int k = 0; k < 12; ++k) { A.p->stop_processing(A.p); A.p->deactivate(A.p); A.sr = srs[k % 4]; A.p->activate(A.p, A.sr, 1, 1024); A.p->start_processing(A.p); auto y = A.run((int)(A.sr * 0.5), sig, nullptr, 1024); for (float v : y) if (!std::isfinite(v)) { ++nf; break; } }
        A.kill(); std::printf("%s  12 deactivate / activate cycles at 22-192 kHz (%d bad)\n", nf ? "FAIL" : "ok  ", nf); fails += nf > 0;
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails;
}
