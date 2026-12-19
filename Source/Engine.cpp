#include "Engine.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr float pi = 3.14159265358979f;
    // Dreieck 0..1, an den Umkehrpunkten leicht gerundet
    float triangle (double p)
    {
        p -= std::floor (p);
        const float t = (float) (p < 0.5 ? 2.0 * p : 2.0 - 2.0 * p);
        return 0.8f * t + 0.2f * (0.5f - 0.5f * std::cos (pi * t));
    }
}

void PhasedEngine::prepare (double sampleRate)
{
    sr = sampleRate > 0.0 ? sampleRate : 44100.0;
    for (auto& d : ens)      d.resize ((int) (0.05 * sr) + 4);
    for (auto& d : echoLine) d.resize ((int) (2.0 * sr) + 4);
    for (auto& d : dryLine)  d.resize (latency + 2);
    factor = sr < 60000.0 ? 4 : 2;
    for (auto& o : over) o.prepare (factor);
    verb.prepare (sr);
    reset();
}

void PhasedEngine::reset()
{
    for (int c = 0; c < 2; ++c)
    {
        std::fill (z[c], z[c] + 4, 0.0f);
        fb[c] = lp[c] = hp[c] = lfoOut[c] = 0.0f;
        std::fill (ens[c].buf.begin(), ens[c].buf.end(), 0.0f);
        std::fill (echoLine[c].buf.begin(), echoLine[c].buf.end(), 0.0f);
        std::fill (dryLine[c].buf.begin(), dryLine[c].buf.end(), 0.0f);
        over[c].prepare (factor);
    }
    phase = ensSlow = ensFast = 0.0;
    verb.reset();
    outPeak = 0.0f;
    first = true;
}

void PhasedEngine::process (float* left, float* right, int numSamples, const PhasedParams& p)
{
    float* io[2] = { left, right };
    const float tColor = p.color ? 1.0f : 0.0f, tEns = p.ensemble ? 1.0f : 0.0f, tOn = p.on ? 1.0f : 0.0f;
    if (first)
    {
        sRate = p.rate; sColor = tColor; sEns = tEns; sWidth = p.width; sEcho = p.echo; sVerb = p.reverb; sMix = p.mix; sOn = tOn;
        sTime[0] = -1.0f;
        first = false;
    }
    const float k = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));   // Glaettung 20 ms
    const float lpK = 1.0f - std::exp (-2.0f * pi * 4500.0f / (float) sr);
    const float hpK = 1.0f - std::exp (-2.0f * pi * 180.0f / (float) sr);
    const float ms = (float) sr * 0.001f;
    // frei: 430 / 645 ms, im Tempo: 3/16 und 1/4
    float timeL = 430.0f * ms, timeR = 645.0f * ms;
    if (p.bpm > 0.0f)
    {
        const float beat = 60000.0f / std::max (40.0f, std::min (p.bpm, 300.0f)) * ms;
        timeL = 0.75f * beat;
        timeR = beat;
    }
    const float timeK = 1.0f - std::exp (-1.0f / (0.08f * (float) sr));
    const float target[2] = { timeL, p.width > 0.005f ? timeR : timeL };
    if (sTime[0] < 0.0f) { sTime[0] = target[0]; sTime[1] = target[1]; }
    float pk = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        sRate += k * (p.rate - sRate);     sColor += k * (tColor - sColor);
        sEns += k * (tEns - sEns);         sWidth += k * (p.width - sWidth);
        sEcho += k * (p.echo - sEcho);     sVerb += k * (p.reverb - sVerb);
        sMix += k * (p.mix - sMix);
        sOn += k * (tOn - sOn);

        phase += (double) (sRate * (1.0f - 0.25f * sColor)) / sr;
        ensSlow += 0.6 / sr;
        ensFast += 5.8 / sr;
        if (phase >= 1.0) phase -= 1.0;
        if (ensSlow >= 1.0) ensSlow -= 1.0;
        if (ensFast >= 1.0) ensFast -= 1.0;

        const float dry[2] = { std::isfinite (left[n]) ? left[n] : 0.0f, std::isfinite (right[n]) ? right[n] : 0.0f };   // NaN/Inf wuerde Filter, Echo und Hall dauerhaft vergiften
        float wet[2];

        for (int c = 0; c < 2; ++c)
        {
            // Ensemble: drei modulierte Stimmen, je um 120 Grad versetzt
            ens[c].write (dry[c]);
            float chorus = 0.0f;
            const double side = c == 1 ? 0.17 * (double) sWidth : 0.0;
            for (int v = 0; v < 3; ++v)
            {
                const double off = (double) v / 3.0 + side;
                const float d = 12.0f + 3.2f * std::sin (2.0f * pi * (float) (ensSlow + off))
                                      + 0.35f * std::sin (2.0f * pi * (float) (ensFast + off));
                chorus += ens[c].read (d * ms);
            }
            const float in = dry[c] + sEns * (chorus * 0.45f - dry[c]);

            // Phaser
            const float lfo = triangle (phase + (c == 1 ? 0.5 * (double) sWidth : 0.0));
            lfoOut[c] = lfo;
            const float lo = 220.0f - 110.0f * sColor, hi = 1500.0f + 900.0f * sColor;
            const float highRate = (float) (sr * factor);
            const float t = std::tan (pi * std::min (lo * std::pow (hi / lo, lfo), 0.45f * (float) sr) / highRate);
            const float a = (t - 1.0f) / (t + 1.0f);
            const float amount = 0.12f + 0.58f * sColor;
            float buf[4];
            over[c].up (in, buf);
            for (int o = 0; o < factor; ++o)
            {
                float x = 2.0f * std::tanh (0.5f * (buf[o] + amount * fb[c]));
                for (int s = 0; s < 4; ++s)
                {
                    const float y = a * x + z[c][s];
                    z[c][s] = x - a * y + 1.0e-20f;
                    x = y;
                }
                fb[c] = x;
                buf[o] = 0.5f * (buf[o] + x);
            }
            wet[c] = over[c].down (buf);
        }

        // Echo: dunkel, im Kreuz zurueckgefuehrt (Ping Pong); bei Width 0 bleibt es mono-gleich
        float tap[2];
        for (int c = 0; c < 2; ++c)
        {
            sTime[c] += timeK * (target[c] - sTime[c]);
            const float raw = echoLine[c].read (sTime[c]);
            lp[c] += lpK * (raw - lp[c]);
            hp[c] += hpK * (lp[c] - hp[c]);
            tap[c] = lp[c] - hp[c];
        }
        const float feedback = 0.3f + 0.45f * sEcho;
        for (int c = 0; c < 2; ++c)
        {
            const float back = tap[c] + sWidth * (tap[1 - c] - tap[c]);
            echoLine[c].write (sOn * wet[c] + feedback * back);
        }

        // Hall: bekommt Phaser und Echo, 3 bis 14 Sekunden
        float fx[2] = { wet[0] + sEcho * tap[0], wet[1] + sEcho * tap[1] };
        float rv[2];
        verb.process (sOn * fx[0], sOn * fx[1], 3.0f + 11.0f * sVerb, rv[0], rv[1]);
        const float mid = 0.5f * (rv[0] + rv[1]), side = 0.5f * (rv[0] - rv[1]) * std::min (1.0f, 2.0f * sWidth);
        fx[0] += sVerb * (mid + side);
        fx[1] += sVerb * (mid - side);

        // Pegelausgleich: Effekt etwa so laut wie das Original, egal wie weit Echo und Reverb offen sind
        const float trim = 1.35f / std::sqrt (1.0f + 0.3f * sEcho * sEcho + 0.95f * sVerb * sVerb * (3.0f + 11.0f * sVerb));
        // Gemessen mit den F9-Referenzloops (Mix, Beats, Bass): Color hebt den Pegel um ca. 1,6 dB, Ensemble senkt ihn um ca. 0,9 dB,
        // und die Grundlage lag etwa 0,5 dB zu laut. Danach liegt der Effekt bei Mix 100 % innerhalb von rund +/-1 dB des Originals.
        const float trimDb = -(0.5f + 1.6f * sColor - 0.9f * sEns);
        const float trimAll = trim * std::pow (10.0f, trimDb / 20.0f);
        fx[0] *= trimAll;
        fx[1] *= trimAll;

        for (int c = 0; c < 2; ++c)
        {
            // trockenes Signal um die Oversampling-Latenz verzoegern, damit nichts kammfiltert
            dryLine[c].write (dry[c]);
            const int size = (int) dryLine[c].buf.size();
            const float d = dryLine[c].buf[(size_t) ((dryLine[c].pos - 1 - latency + 2 * size) % size)];
            const float out = d + sOn * sMix * (fx[c] - d);
            io[c][n] = out;
            pk = std::max (pk, std::fabs (out));
        }
    }
    outPeak = std::max (pk, outPeak * 0.8f);
}
