#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class CapitalFieldAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit CapitalFieldAudioProcessorEditor(CapitalFieldAudioProcessor&);
    ~CapitalFieldAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void chooseAudioFile();

    CapitalFieldAudioProcessor& processor;
    juce::TextButton loadButton { "Load loop..." };
    juce::ToggleButton playButton { "Play pattern" };
    juce::Label statusLabel;
    juce::Slider synthSlider;
    juce::Slider sourceSlider;
    juce::Label synthLabel { {}, "Synthesized drums" };
    juce::Label sourceLabel { {}, "Sliced source" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> synthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sourceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAttachment;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CapitalFieldAudioProcessorEditor)
};
