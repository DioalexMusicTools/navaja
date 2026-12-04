#pragma once

// DioGain metering core. No JUCE dependency, allocation, locks, or audio modification.
// dBFS RMS uses a 300 ms exponential mean-square estimator (not EBU R128 LUFS).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace diogain {

constexpr float floorDb = -90.0f;
constexpr float targetMinDb = -18.0f;
constexpr float targetMaxDb = -16.0f;
constexpr float toleranceDb = 2.0f;
constexpr float acceptableMinDb = targetMinDb - toleranceDb;
constexpr float acceptableMaxDb = targetMaxDb + toleranceDb;

inline float amplitudeToDb(double amplitude) noexcept {
    if (!(amplitude > 0.0) || !std::isfinite(amplitude)) return floorDb;
    return std::max(floorDb, static_cast<float>(20.0 * std::log10(amplitude)));
}

enum class LevelStatus { noSignal, low, acceptable, optimal, high };

inline LevelStatus classifyLevel(float rmsDb) noexcept {
    if (rmsDb <= -75.0f) return LevelStatus::noSignal;
    if (rmsDb < acceptableMinDb) return LevelStatus::low;
    if (rmsDb >= targetMinDb && rmsDb <= targetMaxDb) return LevelStatus::optimal;
    if (rmsDb <= acceptableMaxDb) return LevelStatus::acceptable;
    return LevelStatus::high;
}

struct ChannelReading {
    float rmsDb = floorDb;
    float peakDb = floorDb;
    float peakHoldDb = floorDb;
};

struct MeterReading {
    std::array<ChannelReading, 2> channels {};
    int channelCount = 0;
    std::uint32_t overs = 0;

    // For a stereo source, the higher channel RMS is deliberately used for status;
    // this prevents a dangerously hot channel from being hidden in an L/R average.
    float statusRmsDb() const noexcept {
        if (channelCount <= 0) return floorDb;
        if (channelCount == 1) return channels[0].rmsDb;
        return std::max(channels[0].rmsDb, channels[1].rmsDb);
    }
};

class MeterCore {
public:
    void prepare(double newSampleRate) noexcept {
        sampleRate_ = newSampleRate > 1000.0 ? newSampleRate : 48000.0;
        clear();
    }

    void clear() noexcept {
        channelStates_ = {};
        overs_ = 0;
        previousSampleWasOver_ = false;
        reading_ = {};
    }

    void resetPeakHistory() noexcept {
        overs_ = 0;
        previousSampleWasOver_ = false;
        for (auto& ch : channelStates_) ch.heldPeak = 0.0;
        reading_.overs = 0;
        for (auto& ch : reading_.channels) ch.peakHoldDb = floorDb;
    }

    void setPeakHoldEnabled(bool enabled) noexcept { peakHoldEnabled_ = enabled; }

    // channels contains up to two channel pointers. This function only reads samples.
    // It is safe for mono and stereo audio, including empty audio buffers.
    void process(const float* const* channels, int numChannels, int numSamples) noexcept {
        if (numChannels <= 0 || numSamples <= 0 || channels == nullptr) return;
        const auto active = std::min(numChannels, 2);
        const auto rmsAlpha = std::exp(-static_cast<double>(numSamples) / (0.30 * sampleRate_));
        const auto peakDecay = std::exp(-static_cast<double>(numSamples) / (0.65 * sampleRate_));

        std::array<double, 2> sumSquares {};
        std::array<double, 2> currentPeaks {};

        for (int i = 0; i < numSamples; ++i) {
            bool over = false;
            for (int ch = 0; ch < active; ++ch) {
                const double raw = channels[ch] != nullptr ? channels[ch][i] : 0.0;
                const double value = std::isfinite(raw) ? raw : 0.0;
                const auto magnitude = std::abs(value);
                sumSquares[static_cast<std::size_t>(ch)] += value * value;
                currentPeaks[static_cast<std::size_t>(ch)] =
                    std::max(currentPeaks[static_cast<std::size_t>(ch)], magnitude);
                over = over || magnitude >= 1.0;
            }
            // Count a continuous clipping run as one over, not one per sample.
            if (over && !previousSampleWasOver_ && overs_ != UINT32_MAX) ++overs_;
            previousSampleWasOver_ = over;
        }

        for (int ch = 0; ch < active; ++ch) {
            auto& state = channelStates_[static_cast<std::size_t>(ch)];
            const auto power = sumSquares[static_cast<std::size_t>(ch)] / numSamples;
            state.smoothedPower = rmsAlpha * state.smoothedPower + (1.0 - rmsAlpha) * power;
            state.displayPeak = std::max(currentPeaks[static_cast<std::size_t>(ch)],
                                          state.displayPeak * peakDecay);
            if (peakHoldEnabled_)
                state.heldPeak = std::max(state.heldPeak, currentPeaks[static_cast<std::size_t>(ch)]);
            else
                state.heldPeak = state.displayPeak;

            auto& output = reading_.channels[static_cast<std::size_t>(ch)];
            output.rmsDb = amplitudeToDb(std::sqrt(state.smoothedPower));
            output.peakDb = amplitudeToDb(state.displayPeak);
            output.peakHoldDb = amplitudeToDb(state.heldPeak);
        }
        for (int ch = active; ch < 2; ++ch) reading_.channels[static_cast<std::size_t>(ch)] = {};
        reading_.channelCount = active;
        reading_.overs = overs_;
    }

    const MeterReading& getReading() const noexcept { return reading_; }

private:
    struct ChannelState {
        double smoothedPower = 0.0;
        double displayPeak = 0.0;
        double heldPeak = 0.0;
    };
    std::array<ChannelState, 2> channelStates_ {};
    MeterReading reading_ {};
    double sampleRate_ = 48000.0;
    std::uint32_t overs_ = 0;
    bool previousSampleWasOver_ = false;
    bool peakHoldEnabled_ = true;
};

} // namespace diogain