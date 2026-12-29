#pragma once

#include "KWeighting.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace loudness
{
    class IntegratedLoudnessMeter
    {
    public:
        static constexpr int maxChannels = 2;
        static constexpr double noSignal = -100.0;

        IntegratedLoudnessMeter()
        {
            for (int i = 0; i < numBins; ++i)
                binEnergy[(std::size_t) i] = std::pow (10.0, (binCentre (i) + 0.691) / 10.0);
        }

        void prepare (double sampleRate, int channels)
        {
            numChannels = channels < maxChannels ? channels : maxChannels;
            hopSamples = (int) std::lround (sampleRate * 0.1);   // 100 ms

            for (auto& f : filters)
                f.prepare (sampleRate);

            reset();
        }

        void reset() noexcept
        {
            for (auto& f : filters)
                f.reset();

            for (int c = 0; c < maxChannels; ++c)
            {
                hopSum[(std::size_t) c] = 0.0;
                for (int h = 0; h < hopsPerBlock; ++h)
                    hopHistory[(std::size_t) c][(std::size_t) h] = 0.0;
            }

            counts.fill (0);
            samplesInHop = 0;
            historyPos = 0;
            hopsSeen = 0;
            integrated = noSignal;
        }

        // channelData[c][i] is sample i of channel c, as in juce::AudioBuffer
        void process (const float* const* channelData, int channels, int numSamples) noexcept
        {
            const int n = channels < numChannels ? channels : numChannels;

            for (int i = 0; i < numSamples; ++i)
            {
                for (int c = 0; c < n; ++c)
                {
                    const double y = filters[(std::size_t) c].process ((double) channelData[c][i]);
                    hopSum[(std::size_t) c] += y * y;
                }

                if (++samplesInHop >= hopSamples)
                    finishHop();
            }
        }

        double getIntegratedLufs() const noexcept { return integrated; }

    private:
        static constexpr int hopsPerBlock = 4;              // 4 x 100 ms = 400 ms blocks
        static constexpr double histogramMin = -70.0;       // also the absolute gate
        static constexpr double binWidth = 0.01;
        static constexpr int numBins = 9000;                // -70 to +20 LUFS

        static double binCentre (int bin) noexcept { return histogramMin + ((double) bin + 0.5) * binWidth; }

        void finishHop() noexcept
        {
            for (int c = 0; c < numChannels; ++c)
            {
                hopHistory[(std::size_t) c][(std::size_t) historyPos] = hopSum[(std::size_t) c];
                hopSum[(std::size_t) c] = 0.0;
            }

            historyPos = (historyPos + 1) % hopsPerBlock;
            samplesInHop = 0;

            if (hopsSeen < hopsPerBlock)
                ++hopsSeen;

            if (hopsSeen < hopsPerBlock)
                return;   // haven't heard a full 400 ms yet

            // Mean-square energy of the last 400 ms, summed over channels
            double energy = 0.0;

            for (int c = 0; c < numChannels; ++c)
            {
                double sum = 0.0;
                for (int h = 0; h < hopsPerBlock; ++h)
                    sum += hopHistory[(std::size_t) c][(std::size_t) h];

                energy += sum / (double) (hopSamples * hopsPerBlock);
            }

            addBlock (energy);
            integrated = computeIntegrated();
        }

        void addBlock (double energy) noexcept
        {
            if (energy <= 0.0)
                return;

            const double lufs = -0.691 + 10.0 * std::log10 (energy);

            if (lufs <= histogramMin)    // absolute gate
                return;

            int bin = (int) ((lufs - histogramMin) / binWidth);
            if (bin >= numBins)
                bin = numBins - 1;

            ++counts[(std::size_t) bin];
        }

        double computeIntegrated() const noexcept
        {
            // Pass 1: average of every block that survived the absolute gate
            double energySum = 0.0;
            std::uint64_t blockCount = 0;

            for (int i = 0; i < numBins; ++i)
            {
                energySum  += (double) counts[(std::size_t) i] * binEnergy[(std::size_t) i];
                blockCount += counts[(std::size_t) i];
            }

            if (blockCount == 0)
                return noSignal;

            const double relativeGate = -0.691 + 10.0 * std::log10 (energySum / (double) blockCount) - 10.0;

            // Pass 2: average again, keeping only blocks above the relative gate
            energySum = 0.0;
            blockCount = 0;

            for (int i = 0; i < numBins; ++i)
            {
                if (binCentre (i) > relativeGate)
                {
                    energySum  += (double) counts[(std::size_t) i] * binEnergy[(std::size_t) i];
                    blockCount += counts[(std::size_t) i];
                }
            }

            if (blockCount == 0)
                return noSignal;

            return -0.691 + 10.0 * std::log10 (energySum / (double) blockCount);
        }

        std::array<kw::KWeightingFilter, maxChannels> filters;
        std::array<double, maxChannels> hopSum {};
        std::array<std::array<double, hopsPerBlock>, maxChannels> hopHistory {};
        std::array<std::uint64_t, numBins> counts {};
        std::array<double, numBins> binEnergy {};

        int numChannels = 2;
        int hopSamples = 4800;
        int samplesInHop = 0;
        int historyPos = 0;
        int hopsSeen = 0;
        double integrated = noSignal;
    };
}
