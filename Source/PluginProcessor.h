#pragma once

#include <JuceHeader.h>
#include "MeterCore.h"
#include <array>
#include <atomic>

class DioGainAudioProcessor final : public juce::AudioProcessor {
public:
    DioGainAudioProcessor();
    ~DioGainAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void processBlock(juce::AudioBuffer<double>& buffer, juce::MidiBuffer& midiMessages) override;
    bool supportsDoublePrecisionProcessing() const override { return false; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    diogain::MeterReading getReading() const noexcept;
    void requestReset() noexcept { resetRequested_.store(true, std::memory_order_release); }
    void setPeakHoldEnabled(bool enabled) noexcept { peakHoldEnabled_.store(enabled, std::memory_order_relaxed); }
    bool isPeakHoldEnabled() const noexcept { return peakHoldEnabled_.load(std::memory_order_relaxed); }
    void setAdvancedMode(bool value) noexcept { advancedMode_.store(value, std::memory_order_relaxed); }
    bool isAdvancedMode() const noexcept { return advancedMode_.load(std::memory_order_relaxed); }
    void setUiScalePercent(int value) noexcept { uiScalePercent_.store(std::max(75, std::min(200, value)), std::memory_order_relaxed); }
    int getUiScalePercent() const noexcept { return uiScalePercent_.load(std::memory_order_relaxed); }

private:
    diogain::MeterCore meter_;
    std::array<std::atomic<float>, 6> readings_ {};
    std::atomic<int> channelCount_ { 0 };
    std::atomic<std::uint32_t> overs_ { 0 };
    std::atomic<bool> resetRequested_ { false };
    std::atomic<bool> peakHoldEnabled_ { true };
    std::atomic<bool> advancedMode_ { false };
    std::atomic<int> uiScalePercent_ { 100 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DioGainAudioProcessor)
};