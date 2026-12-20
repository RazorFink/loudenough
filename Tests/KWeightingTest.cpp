#include "../Source/KWeighting.h"

#include <cmath>
#include <cstdio>
#include <initializer_list>

// Measures how much the filter boosts or cuts a sine wave of a given frequency.
static double gainDb (double sampleRate, double frequency)
{
    constexpr double pi = 3.14159265358979323846;

    kw::KWeightingFilter filter;
    filter.prepare (sampleRate);

    const int settle  = (int) (sampleRate * 2.0);   // let the filter settle first
    const int measure = (int) (sampleRate * 4.0);   // then measure over 4 seconds

    double inSquares = 0.0, outSquares = 0.0;

    for (int i = 0; i < settle + measure; ++i)
    {
        const double x = std::sin (2.0 * pi * frequency * i / sampleRate);
        const double y = filter.process (x);

        if (i >= settle)
        {
            inSquares  += x * x;
            outSquares += y * y;
        }
    }

    return 10.0 * std::log10 (outSquares / inSquares);
}

int main()
{
    // The standard's published 48 kHz coefficients, for comparison
    kw::KWeightingFilter f;
    f.prepare (48000.0);
    std::printf ("48 kHz shelf:    b0=%.14f b1=%.14f b2=%.14f a1=%.14f a2=%.14f\n",
                 f.shelf.b0, f.shelf.b1, f.shelf.b2, f.shelf.a1, f.shelf.a2);
    std::printf ("48 kHz highpass: b0=%.14f b1=%.14f b2=%.14f a1=%.14f a2=%.14f\n\n",
                 f.highPass.b0, f.highPass.b1, f.highPass.b2, f.highPass.a1, f.highPass.a2);

    for (double rate : { 44100.0, 48000.0, 96000.0 })
    {
        std::printf ("Sample rate %.0f Hz\n", rate);
        for (double freq : { 50.0, 100.0, 1000.0, 5000.0, 10000.0 })
            std::printf ("  %6.0f Hz : %+.2f dB\n", freq, gainDb (rate, freq));
    }
    return 0;
}
