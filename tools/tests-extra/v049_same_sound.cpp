// Patter: does a change leave the sound alone? Renders the same cases through two builds and compares them.
//   v049_same_sound old/Patter.clap new/Patter.clap [tolerance]
// Cases: every factory and pattern preset (6 s of plucks), then random settings (the same values sent to both), at
// 48 kHz with 512-sample blocks, and a few presets at 96 kHz with odd block lengths. A fix that is not meant to change
// the sound must come out identical (difference 0, or under the tolerance, default 1e-6).
#include <clap/clap.h>
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
static void *dlopen(const char *path, int) { return (void *)LoadLibraryA(path); }
static void *dlsym(void *lib, const char *name) { return (void *)GetProcAddress((HMODULE)lib, name); }
#define RTLD_NOW 0
#define RTLD_LOCAL 0
#else
#include <dlfcn.h>
#endif

static const void *hostExt(const clap_host_t *, const char *) { return nullptr; }
static void hostNop(const clap_host_t *) {}
static clap_host_t host = {CLAP_VERSION_INIT, nullptr, "v049-same-sound", "Patter", "", "1", hostExt, hostNop, hostNop, hostNop};
static bool pushNop(const clap_output_events_t *, const clap_event_header_t *) { return true; }
static clap_output_events_t outEvents = {nullptr, pushNop};
struct TestBridge { void (*send)(const clap_plugin_t *, const char *); const char *(*poll)(const clap_plugin_t *); };
struct Ev { uint32_t time; clap_id id; double v; };
struct List
{
    std::vector<clap_event_param_value_t> e;
    clap_input_events_t in{};
    static uint32_t size(const clap_input_events_t *l) { return (uint32_t)((List *)l->ctx)->e.size(); }
    static const clap_event_header_t *get(const clap_input_events_t *l, uint32_t i) { return &((List *)l->ctx)->e[i].header; }
    const clap_input_events_t *list() { in.ctx = this, in.size = size, in.get = get; return &in; }
};
struct Lib
{
    const clap_plugin_factory_t *fac{nullptr};
    const clap_plugin_descriptor_t *desc{nullptr};
    bool open(const char *path)
    {
        void *lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        if (!lib) return false;
        auto *entry = (const clap_plugin_entry_t *)dlsym(lib, "clap_entry");
        entry->init(path);
        fac = (const clap_plugin_factory_t *)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
        desc = fac->get_plugin_descriptor(fac, 0);
        return true;
    }
};
struct Rng
{
    uint64_t s;
    uint32_t n() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 11); }
    double u() { return n() / 4294967296.0; }
    int i(int k) { return k <= 1 ? 0 : (int)(n() % (uint32_t)k); }
};
struct Case { std::string name, preset; std::vector<Ev> evs; double sr; int blockMin, blockMax; double secs; double clearAt = -1; clap_id clearId = 0; };

static std::vector<float> render(Lib &L, const Case &c)
{
    const clap_plugin_t *p = L.fac->create_plugin(L.fac, &host, L.desc->id);
    p->init(p);
    auto *tb = (const TestBridge *)p->get_extension(p, "com.otiskanno.patter/test-bridge");
    p->activate(p, c.sr, 1, 4096);
    p->start_processing(p);
    if (!c.preset.empty()) tb->send(p, c.preset.c_str());
    const long frames = (long)(c.sr * c.secs);
    std::vector<float> out;
    out.reserve((size_t)frames * 2);
    std::vector<float> il(4096), ir(4096), ol(4096), orr(4096);
    Rng r{12345};
    double beats = 0;
    bool first = true;
    for (long pos = 0; pos < frames;)
    {
        const int n = (int)std::min<long>(c.blockMin + r.i(c.blockMax - c.blockMin + 1), frames - pos);
        for (int i = 0; i < n; ++i)
        {
            const long t = pos + i, per = (long)(c.sr / 2), k = t / per, j = t % per;
            const double f = 220.0 * std::pow(2.0, ((k * 5) % 12) / 12.0);
            il[(size_t)i] = ir[(size_t)i] = t < (long)(c.sr * 4) ? (float)(0.4 * std::sin(6.283185307 * f * j / c.sr) * std::exp(-j / (c.sr / 8))) : 0.f;
        }
        float *ins[2] = {il.data(), ir.data()}, *outs[2] = {ol.data(), orr.data()};
        clap_audio_buffer_t bi{}, bo{};
        bi.data32 = ins, bi.channel_count = 2, bo.data32 = outs, bo.channel_count = 2;
        clap_event_transport_t tr{};
        tr.header = {sizeof(tr), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_TRANSPORT, 0};
        tr.flags = CLAP_TRANSPORT_HAS_TEMPO | CLAP_TRANSPORT_HAS_BEATS_TIMELINE | CLAP_TRANSPORT_IS_PLAYING;
        tr.tempo = 120, tr.song_pos_beats = (clap_beattime)std::llround(beats * CLAP_BEATTIME_FACTOR);
        List ev;
        if (first)
            for (auto &e : c.evs)
            {
                clap_event_param_value_t x{};
                x.header = {sizeof(x), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
                x.param_id = e.id, x.note_id = -1, x.port_index = -1, x.channel = -1, x.key = -1, x.value = e.v;
                ev.e.push_back(x);
            }
        first = false;
        if (c.clearAt >= 0 && pos <= (long)(c.clearAt * c.sr) && pos + n > (long)(c.clearAt * c.sr)) // Clear, half way
        {
            clap_event_param_value_t x{};
            x.header = {sizeof(x), (uint32_t)((long)(c.clearAt * c.sr) - pos), CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
            x.param_id = c.clearId, x.note_id = -1, x.port_index = -1, x.channel = -1, x.key = -1, x.value = 1.0;
            ev.e.push_back(x);
        }
        clap_process_t pr{};
        pr.steady_time = pos, pr.frames_count = (uint32_t)n, pr.transport = &tr;
        pr.audio_inputs = &bi, pr.audio_outputs = &bo, pr.audio_inputs_count = pr.audio_outputs_count = 1;
        pr.in_events = ev.list(), pr.out_events = &outEvents;
        p->process(p, &pr);
        for (int i = 0; i < n; ++i) out.push_back(ol[(size_t)i]), out.push_back(orr[(size_t)i]);
        pos += n, beats += n / c.sr * 2.0;
    }
    p->stop_processing(p), p->deactivate(p), p->destroy(p);
    return out;
}

int main(int argc, char **argv)
{
    if (argc < 3) { std::printf("usage: v049_same_sound old.clap new.clap [tolerance]\n"); return 2; }
    const double tol = argc > 3 ? std::atof(argv[3]) : 1e-6;
    Lib A, B;
    if (!A.open(argv[1]) || !B.open(argv[2])) { std::printf("FAIL  could not load the plugins\n"); return 2; }
    // the parameters, from the new build
    std::vector<clap_param_info_t> ps;
    {
        const clap_plugin_t *p = B.fac->create_plugin(B.fac, &host, B.desc->id);
        p->init(p);
        auto *pa = (const clap_plugin_params_t *)p->get_extension(p, CLAP_EXT_PARAMS);
        for (uint32_t k = 0; k < pa->count(p); ++k) { clap_param_info_t in{}; pa->get_info(p, k, &in); if (std::strcmp(in.name, "Clear") && std::strcmp(in.name, "MIDI Rec")) ps.push_back(in); }
        p->destroy(p);
    }
    std::vector<Case> cases;
    for (int k = 0; k < 49; ++k) cases.push_back({"preset " + std::to_string(k), "preset factory " + std::to_string(k), {}, 48000, 512, 512, 6.0});
    for (int t = 0; t < 24; ++t)
    {
        Rng r{(uint64_t)t * 7919 + 17};
        Case c{"random settings " + std::to_string(t), t % 2 ? "preset factory " + std::to_string(t % 17) : "", {}, 48000, 512, 512, 5.0};
        for (int k = 0; k < 60; ++k)
        {
            const auto &pi = ps[(size_t)r.i((int)ps.size())];
            const double x = r.u();
            double v = x < 0.15 ? pi.min_value : x < 0.3 ? pi.max_value : pi.min_value + r.u() * (pi.max_value - pi.min_value);
            if (pi.flags & CLAP_PARAM_IS_STEPPED) v = std::round(v);
            c.evs.push_back({0, pi.id, v});
        }
        cases.push_back(c);
    }
    for (int k : {0, 4, 9, 12, 16}) cases.push_back({"preset " + std::to_string(k) + " at 96 kHz, odd blocks", "preset factory " + std::to_string(k), {}, 96000, 1, 700, 3.0});
    clap_id clearId = 0;
    {
        const clap_plugin_t *p = B.fac->create_plugin(B.fac, &host, B.desc->id);
        p->init(p);
        auto *pa = (const clap_plugin_params_t *)p->get_extension(p, CLAP_EXT_PARAMS);
        for (uint32_t k = 0; k < pa->count(p); ++k) { clap_param_info_t in{}; pa->get_info(p, k, &in); if (!std::strcmp(in.name, "Clear")) clearId = in.id; }
        p->destroy(p);
    }
    for (int k = 0; k < 17; ++k) // Clear half way through every factory sound
    {
        Case c{"preset " + std::to_string(k) + ", Clear at 2.3 s", "preset factory " + std::to_string(k), {}, 48000, 512, 512, 5.0};
        c.clearAt = 2.3, c.clearId = clearId;
        cases.push_back(c);
    }
    int bad = 0;
    double worst = 0;
    std::string worstName;
    for (auto &c : cases)
    {
        const auto a = render(A, c), b = render(B, c);
        double d = a.size() == b.size() ? 0 : 1e9, pk = 0;
        for (size_t i = 0; i < std::min(a.size(), b.size()); ++i)
        {
            const double x = a[i], y = b[i];
            if (std::isfinite(x) != std::isfinite(y)) d = 1e9;
            else if (std::isfinite(x)) d = std::max(d, std::fabs(x - y)), pk = std::max(pk, std::fabs(x));
        }
        if (d > worst) worst = d, worstName = c.name;
        if (d > tol) { ++bad; std::printf("DIFF  %-36s largest difference %.3g (peak %.3f)\n", c.name.c_str(), d, pk); }
    }
    std::printf("%s  %zu cases: %s (largest difference %.3g%s%s)\n", bad ? "FAIL" : "ok  ", cases.size(), bad ? "some sound different" : "the same sound", worst,
                worstName.empty() ? "" : ", in ", worstName.c_str());
    return bad ? 1 : 0;
}
