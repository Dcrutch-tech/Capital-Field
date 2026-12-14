#include "PluginEditor.h"

CapitalFieldAudioProcessorEditor::CapitalFieldAudioProcessorEditor(CapitalFieldAudioProcessor& audioProcessor)
    : AudioProcessorEditor(&audioProcessor), processor(audioProcessor)
{
    setSize(440, 250);
    addAndMakeVisible(loadButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(synthSlider);
    addAndMakeVisible(sourceSlider);
    addAndMakeVisible(synthLabel);
    addAndMakeVisible(sourceLabel);

    loadButton.onClick = [this] { chooseAudioFile(); };
    statusLabel.setText(processor.getAnalysisSummary(), juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    synthSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    synthSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
    sourceSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    sourceSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);

    auto& parameters = processor.getParameters();
    synthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        parameters, "synthVolume", synthSlider);
    sourceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        parameters, "sourceVolume", sourceSlider);
    playAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        parameters, "playing", playButton);
}

void CapitalFieldAudioProcessorEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(juce::Colour(0xff17191f));
    graphics.setColour(juce::Colours::white);
    graphics.setFont(22.0f);
    graphics.drawText("Capital Field", 20, 14, getWidth() - 40, 30, juce::Justification::centredLeft);
}

void CapitalFieldAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(20);
    area.removeFromTop(42);
    loadButton.setBounds(area.removeFromTop(32).removeFromLeft(140));
    playButton.setBounds(area.removeFromTop(34));
    statusLabel.setBounds(area.removeFromTop(42));
    synthLabel.setBounds(area.removeFromTop(22));
    synthSlider.setBounds(area.removeFromTop(30));
    sourceLabel.setBounds(area.removeFromTop(22));
    sourceSlider.setBounds(area.removeFromTop(30));
}

void CapitalFieldAudioProcessorEditor::chooseAudioFile()
{
    fileChooser = std::make_unique<juce::FileChooser>(
        "Select a drum loop", juce::File {}, "*.wav;*.aiff;*.aif;*.flac;*.ogg");
    fileChooser->launchAsync(juce::FileBrowserComponent::openMode
                                 | juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser)
        {
            const auto file = chooser.getResult();
            if (file == juce::File {})
                return;
            juce::String error;
            if (processor.loadAudioFile(file, error))
                statusLabel.setText(processor.getAnalysisSummary(), juce::dontSendNotification);
            else
                statusLabel.setText(error, juce::dontSendNotification);
        });
}
