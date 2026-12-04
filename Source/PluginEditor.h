#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// Skin-drawn tactile switch. No bitmap/borrowed hardware assets are used.
class DioGainHardwareButton final : public juce::TextButton {
public:
    explicit DioGainHardwareButton(const juce::String& text) : juce::TextButton(text) {}
    void paintButton(juce::Graphics& g, bool isOver, bool isDown) override;
};

class DioGainAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit DioGainAudioProcessorEditor(DioGainAudioProcessor&);
    ~DioGainAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    static constexpr float practicalWidth = 390.0f;
    static constexpr float advancedWidth = 900.0f;
    static constexpr float baseHeight = 760.0f;

    void timerCallback() override;
    void updateLayout();
    void updateModeButtons();
    void drawChassis(juce::Graphics&, juce::Rectangle<float>) const;
    void drawMeter(juce::Graphics&, juce::Rectangle<float>, const diogain::MeterReading&) const;
    void drawAdvancedPanel(juce::Graphics&, const diogain::MeterReading&) const;
    void drawHeader(juce::Graphics&) const;
    static juce::Colour levelColor(diogain::LevelStatus);
    static juce::String levelText(diogain::LevelStatus);
    static juce::String formatDb(float db);

    DioGainAudioProcessor& processor_;
    diogain::MeterReading reading_;
    DioGainHardwareButton practicalButton_ { "PRACTICAL" };
    DioGainHardwareButton advancedButton_ { "ADVANCE" };
    DioGainHardwareButton holdButton_ { "HOLD ON" };
    DioGainHardwareButton resetButton_ { "RESET" };
    DioGainHardwareButton scaleButton_ { "100%" };
    bool advanced_ = false;
    float scale_ = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DioGainAudioProcessorEditor)
};