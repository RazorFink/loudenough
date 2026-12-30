#include "../Source/LoudnessMeter.h"

#include <cmath>
#include <cstdio>
#include <vector>
#include <exception>

struct Segment
{
    double dbfs;   // peak level of the sine, in dBFS; use -200 for silence
    double seconds;
};

// Feeds a 1 kHz sine, in host-sized chunks, through the meter and returns the integrated loudness.
static double measure (double sampleRate, int channels, const std::vector<Segment>& segments)
{
    constexpr double pi = 3.14159265358979323846;
    constexpr int chunk = 512;

    static loudness::IntegratedLoudnessMeter meter;   // static: it is big, so keep it off the stack
    meter.prepare (sampleRate, channels);

    std::vector<std::vector<float>> buffers ((std::size_t) channels, std::vector<float> (chunk));
    std::vector<const float*> pointers;
    pointers.reserve (buffers.size());
    for (auto& b : buffers)
        pointers.push_back (b.data());

    long long sampleIndex = 0;

    for (const auto& seg : segments)
    {
        const double amplitude = std::pow (10.0, seg.dbfs / 20.0);
        long long remaining = (long long) (seg.seconds * sampleRate);

        while (remaining > 0)
        {
            const int n = (int) (remaining < chunk ? remaining : chunk);

            for (int i = 0; i < n; ++i)
            {
                const float s = (float) (amplitude * std::sin (2.0 * pi * 1000.0 * (double) (sampleIndex + i) / sampleRate));
                for (auto& b : buffers)
                    b[(std::size_t) i] = s;
            }

            meter.process (pointers.data(), channels, n);
            sampleIndex += n;
            remaining -= n;
        }
    }

    return meter.getIntegratedLufs();
}

static int failures = 0;

static void check (const char* name, double actual, double expected, double tolerance = 0.1)
{
    const bool ok = std::fabs (actual - expected) <= tolerance;
    std::printf ("%s  %-52s got %8.2f  expected %8.2f\n", ok ? "PASS" : "FAIL", name, actual, expected);
    if (! ok)
        ++failures;
}

int main()
{
    try
    {
        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            std::printf ("--- %.0f Hz ---\n", rate);

            check ("stereo 1 kHz sine, -23 dBFS, 20 s",
                   measure (rate, 2, { { -23.0, 20.0 } }), -23.0);

            check ("same, followed by 20 s of silence (absolute gate)",
                   measure (rate, 2, { { -23.0, 20.0 }, { -200.0, 20.0 } }), -23.0);

            check ("-36, then -23, then -36 dBFS (relative gate)",
                   measure (rate, 2, { { -36.0, 10.0 }, { -23.0, 20.0 }, { -36.0, 10.0 } }), -23.0);

            check ("mono 1 kHz sine, -23 dBFS (one channel reads 3 LU lower)",
                   measure (rate, 1, { { -23.0, 20.0 } }), -26.0);

            check ("silence only reports 'no signal'",
                   measure (rate, 2, { { -200.0, 5.0 } }), -100.0, 0.001);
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
