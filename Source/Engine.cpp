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
    for (auto& d : echoLine) d.resize ((int) (0.60 * sr) + 4);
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
    }
    phase = ensSlow = ensFast = 0.0;
    outPeak = 0.0f;
    first = true;
}

void PhasedEngine::process (float* left, float* right, int numSamples, const PhasedParams& p)
{
    float* io[2] = { left, right };
    const float tColor = p.color ? 1.0f : 0.0f, tEns = p.ensemble ? 1.0f : 0.0f, tOn = p.on ? 1.0f : 0.0f;
    if (first)
    {
        sRate = p.rate; sColor = tColor; sEns = tEns; sWidth = p.width; sEcho = p.echo; sMix = p.mix; sOn = tOn;
        first = false;
    }
    const float k = 1.0f - std::exp (-1.0f / (0.02f * (float) sr));   // Glaettung 20 ms
    const float lpK = 1.0f - std::exp (-2.0f * pi * 2800.0f / (float) sr);
    const float hpK = 1.0f - std::exp (-2.0f * pi * 180.0f / (float) sr);
    const float ms = (float) sr * 0.001f;
    const float echoTime[2] = { 390.0f * ms, 520.0f * ms };
    float pk = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        sRate += k * (p.rate - sRate);     sColor += k * (tColor - sColor);
        sEns += k * (tEns - sEns);         sWidth += k * (p.width - sWidth);
        sEcho += k * (p.echo - sEcho);     sMix += k * (p.mix - sMix);
        sOn += k * (tOn - sOn);

        phase += (double) (sRate * (1.0f - 0.25f * sColor)) / sr;
        ensSlow += 0.6 / sr;
        ensFast += 5.8 / sr;
        if (phase >= 1.0) phase -= 1.0;
        if (ensSlow >= 1.0) ensSlow -= 1.0;
        if (ensFast >= 1.0) ensFast -= 1.0;

        const float dry[2] = { left[n], right[n] };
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
            const float f = std::min (lo * std::pow (hi / lo, lfo), 0.45f * (float) sr);
            const float t = std::tan (pi * f / (float) sr);
            const float a = (t - 1.0f) / (t + 1.0f);
            const float amount = 0.12f + 0.58f * sColor;
            float x = std::tanh (in + amount * fb[c]);
            for (int s = 0; s < 4; ++s)
            {
                const float y = a * x + z[c][s];
                z[c][s] = x - a * y + 1.0e-20f;
                x = y;
            }
            fb[c] = x;
            wet[c] = 0.5f * (in + x);
        }

        // Echo: dunkel, im Kreuz zurueckgefuehrt (Ping Pong); bei Width 0 bleibt es mono-gleich
        float tap[2];
        for (int c = 0; c < 2; ++c)
        {
            const float time = echoTime[0] + (c == 1 ? (echoTime[1] - echoTime[0]) * sWidth : 0.0f);
            const float raw = echoLine[c].read (time);
            lp[c] += lpK * (raw - lp[c]);
            hp[c] += hpK * (lp[c] - hp[c]);
            tap[c] = lp[c] - hp[c];
        }
        const float feedback = 0.25f + 0.4f * sEcho;
        for (int c = 0; c < 2; ++c)
        {
            const float back = tap[c] + sWidth * (tap[1 - c] - tap[c]);
            echoLine[c].write (sOn * wet[c] + feedback * back);
        }

        for (int c = 0; c < 2; ++c)
        {
            const float fx = wet[c] + sEcho * 0.8f * tap[c];
            const float out = dry[c] + sOn * sMix * (fx - dry[c]);
            io[c][n] = out;
            pk = std::max (pk, std::fabs (out));
        }
    }
    outPeak = std::max (pk, outPeak * 0.8f);
}
