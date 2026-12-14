#pragma once
#include <vector>

// Klang-Kern von Phased, ohne JUCE (darum separat testbar).
// Signalweg: Ensemble > Stereo-Phaser (4 Allpass-Stufen pro Seite) > Echo > Mix / Bypass
struct PhasedParams
{
    float rate = 0.4f;       // Hz
    bool  color = true;      // Feedback, tieferer und etwas langsamerer Sweep
    bool  ensemble = false;  // String-Chorus vor dem Phaser
    float width = 0.5f;      // 0..1 = 0..180 Grad Versatz zwischen links und rechts
    float echo = 0.2f;       // 0..1
    float mix = 1.0f;        // 0..1
    bool  on = true;         // Fussschalter
};

class PhasedEngine
{
public:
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
            const int j = i + 1 < n ? i + 1 : 0;
            return buf[(size_t) i] + f * (buf[(size_t) j] - buf[(size_t) i]);
        }
    };

    double sr = 44100.0;
    float z[2][4] {}, fb[2] {};
    double phase = 0.0, ensSlow = 0.0, ensFast = 0.0;
    Delay ens[2], echoLine[2];
    float lp[2] {}, hp[2] {};
    float sRate = 0, sColor = 0, sEns = 0, sWidth = 0, sEcho = 0, sMix = 0, sOn = 0;
    float lfoOut[2] {}, outPeak = 0.0f;
    bool first = true;
};
