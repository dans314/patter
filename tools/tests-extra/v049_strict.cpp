// Patter: the strict host test (v0.4.9). Loads the built CLAP the way a DAW does and checks what a DAW relies on.
//   v049_strict path/to/Patter.clap [quick|full] [sections, e.g. 48]
// 1. No allocation inside process(), for every factory preset and random settings, with sample-accurate automation,
//    notes, MIDI CC and transport jumps (Linux only: the count needs the host's operator new to stand in for the plugin's).
// 2. Every output sample finite; peaks reported.
// 3. Host calls made from the right thread: nothing tagged [main-thread] is called inside process().
// 4. After a state load the plugin tells the host its values changed (params rescan), so a VST3 host's knobs are right.
// 5. The tail: the plugin reports one; it is finite for a plain preset, and the output is silent after it.
// 6. Every sample rate a host may use (22.05-384 kHz) and block sizes 1..8192: loads, runs, stays finite.
// 7. CPU: the worst block when one setting changes, for every setting, against the steady median (spikes = dropouts).
// 8. Two writers: the window's messages and the audio thread (Clear, MIDI Learn) report changes to the host at once
//    (run under ThreadSanitizer to see a race).
#include <clap/clap.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <new>
#include <string>
#include <thread>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
static void *dlopen(const char *path, int) { return (void *)LoadLibraryA(path); }
static void *dlsym(void *lib, const char *name) { return (void *)GetProcAddress((HMODULE)lib, name); }
#define RTLD_NOW 0
#else
#include <dlfcn.h>
#endif

// ----- allocation counting (the plugin's operator new resolves to this one on Linux)
static thread_local bool tInAudio = false;
static std::atomic<long> gAudioAllocs{0};
#if defined(__linux__)
static constexpr bool kCountsAllocs = true;
void *operator new(size_t n)
{
    if (tInAudio)
        gAudioAllocs.fetch_add(1, std::memory_order_relaxed);
    if (void *p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void *operator new[](size_t n) { return operator new(n); }
void *operator new(size_t n, const std::nothrow_t &) noexcept
{
    if (tInAudio)
        gAudioAllocs.fetch_add(1, std::memory_order_relaxed);
    return std::malloc(n ? n : 1);
}
void *operator new[](size_t n, const std::nothrow_t &t) noexcept { return operator new(n, t); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete[](void *p) noexcept { std::free(p); }
void operator delete(void *p, size_t) noexcept { std::free(p); }
void operator delete[](void *p, size_t) noexcept { std::free(p); }
#else
static constexpr bool kCountsAllocs = false;
#endif

// block times: this thread's own CPU time where the system has it (a shared or busy machine pausing the test does not
// count against the plugin), else the wall clock
#if defined(__linux__) || defined(__APPLE__)
#include <time.h>
static double cpuNow() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec; }
#else
static double cpuNow() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
#endif

static int fails = 0, warns = 0;
static void check(bool ok, const std::string &name, const std::string &detail = "")
{
    std::printf("%s  %s %s\n", ok ? "ok  " : "FAIL", name.c_str(), detail.c_str());
    std::fflush(stdout);
    if (!ok)
        ++fails;
}
static void warn(const std::string &name, const std::string &detail = "")
{
    std::printf("WARN  %s %s\n", name.c_str(), detail.c_str());
    ++warns;
}
static std::string fmt(const char *f, ...)
{
    char b[1024];
    va_list a;
    va_start(a, f);
    std::vsnprintf(b, sizeof b, f, a);
    va_end(a);
    return b;
}

// ----- the host: counts calls, and which thread made them
static std::atomic<int> nRescan{0}, nRescanAudio{0}, nFlushReqAudio{0}, nDirtyAudio{0}, nTailChanged{0}, nLatencyChangedAudio{0}, nCallback{0};
static void hpRescan(const clap_host_t *, clap_param_rescan_flags) { ++nRescan; if (tInAudio) ++nRescanAudio; }
static void hpClear(const clap_host_t *, clap_id, clap_param_clear_flags) {}
static void hpRequestFlush(const clap_host_t *) { if (tInAudio) ++nFlushReqAudio; }
static const clap_host_params_t hostParams = {hpRescan, hpClear, hpRequestFlush};
static void hsDirty(const clap_host_t *) { if (tInAudio) ++nDirtyAudio; }
static const clap_host_state_t hostState = {hsDirty};
static void htChanged(const clap_host_t *) { ++nTailChanged; }
static const clap_host_tail_t hostTail = {htChanged};
static void hlChanged(const clap_host_t *) { if (tInAudio) ++nLatencyChangedAudio; }
static const clap_host_latency_t hostLatency = {hlChanged};
static const void *hostExt(const clap_host_t *, const char *id)
{
    if (!std::strcmp(id, CLAP_EXT_PARAMS)) return &hostParams;
    if (!std::strcmp(id, CLAP_EXT_STATE)) return &hostState;
    if (!std::strcmp(id, CLAP_EXT_TAIL)) return &hostTail;
    if (!std::strcmp(id, CLAP_EXT_LATENCY)) return &hostLatency;
    return nullptr;
}
static void hostNop(const clap_host_t *) {}
static void hostCallback(const clap_host_t *) { ++nCallback; }
static clap_host_t host = {CLAP_VERSION_INIT, nullptr, "v049-strict", "Patter", "", "1", hostExt, hostNop, hostNop, hostCallback};

// ----- events
struct EventList
{
    std::vector<std::vector<uint8_t>> evs;
    clap_input_events_t in{};
    template <class T> void add(const T &e) { evs.emplace_back((const uint8_t *)&e, (const uint8_t *)&e + sizeof(e)); }
    void param(uint32_t time, clap_id id, double v)
    {
        clap_event_param_value_t e{};
        e.header = {sizeof(e), time, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
        e.param_id = id, e.note_id = -1, e.port_index = -1, e.channel = -1, e.key = -1, e.value = v;
        add(e);
    }
    void note(uint32_t time, bool on, int key, double vel)
    {
        clap_event_note_t e{};
        e.header = {sizeof(e), time, CLAP_CORE_EVENT_SPACE_ID, (uint16_t)(on ? CLAP_EVENT_NOTE_ON : CLAP_EVENT_NOTE_OFF), 0};
        e.note_id = -1, e.port_index = 0, e.channel = 0, e.key = (int16_t)key, e.velocity = vel;
        add(e);
    }
    void midi(uint32_t time, uint8_t a, uint8_t b, uint8_t c)
    {
        clap_event_midi_t e{};
        e.header = {sizeof(e), time, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_MIDI, 0};
        e.port_index = 0, e.data[0] = a, e.data[1] = b, e.data[2] = c;
        add(e);
    }
    void sort() { std::stable_sort(evs.begin(), evs.end(), [](const auto &a, const auto &b) { return ((const clap_event_header_t *)a.data())->time < ((const clap_event_header_t *)b.data())->time; }); }
    static uint32_t size(const clap_input_events_t *l) { return (uint32_t)((EventList *)l->ctx)->evs.size(); }
    static const clap_event_header_t *get(const clap_input_events_t *l, uint32_t i) { return (const clap_event_header_t *)((EventList *)l->ctx)->evs[i].data(); }
    const clap_input_events_t *list() { in.ctx = this, in.size = size, in.get = get; return &in; }
};
static std::atomic<int> nGestureBegin{0}, nGestureEnd{0};
static bool pushOut(const clap_output_events_t *, const clap_event_header_t *h)
{
    if (h->type == CLAP_EVENT_PARAM_GESTURE_BEGIN) ++nGestureBegin;
    if (h->type == CLAP_EVENT_PARAM_GESTURE_END) ++nGestureEnd;
    return true;
}
static clap_output_events_t outEvents = {nullptr, pushOut};

struct Mem { std::string s; size_t r{0}; };
static int64_t memWrite(const clap_ostream_t *o, const void *b, uint64_t n) { ((Mem *)o->ctx)->s.append((const char *)b, n); return (int64_t)n; }
static int64_t memRead(const clap_istream_t *i, void *b, uint64_t n)
{
    auto *m = (Mem *)i->ctx;
    const uint64_t k = std::min<uint64_t>(n, m->s.size() - m->r);
    std::memcpy(b, m->s.data() + m->r, k);
    m->r += k;
    return (int64_t)k;
}
struct TestBridge { void (*send)(const clap_plugin_t *, const char *); const char *(*poll)(const clap_plugin_t *); };

struct Rng
{
    uint64_t s;
    uint32_t n() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 11); }
    double u() { return n() / 4294967296.0; }
    int i(int k) { return k <= 1 ? 0 : (int)(n() % (uint32_t)k); }
};

static const clap_plugin_factory_t *fac;
static const clap_plugin_descriptor_t *desc;

struct Inst
{
    const clap_plugin_t *p{nullptr};
    const clap_plugin_params_t *params{nullptr};
    const clap_plugin_state_t *state{nullptr};
    const clap_plugin_tail_t *tail{nullptr};
    const TestBridge *tb{nullptr};
    double sr{48000}, beats{0}, tempo{120};
    bool playing{true};
    long steady{0};
    int maxBlock{512};
    std::vector<float> il, ir, ol, orr;
    // stats of the last run
    double worstSec{0}, peak{0};
    long nonFinite{0};
    std::vector<double> blockSec;
    bool timeBlocks{false};

    void open(double rate, int maxB)
    {
        sr = rate, maxBlock = maxB;
        p = fac->create_plugin(fac, &host, desc->id);
        p->init(p);
        params = (const clap_plugin_params_t *)p->get_extension(p, CLAP_EXT_PARAMS);
        state = (const clap_plugin_state_t *)p->get_extension(p, CLAP_EXT_STATE);
        tail = (const clap_plugin_tail_t *)p->get_extension(p, CLAP_EXT_TAIL);
        tb = (const TestBridge *)p->get_extension(p, "com.otiskanno.patter/test-bridge");
        p->activate(p, sr, 1, (uint32_t)maxBlock);
        p->start_processing(p);
        il.assign((size_t)maxBlock, 0.f), ir = il, ol = il, orr = il;
    }
    void close() { p->stop_processing(p); p->deactivate(p); p->destroy(p); p = nullptr; }
    void send(const std::string &m) { tb->send(p, m.c_str()); }
    // one process() call of n frames (n <= maxBlock)
    void block(int n, const std::function<float(long)> &in, EventList *ev, std::vector<float> *out = nullptr)
    {
        for (int i = 0; i < n; ++i) il[(size_t)i] = ir[(size_t)i] = in(steady + i);
        float *ins[2] = {il.data(), ir.data()}, *outs[2] = {ol.data(), orr.data()};
        clap_audio_buffer_t bi{}, bo{};
        bi.data32 = ins, bi.channel_count = 2, bo.data32 = outs, bo.channel_count = 2;
        clap_event_transport_t tr{};
        tr.header = {sizeof(tr), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0};
        tr.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | (playing ? CLAP_TRANSPORT_IS_PLAYING : 0);
        tr.tempo = tempo, tr.song_pos_beats = (clap_beattime)std::llround(beats * CLAP_BEATTIME_FACTOR);
        EventList empty;
        if (ev) ev->sort();
        clap_process_t pr{};
        pr.steady_time = steady, pr.frames_count = (uint32_t)n, pr.transport = &tr;
        pr.audio_inputs = &bi, pr.audio_outputs = &bo, pr.audio_inputs_count = pr.audio_outputs_count = 1;
        pr.in_events = (ev ? ev : &empty)->list(), pr.out_events = &outEvents;
        const double t0 = cpuNow();
        tInAudio = true;
        p->process(p, &pr);
        tInAudio = false;
        const double s = cpuNow() - t0;
        worstSec = std::max(worstSec, s);
        if (timeBlocks) blockSec.push_back(s);
        for (int i = 0; i < n; ++i)
        {
            const float a = ol[(size_t)i], b = orr[(size_t)i];
            if (!std::isfinite(a) || !std::isfinite(b)) ++nonFinite;
            else peak = std::max(peak, (double)std::max(std::fabs(a), std::fabs(b)));
            if (out) out->push_back(a), out->push_back(b);
        }
        steady += n;
        if (playing) beats += n / sr * tempo / 60.0;
    }
    void run(long frames, int blk, const std::function<float(long)> &in, std::vector<float> *out = nullptr)
    {
        for (long pos = 0; pos < frames; pos += blk) block((int)std::min<long>(blk, frames - pos), in, nullptr, out);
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
    std::vector<clap_param_info_t> infos()
    {
        std::vector<clap_param_info_t> v;
        for (uint32_t k = 0; k < params->count(p); ++k) { clap_param_info_t in{}; params->get_info(p, k, &in); v.push_back(in); }
        return v;
    }
};

static float plucks(long i, double sr)
{
    // a decaying tone every half second, changing note, for the first 4 s
    const long per = (long)(sr / 2), k = i / per, j = i % per;
    if (i > (long)(sr * 4)) return 0.f;
    const double f = 220.0 * std::pow(2.0, ((k * 5) % 12) / 12.0);
    return (float)(0.4 * std::sin(6.283185307 * f * j / sr) * std::exp(-j / (sr / 8)));
}
static double randValue(const clap_param_info_t &pi, Rng &r)
{
    const double x = r.u();
    double v = x < 0.15 ? pi.min_value : x < 0.3 ? pi.max_value : pi.min_value + r.u() * (pi.max_value - pi.min_value);
    if (pi.flags & CLAP_PARAM_IS_STEPPED) v = std::round(v);
    return v;
}
static bool skipParam(const clap_param_info_t &pi)
{
    // Clear empties the echoes on purpose; MIDI Rec waits for notes; neither is a sound setting
    return !std::strcmp(pi.name, "Clear") || !std::strcmp(pi.name, "MIDI Record");
}
static int numFactory(Inst &I)
{
    // the window's first message lists the factory presets
    I.send("hello");
    std::string u;
    for (int q = 0; q < 8; ++q) if (const char *x = I.tb->poll(I.p)) u += x;
    const size_t a = u.find("\"factoryPresets\":[");
    if (a == std::string::npos) return 17;
    const size_t b = u.find("]", a);
    int n = 0;
    for (size_t i = a; i < b; ++i) n += u[i] == '{';
    return n;
}

int main(int argc, char **argv)
{
    if (argc < 2) { std::printf("usage: v049_strict path/to/Patter.clap [quick]\n"); return 2; }
    const bool quick = argc > 2 && !std::strcmp(argv[2], "quick");
    const std::string only = argc > 3 ? argv[3] : "1234567890";
    auto want = [&](int k) { return only.find((char)('0' + k)) != std::string::npos; };
    setvbuf(stdout, nullptr, _IONBF, 0);
    void *lib = dlopen(argv[1], RTLD_NOW);
    if (!lib) { std::printf("FAIL  could not load %s\n", argv[1]); return 1; }
    auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry");
    entry->init(argv[1]);
    fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    desc = fac->get_plugin_descriptor(fac, 0);

    Inst probe;
    probe.open(48000, 512);
    const auto ps = probe.infos();
    const int nPresets = numFactory(probe);
    probe.close();
    std::vector<clap_param_info_t> sound;
    for (auto &pi : ps) if (!skipParam(pi)) sound.push_back(pi);
    std::printf("%zu parameters, %d presets (factory + patterns)\n", ps.size(), nPresets);
    if (kCountsAllocs) // the count must see the plugin's own allocations, or a pass means nothing
    {
        Inst I;
        I.open(48000, 512);
        gAudioAllocs = 0, tInAudio = true;
        I.send("hello");
        tInAudio = false;
        check(gAudioAllocs.load() > 0, "self-check: the allocation counter sees the plugin's allocations", fmt("(%ld counted in a window message)", gAudioAllocs.load()));
        I.close();
    }

    // ---- 1-3: every preset, random automation, notes, CC, transport jumps
    if (want(1))
    {
        long allocs = 0, nonFinite = 0;
        double peak = 0;
        std::string worstPreset;
        const int nRandom = quick ? 6 : 30;
        gAudioAllocs = 0;
        for (int t = -1; t < nPresets + nRandom; ++t)
        {
            Rng r{(uint64_t)(t + 7) * 2654435761ull};
            Inst I;
            I.open(48000, 1024);
            if (t >= 0 && t < nPresets) I.send("preset factory " + std::to_string(t));
            if (t >= nPresets) // random settings everywhere
            {
                EventList ev;
                for (int k = 0; k < 120; ++k) { const auto &pi = sound[(size_t)r.i((int)sound.size())]; ev.param(0, pi.id, randValue(pi, r)); }
                I.block(64, [&](long i) { return plucks(i, I.sr); }, &ev);
            }
            I.run(48000, 256, [&](long i) { return plucks(i, I.sr); }); // let the lanes start; allocation counts from here
            const long before = gAudioAllocs.load();
            const int blocks = quick ? 120 : 400;
            for (int b = 0; b < blocks; ++b)
            {
                EventList ev;
                const int n = r.u() < 0.03 ? 0 : 1 + r.i(1024); // some hosts (FL Studio, VST3 hosts) send 0-sample calls with events
                for (int k = 0, m = r.i(6); k < m; ++k) { const auto &pi = sound[(size_t)r.i((int)sound.size())]; ev.param((uint32_t)r.i(std::max(n, 1)), pi.id, randValue(pi, r)); }
                if (r.u() < 0.1) ev.note((uint32_t)r.i(std::max(n, 1)), true, 36 + r.i(48), 0.2 + 0.8 * r.u());
                if (r.u() < 0.1) ev.note((uint32_t)r.i(std::max(n, 1)), false, 36 + r.i(48), 0);
                if (r.u() < 0.05) ev.midi((uint32_t)r.i(std::max(n, 1)), 0xB0, (uint8_t)r.i(120), (uint8_t)r.i(128));
                if (r.u() < 0.02) I.beats = r.u() * 64, I.playing = r.u() < 0.8; // a jump in the song, or stop
                if (r.u() < 0.01) I.tempo = 60 + r.u() * 140;
                I.block(n, [&](long i) { return plucks(i % (long)(I.sr * 4), I.sr); }, &ev);
            }
            const long a = gAudioAllocs.load() - before;
            if (a > 0 && worstPreset.empty()) worstPreset = t < 0 ? "default" : t < nPresets ? fmt("preset %d", t) : fmt("random settings %d", t - nPresets);
            allocs += a, nonFinite += I.nonFinite, peak = std::max(peak, I.peak);
            I.close();
        }
        if (kCountsAllocs)
            check(allocs == 0, "no allocation inside process() (every preset, random settings, automation, notes, CC, transport jumps)",
                  fmt("(%ld allocations%s%s)", allocs, worstPreset.empty() ? "" : ", first in ", worstPreset.c_str()));
        else
            std::printf("--    allocation count not measured on this platform\n");
        check(nonFinite == 0, "every output sample finite", fmt("(%ld non-finite, peak %.2f = %+.1f dBFS)", nonFinite, peak, 20 * std::log10(std::max(peak, 1e-9))));
        check(nRescanAudio == 0 && nFlushReqAudio == 0 && nDirtyAudio == 0 && nLatencyChangedAudio == 0, "no [main-thread] host call from inside process()",
              fmt("(rescan %d, request_flush %d, mark_dirty %d, latency changed %d)", nRescanAudio.load(), nFlushReqAudio.load(), nDirtyAudio.load(), nLatencyChangedAudio.load()));
    }

    // ---- 4: state load tells the host the values changed
    if (want(4))
    {
        Rng r{99};
        Inst A, B;
        A.open(48000, 512), B.open(48000, 512);
        EventList ev;
        for (auto &pi : sound) if (r.u() < 0.5) ev.param(0, pi.id, randValue(pi, r));
        A.block(512, [](long) { return 0.f; }, &ev);
        const std::string s = A.save();
        const int r0 = nRescan.load();
        const bool ok = B.load(s);
        int same = 0, diff = 0;
        for (auto &pi : ps)
        {
            double va = 0, vb = 0;
            A.params->get_value(A.p, pi.id, &va), B.params->get_value(B.p, pi.id, &vb);
            (std::fabs(va - vb) < 1e-6 ? same : diff)++;
        }
        check(ok && diff == 0, "state round trip: every parameter value comes back", fmt("(%d same, %d different)", same, diff));
        check(nRescan.load() > r0, "after a state load the plugin asks the host to re-read its values (params rescan)",
              "(a VST3 host otherwise keeps showing, and sending back, the values from before the load)");
        A.close(), B.close();
    }

    // ---- 4b: what clap-validator checks (param-set-events, state-reproducibility): every parameter the host may set
    // (not hidden, not read-only; momentary ones included) ends the same set by flush or by process, and set by flush,
    // saved, loaded into a new instance and saved again, gives the same values and the same bytes
    if (want(4))
    {
        std::vector<clap_param_info_t> settable;
        for (auto &pi : ps) if (!(pi.flags & (CLAP_PARAM_IS_HIDDEN | CLAP_PARAM_IS_READONLY))) settable.push_back(pi);
        for (int trial = 0; trial < 6; ++trial)
        {
            Rng r{(uint64_t)trial * 7717 + 11};
            std::vector<std::pair<clap_id, double>> vals;
            for (auto &pi : settable) vals.push_back({pi.id, randValue(pi, r)});
            auto events = [&] { EventList ev; for (auto &v : vals) ev.param(0, v.first, v.second); return ev; };
            Inst A, B;
            A.open(48000, 512), B.open(48000, 512);
            A.p->stop_processing(A.p); // flush while not processing, as a host does
            EventList ea = events();
            A.params->flush(A.p, ea.list(), &outEvents);
            A.p->start_processing(A.p);
            EventList eb = events();
            B.block(64, [](long) { return 0.f; }, &eb);
            std::string diff;
            for (auto &pi : ps)
            {
                double va = 0, vb = 0;
                A.params->get_value(A.p, pi.id, &va), B.params->get_value(B.p, pi.id, &vb);
                if (std::fabs(va - vb) > 1e-9) diff += fmt(" %s (%g vs %g)", pi.name, va, vb);
            }
            const std::string s1 = A.save();
            Inst C;
            C.open(48000, 512);
            const bool loaded = C.load(s1);
            std::string diff2;
            for (auto &pi : ps)
            {
                double va = 0, vc = 0;
                A.params->get_value(A.p, pi.id, &va), C.params->get_value(C.p, pi.id, &vc);
                if (std::fabs(va - vc) > 1e-9) diff2 += fmt(" %s (%g vs %g)", pi.name, va, vc);
            }
            const std::string s2 = C.save();
            if (trial == 0 || !diff.empty() || !diff2.empty() || s1 != s2)
            {
                check(diff.empty(), "set by flush or by process: the same values (clap-validator param-set-events)", diff);
                check(loaded && diff2.empty(), "set by flush, saved and loaded: the same values (state-reproducibility)", diff2);
                check(s1 == s2, "saved again after loading: the same bytes (state-reproducibility-binary)", fmt("(%zu vs %zu bytes)", s1.size(), s2.size()));
            }
            A.close(), B.close(), C.close();
            if (!diff.empty() || !diff2.empty() || s1 != s2) break;
        }
    }

    // ---- 4c: the same as clap-validator runs it, never activated: init, set by flush, save; a new one: init, load, save
    if (want(4))
    {
        auto bare = [&]() {
            const clap_plugin_t *p = fac->create_plugin(fac, &host, desc->id);
            p->init(p);
            return p;
        };
        bool same = true;
        size_t n1 = 0, n2 = 0;
        for (int trial = 0; trial < 4 && same; ++trial)
        {
            Rng r{(uint64_t)trial * 31337 + 5};
            const clap_plugin_t *A = bare();
            auto *pa = (const clap_plugin_params_t *)A->get_extension(A, CLAP_EXT_PARAMS);
            auto *sa = (const clap_plugin_state_t *)A->get_extension(A, CLAP_EXT_STATE);
            EventList ev;
            for (auto &pi : ps) if (!(pi.flags & (CLAP_PARAM_IS_HIDDEN | CLAP_PARAM_IS_READONLY))) ev.param(0, pi.id, randValue(pi, r));
            pa->flush(A, ev.list(), &outEvents);
            Mem m1;
            clap_ostream_t o1{&m1, memWrite};
            sa->save(A, &o1);
            const clap_plugin_t *B = bare();
            auto *sb = (const clap_plugin_state_t *)B->get_extension(B, CLAP_EXT_STATE);
            Mem in{m1.s, 0};
            clap_istream_t is{&in, memRead};
            sb->load(B, &is);
            Mem m2;
            clap_ostream_t o2{&m2, memWrite};
            sb->save(B, &o2);
            same = m1.s == m2.s, n1 = m1.s.size(), n2 = m2.s.size();
            A->destroy(A), B->destroy(B);
        }
        check(same, "never activated (as clap-validator runs it): set, saved, loaded, saved again: the same bytes", fmt("(%zu vs %zu bytes)", n1, n2));
    }

    // ---- 5: the tail. Patter's echoes can last for ever (Feedback to 110 %, Freeze, Climb, the Resonator): the tail is
    // either finite and true for the settings, or infinite. It must never be announced as changed while running: through
    // clap-wrapper a VST3 host then restarts the plugin (from the audio thread), which clears the echoes.
    if (want(5))
    {
        Inst I;
        I.open(48000, 512);
        check(I.tail != nullptr, "the plugin reports its tail (clap tail extension)", "(without it the VST3 says there is none, and hosts may cut the echoes off)");
        if (I.tail)
        {
            const int changed0 = nTailChanged.load();
            const uint32_t t0 = I.tail->get(I.p);
            std::vector<float> out;
            I.run(4800, 512, [&](long i) { return i < 4800 ? plucks(i, I.sr) : 0.f; }, &out); // the default sound, a short pluck
            const bool infinite = t0 >= INT32_MAX;
            const long wait = infinite ? (long)(48000 * 30) : (long)t0;
            out.clear();
            I.run(wait, 512, [](long) { return 0.f; }, &out);
            std::vector<float> after;
            I.run(48000, 512, [](long) { return 0.f; }, &after);
            double pk = 0;
            for (float x : after) pk = std::max(pk, (double)std::fabs(x));
            check(pk < 1e-4, infinite ? "infinite tail; the default sound still dies away to silence (under -80 dBFS within 30 s), so bounces end"
                                      : "after the reported tail the output is silent (under -80 dBFS)",
                  fmt("(tail %s, peak after %.1f dBFS)", infinite ? "infinite" : fmt("%.2f s", t0 / 48000.0).c_str(), 20 * std::log10(std::max(pk, 1e-12))));
            for (auto &pi : ps)
                if (!std::strcmp(pi.name, "Feedback"))
                {
                    EventList ev;
                    ev.param(0, pi.id, 1.05);
                    I.block(512, [](long) { return 0.f; }, &ev);
                }
            I.run(4096, 512, [](long) { return 0.f; });
            const uint32_t t1 = I.tail->get(I.p);
            check(t1 >= INT32_MAX, "feedback over 100 %: the tail is infinite", fmt("(%u)", t1));
            check(nTailChanged.load() == changed0, "the tail is never announced as changed while running", fmt("(%d announcements)", nTailChanged.load() - changed0));
        }
        I.close();
    }

    // ---- 6: sample rates and block sizes
    if (want(6))
    {
        const double rates[] = {22050, 44100, 48000, 88200, 96000, 176400, 192000, 352800, 384000};
        const int maxBlocks[] = {1, 32, 4096, 8192};
        std::string bad;
        for (double sr : rates)
            for (int mb : maxBlocks)
            {
                if (quick && mb != 4096) continue;
                Inst I;
                I.open(sr, mb);
                I.send("preset factory 9");
                Rng r{(uint64_t)sr + (uint64_t)mb};
                const long frames = (long)(sr * (mb == 1 ? 0.1 : 1.0));
                for (long pos = 0; pos < frames;)
                {
                    const int n = 1 + r.i(mb);
                    I.block(n, [&](long i) { return plucks(i, sr); }, nullptr);
                    pos += n;
                }
                if (I.nonFinite) bad += fmt(" %.0f/%d", sr, mb);
                I.close();
            }
        check(bad.empty(), "22.05-384 kHz, max blocks 1-8192, random block lengths: runs and stays finite", bad.empty() ? "" : "(bad:" + bad + ")");
    }

    // ---- 7: CPU spikes when one setting changes
    if (!quick && want(7))
    {
        const double blockSec = 128 / 48000.0;
        struct Spike { double worst; std::string name; double v; };
        std::vector<Spike> spikes;
        for (int presetIdx : {-1, 9})
        {
            for (auto &pi : sound)
            {
                Inst I;
                I.open(48000, 128);
                if (presetIdx >= 0) I.send("preset factory " + std::to_string(presetIdx));
                I.run(48000, 128, [&](long i) { return plucks(i, I.sr); });
                I.timeBlocks = true;
                I.run(128 * 40, 128, [&](long i) { return plucks(i, I.sr); });
                std::vector<double> steady = I.blockSec;
                std::sort(steady.begin(), steady.end());
                const double med = steady[steady.size() / 2];
                I.blockSec.clear();
                Rng r{pi.id * 31ull + 5};
                double worst = 0, v = 0;
                for (int k = 0; k < 6; ++k)
                {
                    EventList ev;
                    v = randValue(pi, r);
                    ev.param(0, pi.id, v);
                    I.block(128, [&](long i) { return plucks(i, I.sr); }, &ev);
                    I.run(128 * 7, 128, [&](long i) { return plucks(i, I.sr); });
                }
                for (double s : I.blockSec) worst = std::max(worst, s);
                spikes.push_back({worst / blockSec, fmt("%s%s", pi.name, presetIdx >= 0 ? " (preset 9)" : ""), med / blockSec});
                I.close();
            }
        }
        std::sort(spikes.begin(), spikes.end(), [](auto &a, auto &b) { return a.worst > b.worst; });
        std::printf("--    worst block after one setting changes (128 samples at 48 kHz; 100 %% = a dropout):\n");
        for (size_t k = 0; k < std::min<size_t>(15, spikes.size()); ++k)
            std::printf("        %6.0f %%  %s (steady median %.0f %%)\n", 100 * spikes[k].worst, spikes[k].name.c_str(), 100 * spikes[k].v);
        int over = 0;
        for (auto &s : spikes) over += s.worst > 0.7;
        if (over) warn("settings whose change makes one 128-sample block take over 70 % of its time", fmt("(%d; the list above)", over));
        else check(true, "no setting change makes a 128-sample block take over 70 % of its time");
    }

    // ---- 9: Clear and a host reset (clap-wrapper resets the plugin each time a VST3 host stops processing it): the
    // block they land in must not take longer than its own time (128 samples), at 48 and 192 kHz
    if (want(9))
    {
        clap_id clearId = 0;
        for (auto &pi : ps) if (!std::strcmp(pi.name, "Clear")) clearId = pi.id;
        for (double sr : {48000.0, 192000.0})
        {
            const double blockSec = 128 / sr;
            double worstClear = 0, worstReset = 0, worstSteady = 0;
            Inst I;
            I.open(sr, 128);
            I.send("preset factory 9");
            I.run((long)sr, 128, [&](long i) { return plucks(i, sr); }); // warm (pages touched)
            for (int k = 0; k < 5; ++k)
            {
                I.worstSec = 0;
                I.run(128 * 20, 128, [&](long i) { return plucks(i, sr); });
                worstSteady = std::max(worstSteady, I.worstSec);
                EventList ev;
                ev.param(0, clearId, 1.0);
                I.worstSec = 0;
                I.block(128, [&](long i) { return plucks(i, sr); }, &ev);
                I.run(128 * 4, 128, [&](long i) { return plucks(i, sr); });
                worstClear = std::max(worstClear, I.worstSec);
                I.p->reset(I.p); // the host's reset ([audio-thread]); its work lands in the next blocks
                I.worstSec = 0;
                I.run(128 * 5, 128, [&](long i) { return plucks(i, sr); });
                worstReset = std::max(worstReset, I.worstSec);
            }
            // and Clear empties the echoes at once: with no input, the output is silent from the next block
            {
                EventList ev;
                ev.param(0, clearId, 1.0);
                I.run((long)(sr * 0.5), 128, [&](long i) { return plucks(i, sr); });
                I.block(128, [](long) { return 0.f; }, &ev);
                std::vector<float> after;
                I.run((long)(sr * 2), 128, [](long) { return 0.f; }, &after);
                double pk = 0;
                for (float x : after) pk = std::max(pk, (double)std::fabs(x));
                check(pk < 1e-5, fmt("Clear at %.0f kHz empties the echoes at once (no input: silence)", sr / 1000), fmt("(peak after %.1f dBFS)", 20 * std::log10(std::max(pk, 1e-12))));
            }
            I.close();
            const double ratio = std::max(worstClear, worstReset) / blockSec;
            check(ratio < 0.7, fmt("Clear and a host reset at %.0f kHz: the block they land in takes under 70 %% of its time", sr / 1000),
                  fmt("(Clear %.0f %%, reset %.0f %%, steady worst %.0f %% of a 128-sample block)", 100 * worstClear / blockSec, 100 * worstReset / blockSec, 100 * worstSteady / blockSec));
        }
    }

    // ---- 10: automation, as a DAW sends it: one knob moving every block, and a curve sending a value every 16 samples
    // (the plugin splits the block at each event). Mean and worst block, 128 samples at 48 kHz.
    if (want(0))
    {
        clap_id mixId = 0;
        for (auto &pi : ps) if (!std::strcmp(pi.name, "Mix")) mixId = pi.id;
        for (int preset : {-1, 9})
            for (int every : {0, 128, 16})
            {
                Inst I;
                I.open(48000, 128);
                if (preset >= 0) I.send("preset factory " + std::to_string(preset));
                I.run(48000, 128, [&](long i) { return plucks(i, I.sr); });
                I.timeBlocks = true;
                for (int b = 0; b < 1500; ++b)
                {
                    EventList ev;
                    if (every > 0)
                        for (int t = 0; t < 128; t += every) ev.param((uint32_t)t, mixId, 0.3 + 0.2 * std::sin((b * 128 + t) * 0.0005));
                    I.block(128, [&](long i) { return plucks(i % 192000, I.sr); }, &ev);
                }
                double mean = 0, worst = 0;
                for (double x : I.blockSec) mean += x, worst = std::max(worst, x);
                mean /= (double)I.blockSec.size();
                const double bs = 128 / 48000.0;
                std::printf("--    %-9s %-34s mean %5.1f %%  worst %5.1f %% of a 128-sample block\n", preset < 0 ? "default" : "preset 9",
                            every == 0 ? "no automation" : every == 128 ? "Mix automated (one value a block)" : "Mix automated (a value every 16 samples)", 100 * mean / bs, 100 * worst / bs);
                if (every == 16) check(mean / bs < 0.5, fmt("dense automation (%s): mean under 50 %% of the block", preset < 0 ? "default" : "preset 9"), fmt("(%.0f %%)", 100 * mean / bs));
                I.close();
            }
    }

    // ---- 11 (run on its own: "b"): every factory preset at 64- and 128-sample blocks, 48 kHz: mean and worst block
    if (only.find('b') != std::string::npos)
    {
        for (int blk : {64, 128})
            for (int k = 0; k < 17; ++k)
            {
                Inst I;
                I.open(48000, blk);
                I.send("preset factory " + std::to_string(k));
                I.run(48000, blk, [&](long i) { return plucks(i, I.sr); });
                I.timeBlocks = true;
                I.run(48000 * 8, blk, [&](long i) { return plucks(i % 192000, I.sr); });
                std::vector<double> v = I.blockSec;
                std::sort(v.begin(), v.end());
                double mean = 0;
                for (double x : v) mean += x;
                mean /= (double)v.size();
                const double bs = blk / 48000.0;
                std::printf("--    %3d samples, preset %2d: mean %5.1f %%  99.9th %5.1f %%  worst %5.1f %%\n", blk, k, 100 * mean / bs, 100 * v[v.size() * 999 / 1000] / bs, 100 * v.back() / bs);
                I.close();
            }
    }

    // ---- 12 (on its own: "c"): which setting changes are expensive, from many random states (each change timed alone,
    // the block it lands in and the next three; 128 samples at 48 kHz). Prints the worst per setting.
    if (only.find('c') != std::string::npos)
    {
        std::vector<double> worstOf(sound.size(), 0.0);
        std::vector<std::string> worstWhere(sound.size());
        const double bs = 128 / 48000.0;
        for (int st = 0; st < 24; ++st)
        {
            Rng r{(uint64_t)st * 104729ull + 3};
            Inst I;
            I.open(48000, 128);
            I.send("preset factory " + std::to_string(st % 17));
            {
                EventList ev;
                for (auto &pi : sound) if (r.u() < 0.5) ev.param(0, pi.id, randValue(pi, r));
                I.block(128, [&](long i) { return plucks(i, I.sr); }, &ev);
            }
            I.run(48000, 128, [&](long i) { return plucks(i % 192000, I.sr); });
            for (size_t k = 0; k < sound.size(); ++k)
            {
                const auto &pi = sound[k];
                double old = 0;
                I.params->get_value(I.p, pi.id, &old);
                EventList ev;
                ev.param(0, pi.id, randValue(pi, r));
                I.worstSec = 0;
                I.block(128, [&](long i) { return plucks(i % 192000, I.sr); }, &ev);
                I.run(128 * 3, 128, [&](long i) { return plucks(i % 192000, I.sr); });
                if (I.worstSec > worstOf[k]) worstOf[k] = I.worstSec, worstWhere[k] = fmt("state %d", st);
                EventList back;
                back.param(0, pi.id, old);
                I.block(128, [&](long i) { return plucks(i % 192000, I.sr); }, &back);
            }
            I.close();
        }
        std::vector<size_t> idx(sound.size());
        for (size_t k = 0; k < idx.size(); ++k) idx[k] = k;
        std::sort(idx.begin(), idx.end(), [&](size_t a, size_t b) { return worstOf[a] > worstOf[b]; });
        for (size_t q = 0; q < 25; ++q)
            std::printf("--    %6.0f %%  %s (%s)\n", 100 * worstOf[idx[q]] / bs, sound[idx[q]].name, worstWhere[idx[q]].c_str());
    }

    // ---- 13 (on its own: "d"): the random states of 12, steady (nothing changing): mean, 99.9th and worst block,
    // and the settings of the heaviest one
    if (only.find('d') != std::string::npos)
    {
        const double bs = 128 / 48000.0;
        for (int st = 0; st < 24; ++st)
        {
            Rng r{(uint64_t)st * 104729ull + 3};
            Inst I;
            I.open(48000, 128);
            I.send("preset factory " + std::to_string(st % 17));
            std::vector<std::pair<std::string, double>> set;
            {
                EventList ev;
                for (auto &pi : sound) if (r.u() < 0.5) { const double v = randValue(pi, r); ev.param(0, pi.id, v); set.push_back({pi.name, v}); }
                I.block(128, [&](long i) { return plucks(i, I.sr); }, &ev);
            }
            I.run(48000, 128, [&](long i) { return plucks(i % 192000, I.sr); });
            I.timeBlocks = true;
            I.run(48000 * 6, 128, [&](long i) { return plucks(i % 192000, I.sr); });
            std::vector<double> v = I.blockSec;
            std::sort(v.begin(), v.end());
            double mean = 0;
            for (double x : v) mean += x;
            mean /= (double)v.size();
            std::printf("--    state %2d (preset %2d): mean %5.1f %%  99.9th %5.1f %%  worst %5.1f %%\n", st, st % 17, 100 * mean / bs, 100 * v[v.size() * 999 / 1000] / bs, 100 * v.back() / bs);
            if (only.find('v') != std::string::npos && v.back() / bs > 0.7)
                for (auto &kv : set) std::printf("          %s = %.3f\n", kv.first.c_str(), kv.second);
            I.close();
        }
    }

    // ---- 14 (on its own: "e", with a state number after it, e.g. e12): which settings of that random state make its
    // heavy blocks (bisects: drops halves of the settings while the worst block stays heavy)
    if (only.find('e') != std::string::npos)
    {
        const int st = std::atoi(only.c_str() + only.find('e') + 1);
        const double bs = 128 / 48000.0;
        Rng r{(uint64_t)st * 104729ull + 3};
        std::vector<std::pair<const clap_param_info_t *, double>> set;
        for (auto &pi : sound) if (r.u() < 0.5) set.push_back({&pi, randValue(pi, r)});
        auto worstWith = [&](const std::vector<bool> &use) {
            Inst I;
            I.open(48000, 128);
            I.send("preset factory " + std::to_string(st % 17));
            EventList ev;
            for (size_t k = 0; k < set.size(); ++k) if (use[k]) ev.param(0, set[k].first->id, set[k].second);
            I.block(128, [&](long i) { return plucks(i, I.sr); }, &ev);
            I.run(48000, 128, [&](long i) { return plucks(i % 192000, I.sr); });
            I.timeBlocks = true;
            I.run(48000 * 4, 128, [&](long i) { return plucks(i % 192000, I.sr); });
            double w = 0;
            for (double x : I.blockSec) w = std::max(w, x);
            I.close();
            return w / bs;
        };
        std::vector<bool> use(set.size(), true);
        const double all = worstWith(use);
        std::printf("--    state %d: worst %.0f %% with all %zu settings\n", st, 100 * all, set.size());
        for (size_t g = set.size() / 2; g >= 1; g /= 2)
            for (size_t a = 0; a < set.size(); a += g)
            {
                std::vector<bool> u = use;
                bool any = false;
                for (size_t k = a; k < std::min(set.size(), a + g); ++k) if (u[k]) u[k] = false, any = true;
                if (!any) continue;
                if (worstWith(u) > 0.6 * all) use = u;
            }
        std::printf("--    the settings that make it heavy (worst %.0f %% with only these, %.0f %% with none):\n", 100 * worstWith(use), 100 * worstWith(std::vector<bool>(set.size(), false)));
        for (size_t k = 0; k < set.size(); ++k) if (use[k]) std::printf("--       %s = %.4g\n", set[k].first->name, set[k].second);
    }

    // ---- 15 (on its own: "f"): every random state of 13 with Mix automated (a value every block): mean and worst
    if (only.find('f') != std::string::npos)
    {
        const double bs = 128 / 48000.0;
        clap_id mixId = 0;
        for (auto &pi : ps) if (!std::strcmp(pi.name, "Mix")) mixId = pi.id;
        for (int st = 0; st < 24; ++st)
        {
            Rng r{(uint64_t)st * 104729ull + 3};
            Inst I;
            I.open(48000, 128);
            I.send("preset factory " + std::to_string(st % 17));
            {
                EventList ev;
                for (auto &pi : sound) if (r.u() < 0.5) ev.param(0, pi.id, randValue(pi, r));
                I.block(128, [&](long i) { return plucks(i, I.sr); }, &ev);
            }
            I.run(48000, 128, [&](long i) { return plucks(i % 192000, I.sr); });
            I.timeBlocks = true;
            for (int b = 0; b < 2000; ++b)
            {
                EventList ev;
                ev.param(0, mixId, 0.3 + 0.2 * std::sin(b * 0.01));
                I.block(128, [&](long i) { return plucks(i % 192000, I.sr); }, &ev);
            }
            double mean = 0, worst = 0;
            for (double x : I.blockSec) mean += x, worst = std::max(worst, x);
            mean /= (double)I.blockSec.size();
            std::printf("--    state %2d, Mix automated: mean %5.1f %%  worst %5.1f %%\n", st, 100 * mean / bs, 100 * worst / bs);
            I.close();
        }
    }

    // ---- 8: two writers to the host's event queue
    if (want(8))
    {
        Inst I;
        I.open(48000, 256);
        clap_id clearId = 0, mixId = 0;
        for (auto &pi : ps) { if (!std::strcmp(pi.name, "Clear")) clearId = pi.id; if (!std::strcmp(pi.name, "Mix")) mixId = pi.id; }
        nGestureBegin = 0, nGestureEnd = 0;
        std::atomic<bool> stop{false};
        std::thread audio([&] {
            while (!stop)
            {
                EventList ev;
                ev.param(0, clearId, 1.0); // Clear springs back: the audio thread reports it to the host
                I.block(64, [](long) { return 0.f; }, &ev);
            }
        });
        for (int k = 0; k < 3000; ++k) // the window: a knob dragged (begin, set, end), at a pace a hand could manage
        {
            I.send(fmt("begin %u", mixId)), I.send(fmt("set %u %.3f", mixId, 0.2 + 0.6 * (k % 10) / 10.0)), I.send(fmt("end %u", mixId));
            std::this_thread::sleep_for(std::chrono::microseconds(150));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        stop = true;
        audio.join();
        I.run(64 * 40, 64, [](long) { return 0.f; }); // drain
        check(nGestureBegin == nGestureEnd && nGestureBegin == 3000, "every gesture the window starts reaches the host and ends",
              fmt("(begins %d, ends %d, of 3000)", nGestureBegin.load(), nGestureEnd.load()));
        I.close();
    }

    entry->deinit();
    std::printf(fails ? "%d FAILED, %d warnings\n" : "all passed, %d warnings\n", fails ? fails : warns, warns);
    return fails ? 1 : 0;
}
