#include "DrumPattern.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
struct Onset
{
    std::size_t sample = 0;
    float strength = 0.0f;
};

DrumType classifyHit(const std::vector<float>& samples,
                     std::size_t start,
                     double sampleRate)
{
    const auto window = static_cast<std::size_t>(sampleRate * 0.075);
    const auto end = std::min(samples.size(), start + std::max<std::size_t>(window, 1));
    const float lowPassCoefficient = static_cast<float>(
        1.0 - std::exp(-2.0 * 3.14159265358979323846 * 180.0 / sampleRate));

    float lowPass = 0.0f;
    float previous = 0.0f;
    double lowEnergy = 0.0;
    double highEnergy = 0.0;

    for (auto i = start; i < end; ++i)
    {
        const auto input = samples[i];
        lowPass += lowPassCoefficient * (input - lowPass);
        const auto high = input - previous;
        lowEnergy += static_cast<double>(lowPass) * lowPass;
        highEnergy += static_cast<double>(high) * high;
        previous = input;
    }

    if (lowEnergy > highEnergy * 0.55)
        return DrumType::kick;
    if (highEnergy > lowEnergy * 1.7)
        return DrumType::hiHat;
    return DrumType::snare;
}
}

std::vector<DrumHit> analyzeDrumPattern(const std::vector<float>& monoSamples,
                                       double sampleRate)
{
    std::vector<DrumHit> hits;
    if (monoSamples.empty() || !std::isfinite(sampleRate) || sampleRate <= 0.0)
        return hits;

    constexpr double hopSeconds = 0.005;
    constexpr double windowSeconds = 0.010;
    constexpr double minimumSpacingSeconds = 0.055;
    const auto hop = std::max<std::size_t>(1, static_cast<std::size_t>(sampleRate * hopSeconds));
    const auto window = std::max<std::size_t>(1, static_cast<std::size_t>(sampleRate * windowSeconds));
    const auto minimumSpacing = std::max<std::size_t>(
        1, static_cast<std::size_t>(sampleRate * minimumSpacingSeconds));

    std::vector<float> energy;
    for (std::size_t start = 0; start < monoSamples.size(); start += hop)
    {
        const auto end = std::min(monoSamples.size(), start + window);
        double sum = 0.0;
        for (auto i = start; i < end; ++i)
            sum += static_cast<double>(monoSamples[i]) * monoSamples[i];
        energy.push_back(static_cast<float>(std::sqrt(sum / static_cast<double>(end - start))));
    }

    std::vector<float> flux(energy.size(), 0.0f);
    float maximumFlux = 0.0f;
    for (std::size_t i = 1; i < energy.size(); ++i)
    {
        flux[i] = std::max(0.0f, energy[i] - energy[i - 1]);
        maximumFlux = std::max(maximumFlux, flux[i]);
    }
    if (maximumFlux <= std::numeric_limits<float>::epsilon())
        return hits;

    std::vector<Onset> candidates;
    const auto threshold = maximumFlux * 0.08f;
    for (std::size_t i = 1; i + 1 < flux.size(); ++i)
    {
        if (flux[i] >= threshold && flux[i] >= flux[i - 1] && flux[i] > flux[i + 1])
            candidates.push_back({ i * hop, flux[i] });
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const Onset& left, const Onset& right) { return left.strength > right.strength; });

    std::vector<Onset> selected;
    for (const auto& candidate : candidates)
    {
        const auto tooClose = std::any_of(selected.begin(), selected.end(),
            [candidate, minimumSpacing](const Onset& onset)
            {
                const auto distance = candidate.sample > onset.sample
                    ? candidate.sample - onset.sample : onset.sample - candidate.sample;
                return distance < minimumSpacing;
            });
        if (!tooClose)
            selected.push_back(candidate);
    }
    std::sort(selected.begin(), selected.end(),
              [](const Onset& left, const Onset& right) { return left.sample < right.sample; });

    for (const auto& onset : selected)
    {
        const auto velocity = std::clamp(onset.strength / maximumFlux, 0.2f, 1.0f);
        hits.push_back({ static_cast<double>(onset.sample) / sampleRate,
                         classifyHit(monoSamples, onset.sample, sampleRate),
                         velocity });
    }
    return hits;
}
