#pragma once

#include <cstddef>
#include <vector>

enum class DrumType
{
    kick,
    snare,
    hiHat
};

struct DrumHit
{
    double timeSeconds = 0.0;
    DrumType type = DrumType::kick;
    float velocity = 1.0f;
};

std::vector<DrumHit> analyzeDrumPattern(const std::vector<float>& monoSamples,
                                       double sampleRate);
