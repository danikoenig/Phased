#pragma once
#include <cmath>
#include <vector>

// Linearphasiges Oversampling (Kaiser-Sinc, ca. 80 dB). Hin und zurueck immer genau 64 Samples Latenz.
class Oversampler
{
public:
    static constexpr int latency = 64;

    void prepare (int f)
    {
        factor = f;
        const int n = latency * f + 1;
        taps.assign ((size_t) n, 0.0f);
        const double pi = 3.14159265358979323846, beta = 8.0, fc = 0.48 / f;
        auto i0 = [] (double x) { double s = 1.0, t = 1.0; for (int k = 1; k < 32; ++k) { t *= (x * x) / (4.0 * k * k); s += t; } return s; };
        double sum = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double m = i - (n - 1) * 0.5, r = 2.0 * i / (n - 1) - 1.0;
            const double sinc = m == 0.0 ? 2.0 * fc : std::sin (2.0 * pi * fc * m) / (pi * m);
            const double v = sinc * i0 (beta * std::sqrt (std::fmax (0.0, 1.0 - r * r))) / i0 (beta);
            taps[(size_t) i] = (float) v; sum += v;
        }
        for (auto& t : taps) t = (float) (t / sum);
        inLen = latency + 1; outLen = n;
        inHist.assign ((size_t) inLen * 2, 0.0f);
        outHist.assign ((size_t) outLen * 2, 0.0f);
        inPos = outPos = 0;
    }

    // ein Sample rein, "factor" Samples raus
    void up (float x, float* out)
    {
        inPos = inPos == 0 ? inLen - 1 : inPos - 1;
        inHist[(size_t) inPos] = inHist[(size_t) (inPos + inLen)] = x;
        const float* h = inHist.data() + inPos;
        for (int p = 0; p < factor; ++p)
        {
            float s = 0.0f;
            for (int k = 0, i = p; i < outLen; ++k, i += factor) s += taps[(size_t) i] * h[k];
            out[p] = s * (float) factor;
        }
    }

    // "factor" Samples rein, ein Sample raus
    float down (const float* in)
    {
        float result = 0.0f;
        for (int p = 0; p < factor; ++p)
        {
            outPos = outPos == 0 ? outLen - 1 : outPos - 1;
            outHist[(size_t) outPos] = outHist[(size_t) (outPos + outLen)] = in[p];
            if (p == 0)
            {
                const float* h = outHist.data() + outPos;
                for (int i = 0; i < outLen; ++i) result += taps[(size_t) i] * h[i];
            }
        }
        return result;
    }

private:
    std::vector<float> taps, inHist, outHist;
    int factor = 4, inLen = 0, outLen = 0, inPos = 0, outPos = 0;
};
