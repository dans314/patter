// Patter: loads the built plugin the way a DAW does and checks it.
//   pt_host_test path/to/Patter.clap
// Checks: it loads and lists its parameters; echoes come out on time; state saves and loads back the same;
// the window's messages edit patterns; MIDI Record makes a pitched pattern; pattern slots switch cleanly;
// parameter text round-trips.
#include <clap/clap.h>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX // windows.h would otherwise turn std::min / std::max into its own macros
#endif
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

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        std::fprintf(stderr, "usage: pt_host_test Patter.clap\n");
        return 2;
    }
    void *lib = dlopen(argv[1], RTLD_NOW);
    if (!lib)
    {
        std::fprintf(stderr, "cannot load %s: %s\n", argv[1], dlerror());
        return 2;
    }
    auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry");
    check(entry && entry->init(argv[1]), "the plugin loads (clap_entry)");
    auto *fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    check(fac && fac->get_plugin_count(fac) == 1, "one plugin in the factory");
    const auto *desc = fac->get_plugin_descriptor(fac, 0);
    check(desc && std::string(desc->id) == "com.otiskanno.patter" && std::string(desc->name) == "Patter", "it is Patter", desc ? desc->id : "");
    auto make = [&]() {
        Inst I;
        I.p = fac->create_plugin(fac, &host, desc->id);
        I.p->init(I.p);
        I.params = (const clap_plugin_params_t *)I.p->get_extension(I.p, CLAP_EXT_PARAMS);
        I.state = (const clap_plugin_state_t *)I.p->get_extension(I.p, CLAP_EXT_STATE);
        I.tb = (const TestBridge *)I.p->get_extension(I.p, "com.otiskanno.patter/test-bridge");
        I.p->activate(I.p, 48000, 32, 2048);
        I.p->start_processing(I.p);
        return I;
    };
    Inst A = make();
    check(A.params && A.state && A.tb, "params, state and the window bridge are there");
    // ----- parameters: unique ids, sane ranges, text both ways
    {
        const uint32_t n = A.params->count(A.p);
        int bad = 0, textBad = 0;
        std::vector<clap_id> ids;
        for (uint32_t i = 0; i < n; ++i)
        {
            clap_param_info_t info{};
            A.params->get_info(A.p, i, &info);
            for (auto x : ids)
                bad += x == info.id;
            ids.push_back(info.id);
            if (!(info.min_value < info.max_value) || info.default_value < info.min_value || info.default_value > info.max_value)
                ++bad;
            char t[64];
            double back = 0;
            if (!A.params->value_to_text(A.p, info.id, info.default_value, t, sizeof t) || !A.params->text_to_value(A.p, info.id, t, &back) ||
                std::fabs(back - info.default_value) > 0.02 * (info.max_value - info.min_value) + 1e-6)
                ++textBad, std::printf("     text round trip: %s '%s' -> %g (default %g)\n", info.name, t, back, info.default_value);
        }
        check(n > 50 && bad == 0, "parameters: unique ids, defaults within range", fmt("(%u parameters)", n));
        check(textBad == 0, "parameter text round-trips (value -> text -> value)");
    }
    // ----- the default sound: pattern 1 ("Minor cascade"), an impulse in, echoes out
    {
        EventList ev;
        ev.param(0, 1 /* Mix */, 0.5);
        ev.param(0, 3 /* Feedback */, 0.0);
        auto y = A.run(48000 * 3, [](int i) { return i == 100 ? 1.f : 0.f; }, &ev);
        // the first tap: half a beat at 120 bpm = 12000 samples after the impulse, unpitched
        double atTap = 0, before = 0;
        for (int i = 300; i < 11800; ++i)
            before = std::max(before, (double)std::fabs(y[(size_t)i * 2]));
        for (int i = 12000 + 100 - 4; i < 12000 + 100 + 4; ++i)
            atTap = std::max(atTap, (double)std::fabs(y[(size_t)i * 2]) + std::fabs(y[(size_t)i * 2 + 1]));
        double later = 0;
        for (int i = 20000; i < 48000 * 3; ++i)
            later = std::max(later, (double)std::fabs(y[(size_t)i * 2]));
        check(before < 1e-6 && atTap > 0.3 && later > 0.01, "the default pattern: silence, then the first echo on time, then pitched echoes",
              fmt("(before %.2g, first echo %.3f, later %.3f)", before, atTap, later));
    }
    // ----- the window edits a pattern; state saves it and loads it back the same
    {
        A.tb->send(A.p, "ready");
        std::string first = A.tb->poll(A.p);
        check(first.find("tc.init(") != std::string::npos && first.find("\"pats\":") != std::string::npos, "the window gets its first update, patterns included");
        A.tb->send(A.p, "pat 2 2 4 3 1 0.5 0 7 0 0 0.8 0.3 0 2000 0.2 1 1 0 0 0 0 0 1 0 0.3 0 -36 0 0 0.3 0.5 1 1 0 12 25 1 0.7 0.7 1 1200 0.4 0.5 0.75 3 0.5 0.25 1 2 6 -12 0 3 3 1 0.5 1 90 0.4 2 0.6 0.7 1 1.75 0.1 -5 0 2 0.6 0.5 3 800 0.6 1 1 0 0 0 0 0 1 0 0.3 0 0 0 0 0.3 0.5");
        A.tb->send(A.p, "set 23 2"); // play pattern 3
        A.run(4800, [](int) { return 0.f; });
        const std::string s = A.save();
        check(s.rfind("PATTER 10\n", 0) == 0, "state starts with its version (PATTER 10)");
        check(s.find("0 3 6 -12 3 1 0.5 1 90 0.4 2 0.6 0.7\n") != std::string::npos, "v0.4: a tap keeps its ratchets (3x, speeding up, fade 50 %) and By semitone");
        check(s.find("P 2 2 4 3\n") != std::string::npos && s.find("T 2 1 1 1 0 12 25 1 0.7 0.7 1 1200 0.4 0.5 0.75 3") != std::string::npos,
              "the edited pattern is in the state, every field");
        check(s.find("T 2 1 1 1 0 12 25 1 0.7 0.7 1 1200 0.4 0.5 0.75 3 0.5 0.25 1 2 0 3 6 -12") != std::string::npos,
              "its Space (height, distance, behind) and its parameter locks (Transpose +3, Cutoff) are saved too");
        check(s.find("T 2 2 1 1.75 0.1 -5 0 2 0.6") != std::string::npos, "a Spectral tap keeps its mode");
        Inst B = make();
        check(B.load(s), "a second copy loads the state");
        const std::string s2 = B.save();
        check(s2 == s, "and saves exactly the same state back");
        check(std::lround(B.value(23)) == 2, "the playing pattern comes back too");
        // the old-version path: a state missing new fields loads with their defaults
        check(B.load("PATTER 1\n1 0.5\n"), "a short state (most things missing) loads");
        check(std::fabs(B.value(3) - 0.3) < 1e-6 && std::fabs(B.value(1) - 0.5) < 1e-6, "what it does not mention takes its default");
        check(!B.load("GULLAY 3\n"), "a state that is not Patter's is refused");
        // a PATTER 1 state (v0.1.0): taps without Space or locks load as they were
        check(B.load("PATTER 1\n23 0\nP 0 2 4 1\nT 0 0 1 0.5 0 7 0 0 0.8 0.3 0 2000 0.2 1 1 0\n"), "a PATTER 1 state (v0.1.0) loads");
        const std::string m1 = B.save();
        check(m1.find("T 0 0 1 0.5 0 7 0 0 0.8 0.3 0 2000 0.2 1 1 0 0 0 0 0 1 0 0.3 0 0 0 0 0.3 0.5\n") != std::string::npos, "its taps come in with no Space and no locks (as they sounded)");
        // a PATTER 2 state (v0.2.0): taps with Space and locks but no Behind
        check(B.load("PATTER 2\nP 0 2 4 1\nT 0 0 1 0.5 0 7 0 0 0.8 0.3 0 2000 0.2 1 1 0 0.5 0.25 1 0 3\n"), "a PATTER 2 state (v0.2.0) loads");
        check(B.save().find("T 0 0 1 0.5 0 7 0 0 0.8 0.3 0 2000 0.2 1 1 0 0.5 0.25 0 1 0 3 1 0 0.3 0 -36 0 0 0.3 0.5\n") != std::string::npos, "its taps keep their Space and locks, and are in front (as they sounded)");
        B.p->stop_processing(B.p), B.p->deactivate(B.p), B.p->destroy(B.p);
    }
    // ----- MIDI Record: arm, play five notes; the first starts the clock, the next four become taps with their pitches
    {
        Inst C = make();
        EventList arm;
        arm.param(0, 52 /* MIDI Record */, 1);
        arm.param(0, 53 /* Tap Count */, 0); // 4
        C.run(512, [](int) { return 0.f; }, &arm);
        const int keys[5] = {60, 63, 67, 72, 70};
        for (int k = 0; k < 5; ++k)
        {
            EventList n;
            n.note(10, keys[k], 0.8);
            C.run(12000, [](int) { return 0.f; }, &n); // a quarter of a second apart (half a beat at 120)
        }
        C.tb->send(C.p, "ready");
        C.tb->poll(C.p); // the main thread takes the recording
        const std::string s = C.save();
        const bool lenOk = s.find("P 0 2 4 4\n") != std::string::npos;
        const bool pitches = s.find("T 0 0 1 0.5 0 3 ") != std::string::npos && s.find("T 0 1 1 1 0 7 ") != std::string::npos &&
                             s.find("T 0 2 1 1.5 0 12 ") != std::string::npos && s.find("T 0 3 1 2 0 10 ") != std::string::npos;
        check(lenOk && pitches, "MIDI Record: 4 notes after the first become taps at their times, with their pitches", lenOk ? "" : s.substr(0, 300));
        check(C.value(52) < 0.5, "MIDI Record switches itself off when done");
        C.p->stop_processing(C.p), C.p->deactivate(C.p), C.p->destroy(C.p);
    }
    // ----- slots switch with a morph, at every block size, without anything non-finite
    {
        long bad = 0;
        double peak = 0;
        for (int k = 0; k < 16; ++k)
        {
            EventList ev;
            ev.param(0, 23, k % 8);
            ev.param(0, 24, (k * 300) % 2000);
            ev.param(0, 3, 0.6);
            const int blocks[] = {1, 17, 64, 512, 2048};
            auto y = A.run(9000, [&](int i) { return (i % 3000) < 300 ? 0.6f * std::sin(0.05f * i) : 0.f; }, &ev, blocks[k % 5]);
            for (float v : y)
                bad += !std::isfinite(v), peak = std::max(peak, (double)std::fabs(v));
        }
        check(bad == 0 && peak < 8.0, "switching patterns (morphs, every block size): finite and bounded", fmt("(peak %.2f)", peak));
    }
    // ----- the tap pad
    {
        A.tb->send(A.p, "set 23 2");
        A.run(256, [](int) { return 0.f; });
        A.tb->send(A.p, "taps 250 500 750 1000");
        const std::string s = A.save();
        check(s.find("P 2 2 4 4\n") != std::string::npos, "the tap pad makes a pattern in the slot playing");
    }
    // ----- Snapshots (Gullay's): store two sounds, sequence them, and the slot playing follows the steps
    {
        Inst D = make();
        D.tb->send(D.p, "set 1 0.9"), D.tb->send(D.p, "set 23 0"); // S1: Mix 90 %, pattern 1
        D.tb->send(D.p, "snap store 1");
        D.tb->send(D.p, "set 1 0.2"), D.tb->send(D.p, "set 23 3"); // S2: Mix 20 %, pattern 4
        D.tb->send(D.p, "snap store 2");
        D.tb->send(D.p, "snap recall 1");
        check(std::fabs(D.value(1) - 0.9) < 1e-6 && std::lround(D.value(23)) == 0, "Snapshots: recall puts a stored sound back on the knobs");
        // a 2-step sequence, one step per beat: S1, S2
        for (const char *m : {"set 310 1", "set 311 2", "set 302 2", "set 301 6", "set 300 1"})
            D.tb->send(D.p, m);
        auto slotNow = [&]() {
            const std::string u = D.tb->poll(D.p);
            const size_t at = u.rfind("\"slot\":");
            return at == std::string::npos ? -1 : std::atoi(u.c_str() + at + 7);
        };
        D.beats = 0.1;
        D.run(4800, [](int) { return 0.f; }); // inside beat 0: step 1 (S1, pattern 1)
        const int a = slotNow();
        D.run(24000, [](int) { return 0.f; }); // into beat 1: step 2 (S2, pattern 4)
        const int b = slotNow();
        D.run(24000, [](int) { return 0.f; }); // beat 2: step 1 again
        const int c = slotNow();
        check(a == 0 && b == 3 && c == 0, "the sequence plays S1, S2, S1 in time (the pattern slot follows)", fmt("(slots %d %d %d)", a, b, c));
        check(std::fabs(D.value(1) - 0.9) < 1e-6, "while it plays, the knobs keep their own values");
        const std::string s = D.save();
        check(s.find("\nSN 1 ") != std::string::npos && s.find("\nSN 2 ") != std::string::npos, "both snapshots are saved in the state");
        Inst E = make();
        E.load(s);
        check(E.save() == s, "and come back exactly from it");
        D.tb->send(D.p, "set 300 0");
        D.run(4800, [](int) { return 0.f; });
        check(slotNow() == 0 && std::lround(D.value(23)) == 0, "Run off: the knobs are in charge again");
        D.p->stop_processing(D.p), D.p->deactivate(D.p), D.p->destroy(D.p);
        E.p->stop_processing(E.p), E.p->deactivate(E.p), E.p->destroy(E.p);
    }
    // ----- v0.3: a snapshot keeps its own pattern; the sequence plays it
    {
        Inst F = make();
        F.tb->send(F.p, "set 23 0");
        F.tb->send(F.p, "pat 0 4 4 1 1 1 0 0 0 0 0.8 0.5 0 2000 0.2 1 1 0 0 0 0 0 1 0 0.3 0 0 0 0 0.3 0.5");
        F.tb->send(F.p, "snap store 1");
        F.tb->send(F.p, "pat 0 4 4 2 1 1 0 7 0 0 0.8 0.5 0 2000 0.2 1 1 0 0 0 0 0 1 0 0.3 0 0 0 0 0.3 0.5 1 2 0 12 0 0 0.8 0.5 0 2000 0.2 1 1 0 0 0 0 0 1 0 0.3 0 0 0 0 0.3 0.5");
        F.tb->send(F.p, "snap store 2");
        std::string st = F.save();
        check(st.find("\nP 8 4 4 1\n") != std::string::npos && st.find("\nP 9 4 4 2\n") != std::string::npos, "each snapshot keeps the pattern it was stored with");
        F.tb->send(F.p, "snap recall 1");
        check(F.save().find("\nP 0 4 4 1\n") != std::string::npos, "recalling a snapshot brings its pattern back into the slot");
        for (const char *m : {"set 310 1", "set 311 2", "set 302 2", "set 301 6", "set 300 1"})
            F.tb->send(F.p, m);
        auto snapPat = [&]() {
            const std::string u = F.tb->poll(F.p);
            const size_t at = u.rfind("\"snapPat\":");
            return at == std::string::npos ? -9 : std::atoi(u.c_str() + at + 10);
        };
        F.beats = 0.1;
        F.run(4800, [](int) { return 0.f; });
        const int a = snapPat();
        F.run(24000, [](int) { return 0.f; });
        const int b = snapPat();
        check(a == 0 && b == 1, "the sequence plays each snapshot's own pattern (same slot, different taps)", fmt("(snapshot patterns %d %d)", a, b));
        // an older state: its snapshot takes the pattern its Pattern knob named
        Inst G = make();
        check(G.load("PATTER 2\nP 3 4 4 2\nT 3 0 1 1 0 0 0 0 0.8 0.5 0 2000 0.2 1 1 0 0 0 0\nT 3 1 1 2 0 5 0 0 0.8 0.5 0 2000 0.2 1 1 0 0 0 0\nSN 1 23:3\n"), "a PATTER 2 state with a snapshot loads");
        check(G.save().find("\nP 8 4 4 2\n") != std::string::npos, "its snapshot takes the pattern it played then");
        // the tap pad with velocities (how long TAP was held)
        F.tb->send(F.p, "set 300 0");
        F.tb->send(F.p, "taps 250:0.3 500:1");
        const std::string tv = F.save();
        check(tv.find(" 0.3 0.32 ") != std::string::npos && tv.find(" 1 0.68 ") != std::string::npos, "TAP: each tap's velocity is its level");
        // the factory presets: each loads, names itself, and sounds
        bool allOk = true;
        int bad = -1;
        for (int k = 0; k < 17; ++k)
        {
            F.tb->send(F.p, ("preset factory " + std::to_string(k)).c_str());
            uint32_t q = 7 + (uint32_t)k;
            auto y = F.run(48000, [&](int i) { q = q * 1664525u + 1013904223u; return i < 9600 ? ((float)(q >> 9) / 4194304.f - 1.f) * 0.3f : 0.f; });
            double pk = 0;
            bool fin = true;
            for (size_t i = 9600 * 2; i < y.size(); ++i)
                fin = fin && std::isfinite(y[i]), pk = std::max(pk, (double)std::fabs(y[i]));
            const bool named = F.save().find("\nN ") != std::string::npos;
            if (!(fin && pk > 0.01 && pk < 8 && named) && allOk)
                allOk = false, bad = k;
        }
        check(allOk, "the 17 factory presets load, name themselves and sound (finite, audible)", fmt("(first bad: %d)", bad));
        F.p->stop_processing(F.p), F.p->deactivate(F.p), F.p->destroy(F.p);
        G.p->stop_processing(G.p), G.p->deactivate(G.p), G.p->destroy(G.p);
    }
    A.p->stop_processing(A.p), A.p->deactivate(A.p), A.p->destroy(A.p);
    entry->deinit();
    std::printf(fails ? "\n%d FAILED\n" : "\nall passed\n", fails);
    return fails ? 1 : 0;
}
