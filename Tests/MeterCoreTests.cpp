#include "MeterCore.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

using namespace diogain;

static void feedTone(MeterCore& meter, double desiredRmsDb,
                     double seconds = 3.0, int sampleRate = 48000) {
    constexpr int blockSize = 256;
    const double rms = std::pow(10.0, desiredRmsDb / 20.0);
    const double amplitude = rms * std::sqrt(2.0);
    std::vector<float> mono(blockSize);
    const float* inputs[] = { mono.data() };
    const auto totalSamples = static_cast<int>(seconds * sampleRate);
    for (int start = 0; start < totalSamples; start += blockSize) {
        const auto count = std::min(blockSize, totalSamples - start);
        for (int i = 0; i < count; ++i)
            mono[static_cast<std::size_t>(i)] = static_cast<float>(
                amplitude * std::sin(2.0 * 3.14159265358979323846 * 1000.0 * (start + i) / sampleRate));
        meter.process(inputs, 1, count);
    }
}

int main() {
    assert(classifyLevel(-90.0f) == LevelStatus::noSignal);
    assert(classifyLevel(-20.01f) == LevelStatus::low);
    assert(classifyLevel(-20.0f) == LevelStatus::acceptable);
    assert(classifyLevel(-18.0f) == LevelStatus::optimal);
    assert(classifyLevel(-17.0f) == LevelStatus::optimal);
    assert(classifyLevel(-16.0f) == LevelStatus::optimal);
    assert(classifyLevel(-15.0f) == LevelStatus::acceptable);
    assert(classifyLevel(-14.0f) == LevelStatus::acceptable);
    assert(classifyLevel(-13.99f) == LevelStatus::high);

    MeterCore meter;
    meter.prepare(48000.0);
    feedTone(meter, -17.0);
    const auto reading = meter.getReading();
    std::cout << "1 kHz test: RMS=" << reading.channels[0].rmsDb
              << " dBFS, peak=" << reading.channels[0].peakDb << " dBFS\n";
    assert(std::abs(reading.channels[0].rmsDb + 17.0f) < 0.2f);
    assert(classifyLevel(reading.statusRmsDb()) == LevelStatus::optimal);
    assert(reading.channels[0].peakDb > -16.0f);
    assert(reading.overs == 0);

    // Stereo decisions must flag a hot right channel despite a quiet left channel.
    meter.prepare(48000.0);
    std::vector<float> left(480, 0.05f), right(480, 0.25f);
    const float* stereo[] = { left.data(), right.data() };
    for (int i = 0; i < 300; ++i) meter.process(stereo, 2, 480);
    assert(meter.getReading().channelCount == 2);
    assert(meter.getReading().statusRmsDb() > -14.0f);
    assert(classifyLevel(meter.getReading().statusRmsDb()) == LevelStatus::high);

    // 3 consecutive clipped samples count as one over; the samples are unmodified.
    meter.prepare(48000.0);
    float clipped[] = { 0.0f, 1.1f, 1.2f, -1.3f, 0.0f, 1.0f, 0.0f };
    const float* oneChannel[] = { clipped };
    meter.process(oneChannel, 1, 7);
    assert(meter.getReading().overs == 2);
    assert(clipped[3] == -1.3f);
    meter.resetPeakHistory();
    assert(meter.getReading().overs == 0);
    assert(meter.getReading().channels[0].peakHoldDb == floorDb);

    meter.prepare(48000.0);
    float quiet[] = { 0.f, 0.f, 0.f, 0.f };
    const float* silent[] = { quiet };
    meter.process(silent, 1, 4);
    assert(classifyLevel(meter.getReading().statusRmsDb()) == LevelStatus::noSignal);

    std::cout << "All DioGain MeterCore checks passed.\n";
    return 0;
}