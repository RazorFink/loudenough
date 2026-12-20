#pragma once

#include <cmath>

namespace kw
{
    // One second-order filter section ("biquad"), transposed direct form II.
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0;   // feed-forward coefficients
        double a1 = 0.0, a2 = 0.0;             // feedback coefficients
        double z1 = 0.0, z2 = 0.0;             // the filter's memory

        double process (double x) noexcept
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }

        void reset() noexcept { z1 = z2 = 0.0; }
    };

    class KWeightingFilter
    {
    public:
        void prepare (double sampleRate)
        {
            constexpr double pi = 3.14159265358979323846;

            // Stage 1: high shelf, boosts the highs by about 4 dB
            {
                const double f0 = 1681.9744509555319;
                const double gainDb = 3.999843853973347;
                const double q = 0.7071752369554196;

                const double k  = std::tan (pi * f0 / sampleRate);
                const double vh = std::pow (10.0, gainDb / 20.0);
                const double vb = std::pow (vh, 0.4996667741545416);
                const double a0 = 1.0 + k / q + k * k;

                shelf.b0 = (vh + vb * k / q + k * k) / a0;
                shelf.b1 = 2.0 * (k * k - vh) / a0;
                shelf.b2 = (vh - vb * k / q + k * k) / a0;
                shelf.a1 = 2.0 * (k * k - 1.0) / a0;
                shelf.a2 = (1.0 - k / q + k * k) / a0;
            }

            // Stage 2: high pass, removes very low frequencies
            {
                const double f0 = 38.13547087613982;
                const double q = 0.5003270373253953;

                const double k  = std::tan (pi * f0 / sampleRate);
                const double a0 = 1.0 + k / q + k * k;

                highPass.b0 = 1.0;
                highPass.b1 = -2.0;
                highPass.b2 = 1.0;
                highPass.a1 = 2.0 * (k * k - 1.0) / a0;
                highPass.a2 = (1.0 - k / q + k * k) / a0;
            }

            reset();
        }

        void reset() noexcept
        {
            shelf.reset();
            highPass.reset();
        }

        double process (double x) noexcept { return highPass.process (shelf.process (x)); }

        // Exposed so tests can inspect them
        Biquad shelf, highPass;
    };
}
