#include "PluginProcessor.h"
#include "PluginEditor.h"

DioGainAudioProcessor::DioGainAudioProcessor()
    : juce::AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
    for (auto& v : readings_) v.store(diogain::floorDb, std::memory_order_relaxed);
}

void DioGainAudioProcessor::prepareToPlay(double sampleRate, int) {
    meter_.prepare(sampleRate);
    meter_.setPeakHoldEnabled(peakHoldEnabled_.load(std::memory_order_relaxed));
    for (auto& v : readings_) v.store(diogain::floorDb, std::memory_order_relaxed);
    overs_.store(0, std::memory_order_relaxed);
}

void DioGainAudioProcessor::releaseResources() {}

bool DioGainAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& input = layouts.getMainInputChannelSet();
    return (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo())
        && layouts.getMainOutputChannelSet() == input;
}

void DioGainAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int numChannels = std::min({ 2, getTotalNumInputChannels(), buffer.getNumChannels() });
    if (resetRequested_.exchange(false, std::memory_order_acq_rel)) meter_.resetPeakHistory();
    meter_.setPeakHoldEnabled(peakHoldEnabled_.load(std::memory_order_relaxed));

    if (numChannels > 0 && buffer.getNumSamples() > 0) {
        const float* pointers[2] = { buffer.getReadPointer(0),
                                     numChannels > 1 ? buffer.getReadPointer(1) : nullptr };
        meter_.process(pointers, numChannels, buffer.getNumSamples());
        const auto& reading = meter_.getReading();
        readings_[0].store(reading.channels[0].rmsDb, std::memory_order_relaxed);
        readings_[1].store(reading.channels[1].rmsDb, std::memory_order_relaxed);
        readings_[2].store(reading.channels[0].peakDb, std::memory_order_relaxed);
        readings_[3].store(reading.channels[1].peakDb, std::memory_order_relaxed);
        readings_[4].store(reading.channels[0].peakHoldDb, std::memory_order_relaxed);
        readings_[5].store(reading.channels[1].peakHoldDb, std::memory_order_relaxed);
        overs_.store(reading.overs, std::memory_order_relaxed);
        channelCount_.store(reading.channelCount, std::memory_order_relaxed);
    }
    // No gain stages, filters, processing, buffer.clear(), or additional latency.
}

void DioGainAudioProcessor::processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) {
    // Double-precision is not advertised to the host. Its buffers are also left untouched.
}

diogain::MeterReading DioGainAudioProcessor::getReading() const noexcept {
    diogain::MeterReading result;
    result.channels[0].rmsDb = readings_[0].load(std::memory_order_relaxed);
    result.channels[1].rmsDb = readings_[1].load(std::memory_order_relaxed);
    result.channels[0].peakDb = readings_[2].load(std::memory_order_relaxed);
    result.channels[1].peakDb = readings_[3].load(std::memory_order_relaxed);
    result.channels[0].peakHoldDb = readings_[4].load(std::memory_order_relaxed);
    result.channels[1].peakHoldDb = readings_[5].load(std::memory_order_relaxed);
    result.channelCount = channelCount_.load(std::memory_order_relaxed);
    result.overs = overs_.load(std::memory_order_relaxed);
    return result;
}

void DioGainAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::MemoryOutputStream stream(destData, false);
    stream.writeInt(2);
    stream.writeBool(isPeakHoldEnabled());
    stream.writeBool(isAdvancedMode());
    stream.writeInt(getUiScalePercent());
}

void DioGainAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (!data || sizeInBytes < 5) return;
    juce::MemoryInputStream stream(data, static_cast<std::size_t>(sizeInBytes), false);
    const auto version = stream.readInt();
    if (version == 1 || version == 2) {
        setPeakHoldEnabled(stream.readBool());
        if (version == 2 && stream.getNumBytesRemaining() >= 5) {
            setAdvancedMode(stream.readBool());
            setUiScalePercent(stream.readInt());
        }
    }
}

juce::AudioProcessorEditor* DioGainAudioProcessor::createEditor() {
    return new DioGainAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new DioGainAudioProcessor();
}