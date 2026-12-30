#include "../Source/KWeighting.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <exception>

// Measures how much the filter boosts or cuts a sine wave of a given frequency.
static double gainDb (double sampleRate, double frequency)
{
    constexpr double pi = 3.14159265358979323846;

    kw::KWeightingFilter filter;
    filter.prepare (sampleRate);

    const int settle = (int) (sampleRate * 2.0);    // let the filter settle first
    const int measure = (int) (sampleRate * 4.0);   // then measure over 4 seconds

    double inSquares = 0.0, outSquares = 0.0;

    for (int i = 0; i < settle + measure; ++i)
    {
        const double x = std::sin (2.0 * pi * frequency * i / sampleRate);
        const double y = filter.process (x);

        if (i >= settle)
        {
            inSquares += x * x;
            outSquares += y * y;
        }
    }

    return 10.0 * std::log10 (outSquares / inSquares);
}

static int failures = 0;

static void check (const char* name, double actual, double expected, double tolerance)
{
    const bool ok = std::fabs (actual - expected) <= tolerance;
    std::printf ("%s  %-30s got %12.6f  expected %12.6f\n", ok ? "PASS" : "FAIL", name, actual, expected);
    if (! ok)
        ++failures;
}

int main()
{
    try
    {
        // The standard's published 48 kHz coefficients
        kw::KWeightingFilter f;
        f.prepare (48000.0);

        check ("48 kHz shelf b0", f.shelf.b0, 1.53512485958697, 1e-9);
        check ("48 kHz shelf b1", f.shelf.b1, -2.69169618940638, 1e-9);
        check ("48 kHz shelf b2", f.shelf.b2, 1.19839281085285, 1e-9);
        check ("48 kHz shelf a1", f.shelf.a1, -1.69065929318241, 1e-9);
        check ("48 kHz shelf a2", f.shelf.a2, 0.73248077421585, 1e-9);
        check ("48 kHz highpass a1", f.highPass.a1, -1.99004745483398, 1e-9);
        check ("48 kHz highpass a2", f.highPass.a2, 0.99007225036621, 1e-9);

        // Gain in dB at a few frequencies (reference values from an earlier run, within 0.03 dB)
        struct Expected
        {
            double rate, freq, db;
        };

        // clang-format off
	for (const auto& e : std::initializer_list<Expected> {
		 { 44100.0, 50.0, -3.93 }, { 44100.0, 1000.0, 0.70 }, { 44100.0, 10000.0, 4.05 },
		 { 48000.0, 50.0, -3.93 }, { 48000.0, 1000.0, 0.70 }, { 48000.0, 10000.0, 4.04 },
		 { 96000.0, 50.0, -3.96 }, { 96000.0, 1000.0, 0.68 }, { 96000.0, 10000.0, 4.02 } })
        // clang-format on
        {
            char name[64];
            std::snprintf (name, sizeof (name), "%.0f Hz rate, %.0f Hz tone", e.rate, e.freq);
            check (name, gainDb (e.rate, e.freq), e.db, 0.03);
        }

        std::printf ("\n%s\n", failures == 0 ? "All checks passed." : "Some checks FAILED.");
        return failures == 0 ? 0 : 1;
    }
    catch (const std::exception& e)
    {
        std::printf ("FAIL  unexpected exception: %s\n", e.what());
        return 2;
    }
}
