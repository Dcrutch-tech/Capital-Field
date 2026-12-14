#pragma once

#include <JuceHeader.h>
#include "DrumPattern.h"

#include <cstdint>
#include <memory>
#include <vector>

struct AnalysisData
{
    std::vector<float> stereoSamples;
    std::vector<DrumHit> hits;
    double sourceSampleRate = 44100.0;
    std::size_t sourceFrameCount = 0;
};

class CapitalFieldAudioProcessor final : public juce::AudioProcessor
{
public:
    using juce::AudioProcessor::processBlock;

    CapitalFieldAudioProcessor();
    ~CapitalFieldAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    bool loadAudioFile(const juce::File& file, juce::String& error);
    juce::String getAnalysisSummary() const;
    juce::AudioProcessorValueTreeState& getParameters() { return parameters; }

private:
    struct SynthVoice
    {
        DrumType type = DrumType::kick;
        double ageSeconds = 0.0;
        double phase = 0.0;
        float velocity = 0.0f;
        bool active = false;
    };

    struct SliceVoice
    {
        std::size_t startFrame = 0;
        std::size_t endFrame = 0;
        double ageSeconds = 0.0;
        float velocity = 0.0f;
        bool active = false;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void triggerHit(const AnalysisData& data, std::size_t hitIndex, int midiOffset,
                    juce::MidiBuffer& midi);
    static int midiNoteFor(DrumType type);
    static float noiseAt(std::uint64_t sampleIndex, std::uint32_t seed);

    juce::AudioProcessorValueTreeState parameters;
    std::shared_ptr<const AnalysisData> analysis;
    double outputSampleRate = 44100.0;
    std::size_t loopFrame = 0;
    std::size_t midiNoteOffRemaining[3] = {};
    SynthVoice synthVoices[32];
    SliceVoice sliceVoices[32];
    std::uint64_t renderedSamples = 0;
    int nextVoice = 0;
    juce::String analysisSummary { "Load a loop to detect its drum pattern." };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CapitalFieldAudioProcessor)
};
