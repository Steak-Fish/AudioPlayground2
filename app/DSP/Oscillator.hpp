#pragma once

#include <atomic>
#include <string>
#include <nlohmann/json.hpp>
using json = nlohmann::json;

#define RELAXED std::memory_order_relaxed

/**
 * @brief List of all waveforms
 * @note Visualization of the waveforms available at:
 *       https://www.desmos.com/calculator/9viyik7low
 */
enum class Waveform {
    SINE,
    SQUARE,
    SAW,
    TRIANGLE,
    TANH,
    
    COUNT
};

constexpr int NUM_WAVEFORMS = static_cast<int>(Waveform::COUNT);

std::string waveformToString(Waveform waveform);

class Oscillator {
public:
    struct BlockParameters {
        Waveform waveform = Waveform::SINE;
        float gain = 0.1f;
        float drive = 1.0f;
        float pitchMultiplier = 1.0f;
    };

    Oscillator(Waveform waveform, float gain);
    Oscillator() {
        waveform.store(static_cast<int>(Waveform::SINE), RELAXED);
        gain = 0.1;
    }
    nlohmann::json serialize() const;
    void deserialize(const nlohmann::json& json);
    std::atomic<int> offset_semitones{0};
    std::atomic<int> offset_cents{0};
    std::atomic<float> gain;
    std::atomic<size_t> waveform;
    std::atomic<float> drive = 1.0f;

    Waveform getWaveform() const;

    BlockParameters snapshotBlockParameters();
    void processBuffer(
        const BlockParameters& parameters,
        float frequencyLeft,
        float frequencyRight,
        float& phaseLeft,
        float& phaseRight,
        float* output,
        size_t nFrames);

    Oscillator(const Oscillator&) = delete;            // no copying
    Oscillator& operator=(const Oscillator&) = delete;

    // CUSTOM MOVE CONSTRUCTOR
    Oscillator(Oscillator&& other) noexcept
        : offset_semitones(other.offset_semitones.load(std::memory_order_relaxed)),
          offset_cents(other.offset_cents.load(std::memory_order_relaxed)),
          gain(other.gain.load(std::memory_order_relaxed)),
          waveform(other.waveform.load(std::memory_order_relaxed)),
          drive(other.drive.load(std::memory_order_relaxed)),
          cachedSemitones(other.cachedSemitones),
          cachedCents(other.cachedCents),
          cachedPitchMultiplier(other.cachedPitchMultiplier) {}
    Oscillator& operator=(Oscillator&&) = default;

    void render();

private:
    int   cachedSemitones       = 0;
    int   cachedCents           = 0;
    float cachedPitchMultiplier = 1.0f;
};