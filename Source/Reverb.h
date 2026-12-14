#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Grosser Hall: 4 Allpaesse zur Verdichtung, dann 8 leicht modulierte Delays mit Hadamard-Rueckfuehrung
class BigReverb
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double scale = sr / 48000.0;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 4; ++i)
                diff[c][i].assign ((size_t) (diffLen[c][i] * scale) + 1, 0.0f);
        for (int i = 0; i < 8; ++i)
        {
            length[i] = (float) (lineLen[i] * scale);
            line[i].assign ((size_t) length[i] + (size_t) (32.0 * scale) + 4, 0.0f);
        }
        reset();
    }

    void reset()
    {
        for (auto& c : diff) for (auto& d : c) std::fill (d.begin(), d.end(), 0.0f);
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
        for (int i = 0; i < 8; ++i) { pos[i] = 0; damp[i] = 0.0f; }
        for (auto& c : diffPos) for (auto& p : c) p = 0;
        lfo = 0.0;
    }

    // seconds = Nachhallzeit (-60 dB)
    void process (float inL, float inR, float seconds, float& outL, float& outR)
    {
        float in[2] = { inL, inR };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 4; ++i)
            {
                auto& d = diff[c][i];
                int& p = diffPos[c][i];
                const float delayed = d[(size_t) p];
                const float v = in[c] - 0.65f * delayed;
                d[(size_t) p] = v + 1.0e-20f;
                in[c] = delayed + 0.65f * v;
                if (++p >= (int) d.size()) p = 0;
            }

        lfo += 0.31 / sr;
        if (lfo >= 1.0) lfo -= 1.0;
        const float depth = (float) (14.0 * sr / 48000.0);
        const float dampK = 1.0f - std::exp (-6.2831853f * 6500.0f / (float) sr);

        float s[8];
        for (int i = 0; i < 8; ++i)
        {
            const int n = (int) line[i].size();
            double ph = lfo + i * 0.125; if (ph >= 1.0) ph -= 1.0;
            const float tri = (float) (ph < 0.5 ? 4.0 * ph - 1.0 : 3.0 - 4.0 * ph);
            float r = (float) pos[i] - (length[i] + depth * tri);
            while (r < 0.0f) r += (float) n;
            int a = (int) r; const float f = r - (float) a;
            if (a >= n) a -= n;
            const int b = a + 1 < n ? a + 1 : 0;
            const float v = line[i][(size_t) a] + f * (line[i][(size_t) b] - line[i][(size_t) a]);
            damp[i] += dampK * (v - damp[i]);
            s[i] = damp[i];
        }

        outL = 0.75f * (s[0] - s[1] + s[2] - s[3] + s[4] - s[5] + s[6] - s[7]);
        outR = 0.75f * (s[0] + s[1] - s[2] - s[3] + s[4] + s[5] - s[6] - s[7]);

        for (int step = 1; step < 8; step <<= 1)
            for (int i = 0; i < 8; ++i)
                if ((i & step) == 0) { const float a = s[i], b = s[i + step]; s[i] = a + b; s[i + step] = a - b; }

        for (int i = 0; i < 8; ++i)
        {
            const float g = std::pow (10.0f, -3.0f * length[i] / (std::max (0.1f, seconds) * (float) sr));
            line[i][(size_t) pos[i]] = 0.35355339f * s[i] * g + 0.5f * in[i & 1] + 1.0e-20f;
            if (++pos[i] >= (int) line[i].size()) pos[i] = 0;
        }
    }

private:
    static constexpr int diffLen[2][4] = { { 229, 173, 607, 443 }, { 241, 191, 613, 431 } };
    static constexpr int lineLen[8] = { 2203, 2647, 3089, 3547, 3923, 4409, 4861, 5387 };
    double sr = 48000.0, lfo = 0.0;
    std::vector<float> diff[2][4], line[8];
    int diffPos[2][4] {}, pos[8] {};
    float length[8] {}, damp[8] {};
};
