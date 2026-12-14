#include "DrumPattern.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << message << '\n';
        std::exit(1);
    }
}
}

int main()
{
    constexpr double sampleRate = 44100.0;
    std::vector<float> loop(static_cast<std::size_t>(sampleRate * 1.0), 0.0f);
    for (const auto onset : { 0.10, 0.35, 0.60, 0.85 })
    {
        const auto start = static_cast<std::size_t>(onset * sampleRate);
        for (std::size_t i = 0; i < 800; ++i)
        {
            const auto envelope = std::exp(-static_cast<float>(i) / 180.0f);
            loop[start + i] = envelope * static_cast<float>(std::sin(i * 0.11));
        }
    }

    const auto hits = analyzeDrumPattern(loop, sampleRate);
    require(hits.size() == 4, "Expected four distinct detected hits.");
    require(std::abs(hits.front().timeSeconds - 0.10) < 0.02,
            "The first detected onset should be close to the source transient.");
    require(analyzeDrumPattern({}, sampleRate).empty(), "Empty audio should produce no hits.");
    require(analyzeDrumPattern(loop, 0.0).empty(), "Invalid sample rates should produce no hits.");
    return 0;
}
