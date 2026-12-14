#pragma once
#include <vector>
#include "Oversampler.h"
#include "Reverb.h"

// Klang-Kern von Phased, ohne JUCE (darum separat testbar).
// Signalweg: Ensemble > Stereo-Phaser (4 Allpass-Stufen, oversampled) > Echo > Hall > Mix / Bypass
struct PhasedParams
{
    float rate = 0.4f;       // Hz
    bool  color = true;      // Feedback, tieferer und etwas langsamerer Sweep
    bool  ensemble = false;  // String-Chorus vor dem Phaser
    float width = 0.5f;      // 0..1 = 0..180 Grad Versatz zwischen links und rechts
    float echo = 0.3f;       // 0..1
    float reverb = 0.5f;     // 0..1, Pegel und Laenge der Hallfahne
    float mix = 1.0f;        // 0..1
    float bpm = 0.0f;        // > 0: Echo im Tempo (punktierte Achtel links, Viertel rechts)
    bool  on = true;         // Fussschalter
};

class PhasedEngine
{
public:
    static constexpr int latency = Oversampler::latency;

    void prepare (double sampleRate);
    void reset();
    void process (float* left, float* right, int numSamples, const PhasedParams&);

    float lfoValue (int channel) const { return lfoOut[channel]; }  // 0..1, fuer die LEDs
    float peak() const { return outPeak; }

private:
    struct Delay
    {
        std::vector<float> buf; int pos = 0;
        void resize (int n) { buf.assign ((size_t) n, 0.0f); pos = 0; }
        void write (float v) { buf[(size_t) pos] = v; if (++pos >= (int) buf.size()) pos = 0; }
        float read (float delaySamples) const
        {
            const int n = (int) buf.size();
            float r = (float) pos - delaySamples;
            while (r < 0.0f) r += (float) n;
            int i = (int) r; const float f = r - (float) i;
            if (i >= n) i -= n;
            // kubisch (Hermite): sauberere Hoehen als linear
            auto at = [&] (int k) { return buf[(size_t) ((k + n) % n)]; };
            const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
            const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            return ((c3 * f + c2) * f + c1) * f + y1;
        }
    };

    double sr = 44100.0;
    float z[2][4] {}, fb[2] {};
    double phase = 0.0, ensSlow = 0.0, ensFast = 0.0;
    Delay ens[2], echoLine[2], dryLine[2];
    Oversampler over[2];
    BigReverb verb;
    int factor = 4;
    float lp[2] {}, hp[2] {};
    float sRate = 0, sColor = 0, sEns = 0, sWidth = 0, sEcho = 0, sVerb = 0, sMix = 0, sOn = 0;
    float lfoOut[2] {}, outPeak = 0.0f;
    float sTime[2] {};
    bool first = true;
};
