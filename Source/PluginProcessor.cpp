#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr int midiChannel = 1;
constexpr double midiNoteLengthSeconds = 0.08;
}

CapitalFieldAudioProcessor::CapitalFieldAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout CapitalFieldAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "synthVolume", "Synth", juce::NormalisableRange<float>(0.0f, 1.0f), 0.8f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "sourceVolume", "Source", juce::NormalisableRange<float>(0.0f, 1.0f), 0.35f));
    layout.add(std::make_unique<juce::AudioParameterBool>("playing", "Playing", false));
    return layout;
}

void CapitalFieldAudioProcessor::prepareToPlay(double sampleRate, int)
{
    outputSampleRate = sampleRate;
    loopFrame = 0;
    renderedSamples = 0;
}

void CapitalFieldAudioProcessor::releaseResources()
{
}

juce::AudioProcessorEditor* CapitalFieldAudioProcessor::createEditor()
{
    return new CapitalFieldAudioProcessorEditor(*this);
}

bool CapitalFieldAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void CapitalFieldAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    auto data = std::atomic_load(&analysis);
    if (data == nullptr || data->hits.empty() || data->sourceFrameCount == 0)
        return;

    const auto isPlaying = parameters.getRawParameterValue("playing")->load() > 0.5f;
    if (!isPlaying)
    {
        for (int typeIndex = 0; typeIndex < 3; ++typeIndex)
        {
            if (midiNoteOffRemaining[typeIndex] > 0)
            {
                midi.addEvent(juce::MidiMessage::noteOff(
                    midiChannel, typeIndex == 0 ? 36 : (typeIndex == 1 ? 38 : 42)), 0);
                midiNoteOffRemaining[typeIndex] = 0;
            }
        }
        for (auto& voice : synthVoices)
            voice.active = false;
        for (auto& voice : sliceVoices)
            voice.active = false;
        return;
    }

    const auto synthVolume = parameters.getRawParameterValue("synthVolume")->load();
    const auto sourceVolume = parameters.getRawParameterValue("sourceVolume")->load();
    const auto loopLength = std::max<std::size_t>(
        1, static_cast<std::size_t>(std::llround(
               static_cast<double>(data->sourceFrameCount) * outputSampleRate / data->sourceSampleRate)));
    const auto numChannels = buffer.getNumChannels();

    for (int frame = 0; frame < buffer.getNumSamples(); ++frame)
    {
        for (std::size_t hitIndex = 0; hitIndex < data->hits.size(); ++hitIndex)
        {
            const auto hitFrame = static_cast<std::size_t>(std::llround(
                data->hits[hitIndex].timeSeconds * outputSampleRate));
            if (hitFrame == loopFrame)
                triggerHit(*data, hitIndex, frame, midi);
        }

        for (int typeIndex = 0; typeIndex < 3; ++typeIndex)
        {
            if (midiNoteOffRemaining[typeIndex] == 1)
            {
                midi.addEvent(juce::MidiMessage::noteOff(
                    midiChannel, typeIndex == 0 ? 36 : (typeIndex == 1 ? 38 : 42)), frame);
            }
            if (midiNoteOffRemaining[typeIndex] > 0)
                --midiNoteOffRemaining[typeIndex];
        }

        float left = 0.0f;
        float right = 0.0f;
        for (auto& voice : synthVoices)
        {
            if (!voice.active)
                continue;

            const auto age = voice.ageSeconds;
            float value = 0.0f;
            if (voice.type == DrumType::kick)
            {
                const auto frequency = 45.0 + 100.0 * std::exp(-age * 22.0);
                voice.phase += 2.0 * static_cast<double>(pi) * frequency / outputSampleRate;
                value = static_cast<float>(std::sin(voice.phase) * std::exp(-age * 12.0));
                if (age > 0.45)
                    voice.active = false;
            }
            else
            {
                const auto noise = noiseAt(renderedSamples, static_cast<std::uint32_t>(voice.phase));
                const auto decay = voice.type == DrumType::snare ? 20.0 : 55.0;
                value = noise * static_cast<float>(std::exp(-age * decay));
                if (voice.type == DrumType::snare)
                    value += static_cast<float>(std::sin(voice.phase) * std::exp(-age * 28.0) * 0.25);
                if (age > 0.25)
                    voice.active = false;
            }
            const auto output = value * voice.velocity * synthVolume * 0.35f;
            left += output;
            right += output;
            voice.ageSeconds += 1.0 / outputSampleRate;
        }

        for (auto& voice : sliceVoices)
        {
            if (!voice.active)
                continue;
            const auto sourceOffset = static_cast<std::size_t>(
                voice.ageSeconds * data->sourceSampleRate);
            const auto sourceFrame = voice.startFrame + sourceOffset;
            if (sourceFrame >= voice.endFrame || sourceFrame >= data->sourceFrameCount)
            {
                voice.active = false;
                continue;
            }
            const auto sampleIndex = sourceFrame * 2;
            left += data->stereoSamples[sampleIndex] * voice.velocity * sourceVolume;
            right += data->stereoSamples[sampleIndex + 1] * voice.velocity * sourceVolume;
            voice.ageSeconds += 1.0 / outputSampleRate;
        }

        if (numChannels == 1)
            buffer.addSample(0, frame, (left + right) * 0.5f);
        else
        {
            buffer.addSample(0, frame, left);
            buffer.addSample(1, frame, right);
        }

        loopFrame = (loopFrame + 1) % loopLength;
        ++renderedSamples;
    }
}

void CapitalFieldAudioProcessor::triggerHit(const AnalysisData& data,
                                            std::size_t hitIndex,
                                            int midiOffset,
                                            juce::MidiBuffer& midi)
{
    const auto& hit = data.hits[hitIndex];
    const auto note = midiNoteFor(hit.type);
    midi.addEvent(juce::MidiMessage::noteOn(midiChannel, note,
                                            static_cast<juce::uint8>(std::clamp(
                                                std::lround(hit.velocity * 127.0f), 1l, 127l))),
                  midiOffset);
    const auto typeIndex = hit.type == DrumType::kick ? 0 : (hit.type == DrumType::snare ? 1 : 2);
    midiNoteOffRemaining[typeIndex] = static_cast<std::size_t>(
        std::max(1.0, midiNoteLengthSeconds * outputSampleRate));

    auto& synth = synthVoices[nextVoice];
    synth = { hit.type, 0.0, hit.type == DrumType::snare ? 180.0 : 0.0,
              hit.velocity, true };
    auto& slice = sliceVoices[nextVoice];
    const auto start = static_cast<std::size_t>(hit.timeSeconds * data.sourceSampleRate);
    auto end = data.sourceFrameCount;
    if (hitIndex + 1 < data.hits.size())
        end = static_cast<std::size_t>(data.hits[hitIndex + 1].timeSeconds * data.sourceSampleRate);
    slice = { start, std::max(start + 1, end), 0.0, hit.velocity, true };
    nextVoice = (nextVoice + 1) % 32;
}

int CapitalFieldAudioProcessor::midiNoteFor(DrumType type)
{
    switch (type)
    {
        case DrumType::kick: return 36;
        case DrumType::snare: return 38;
        case DrumType::hiHat: return 42;
    }
    return 36;
}

float CapitalFieldAudioProcessor::noiseAt(std::uint64_t sampleIndex, std::uint32_t seed)
{
    auto value = static_cast<std::uint32_t>(sampleIndex) ^ seed ^ 0x9e3779b9u;
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return static_cast<float>(value) / static_cast<float>(0xffffffffu) * 2.0f - 1.0f;
}

bool CapitalFieldAudioProcessor::loadAudioFile(const juce::File& file, juce::String& error)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr)
    {
        error = "Could not read the selected audio file.";
        return false;
    }

    const auto frameCount = static_cast<std::size_t>(reader->lengthInSamples);
    if (frameCount == 0 || reader->sampleRate <= 0.0 || frameCount > 16u * 1024u * 1024u)
    {
        error = "The audio file is empty or too large to analyze.";
        return false;
    }

    juce::AudioBuffer<float> audio(static_cast<int>(reader->numChannels), static_cast<int>(frameCount));
    reader->read(&audio, 0, static_cast<int>(frameCount), 0, true, true);

    auto newData = std::make_shared<AnalysisData>();
    newData->sourceSampleRate = reader->sampleRate;
    newData->sourceFrameCount = frameCount;
    newData->stereoSamples.resize(frameCount * 2);
    std::vector<float> mono(frameCount, 0.0f);
    for (std::size_t frame = 0; frame < frameCount; ++frame)
    {
        const auto left = audio.getSample(0, static_cast<int>(frame));
        const auto right = audio.getNumChannels() > 1
            ? audio.getSample(1, static_cast<int>(frame)) : left;
        newData->stereoSamples[frame * 2] = left;
        newData->stereoSamples[frame * 2 + 1] = right;
        mono[frame] = (left + right) * 0.5f;
    }
    newData->hits = analyzeDrumPattern(mono, reader->sampleRate);
    if (newData->hits.empty())
    {
        error = "No drum transients were detected. Try a loop with clearer, sharper hits.";
        return false;
    }

    juce::String summary = "Detected " + juce::String(static_cast<int>(newData->hits.size()))
        + " hits: ";
    std::array<int, 3> counts {};
    for (const auto& hit : newData->hits)
        ++counts[hit.type == DrumType::kick ? 0 : (hit.type == DrumType::snare ? 1 : 2)];
    summary += juce::String(counts[0]) + " kick, " + juce::String(counts[1])
        + " snare, " + juce::String(counts[2]) + " hi-hat.";
    analysisSummary = summary;
    std::atomic_store(&analysis, std::shared_ptr<const AnalysisData>(std::move(newData)));
    loopFrame = 0;
    return true;
}

juce::String CapitalFieldAudioProcessor::getAnalysisSummary() const
{
    return analysisSummary;
}

void CapitalFieldAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destination);
}

void CapitalFieldAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CapitalFieldAudioProcessor();
}
