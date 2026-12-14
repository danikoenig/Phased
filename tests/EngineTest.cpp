#include "../Source/Engine.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

static int fails = 0;
static void check (bool ok, const char* what) { printf ("%s  %s\n", ok ? "OK  " : "FAIL", what); if (! ok) ++fails; }

struct Result { std::vector<float> l, r; };

static Result render (double sr, PhasedParams p, int seconds = 6, int block = 256)
{
    PhasedEngine e; e.prepare (sr);
    const int n = (int) sr * seconds;
    Result out { std::vector<float> ((size_t) n), std::vector<float> ((size_t) n) };
    unsigned s = 1;
    for (int i = 0; i < n; ++i)
    {
        s = s * 1664525u + 1013904223u;
        const float v = i < n / 2 ? ((float) (s >> 8) / 16777216.0f - 0.5f) * 0.6f : 0.0f;
        out.l[(size_t) i] = out.r[(size_t) i] = v;
    }
    for (int i = 0; i < n; i += block)
        e.process (out.l.data() + i, out.r.data() + i, std::min (block, n - i), p);
    return out;
}

static float maxAbs (const std::vector<float>& v, size_t from, size_t to)
{ float m = 0; for (size_t i = from; i < to; ++i) m = std::max (m, std::fabs (v[i])); return m; }

static float maxDiff (const std::vector<float>& a, const std::vector<float>& b)
{ float m = 0; for (size_t i = 0; i < a.size(); ++i) m = std::max (m, std::fabs (a[i] - b[i])); return m; }

int main()
{
    for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        PhasedParams p; p.rate = 8.0f; p.color = p.ensemble = true; p.width = p.echo = p.reverb = 1.0f;
        const auto o = render (sr, p, 60);
        bool finite = true;
        for (float v : o.l) finite = finite && std::isfinite (v);
        for (float v : o.r) finite = finite && std::isfinite (v);
        check (finite, "keine NaN/Inf bei Extremwerten");
        check (maxAbs (o.l, 0, o.l.size()) < 4.0f, "Pegel bleibt begrenzt");
        check (maxAbs (o.l, o.l.size() - (size_t) sr / 2, o.l.size()) < 0.01f, "Echo und Hall klingen aus");
    }
    PhasedParams p;
    p.width = 0.0f; p.ensemble = true; p.echo = 0.5f;
    auto o = render (48000, p);
    check (maxDiff (o.l, o.r) < 1.0e-6f, "Width 0 = mono");
    p.width = 1.0f;
    o = render (48000, p);
    check (maxDiff (o.l, o.r) > 0.1f, "Width 100 = stereo");

    PhasedParams off; off.on = false;
    const auto ref = render (48000, [] { PhasedParams q; q.mix = 0.0f; return q; }());
    check (maxDiff (render (48000, off).l, ref.l) < 1.0e-6f, "Bypass = unveraendert (wie Mix 0)");

    {
        // trockenes Signal kommt genau um die gemeldete Latenz verzoegert
        PhasedParams d; d.mix = 0.0f;
        PhasedEngine e; e.prepare (48000);
        std::vector<float> l (512, 0.0f), r (512, 0.0f); l[0] = r[0] = 1.0f;
        e.process (l.data(), r.data(), 512, d);
        check (l[PhasedEngine::latency] > 0.99f && std::fabs (l[PhasedEngine::latency - 1]) < 1.0e-6f, "Latenz stimmt");
    }
    {
        // Echo im Tempo: bei 120 BPM kommt links nach 375 ms und rechts nach 500 ms etwas an
        PhasedParams s; s.echo = 1.0f; s.reverb = 0.0f; s.width = 1.0f; s.bpm = 120.0f;
        PhasedParams dry = s; dry.echo = 0.0f;
        auto imp = [] (const PhasedParams& q)
        {
            PhasedEngine e; e.prepare (48000);
            Result o { std::vector<float> (48000, 0.0f), std::vector<float> (48000, 0.0f) };
            o.l[0] = o.r[0] = 0.5f;
            e.process (o.l.data(), o.r.data(), 48000, q);
            return o;
        };
        const auto a = imp (s), b = imp (dry);
        auto onset = [] (const std::vector<float>& x, const std::vector<float>& y)
        {
            // erster deutlicher Unterschied zum Signal ohne Echo (Pegelausgleich beachten)
            for (size_t i = 2000; i < x.size(); ++i) if (std::fabs (x[i] - y[i]) > 0.01f) return (int) i;
            return -1;
        };
        const int oL = onset (a.l, b.l), oR = onset (a.r, b.r);
        check (std::abs (oL - (18000 + 64)) < 200, "Echo links = 3/16");
        check (std::abs (oR - (24000 + 64)) < 200, "Echo rechts = 1/4");
    }
    check (maxDiff (render (48000, p, 6, 1).l, render (48000, p, 6, 1024).l) < 1.0e-5f, "Blockgroesse egal");
    return fails == 0 ? 0 : 1;
}
