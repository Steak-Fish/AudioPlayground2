#pragma once

#include "Instrument.hpp"
#include "Oscillator.hpp"
#include "Voice.hpp"

#include <vector>
#include <random>
#include <fstream>

class NOscillator : public Instrument {
public:
    NOscillator(int size);
    void       processBuffer(float* output, unsigned int nFrames) override;
    void       render() override;
    void       setWaveform(size_t index, Waveform waveform);
    void       setOscillatorTransposition(
        size_t index, int semitones, int cents);
    void       serialize(json& j) const override;
    void       deserialize(const json& j);

private:
    std::vector<Oscillator>               oscillators;
    std::vector<Oscillator::BlockParameters> blockParameters;

    std::atomic<unsigned int> unisonVoices{4};
    std::atomic<float>        unisonDetune{0.008f};
};

class NOscillatorVoice : public Voice {
public:
    NOscillatorVoice(
        ADSR_Envelope&             env,
        std::vector<Oscillator>&   oscillators,
        std::vector<Oscillator::BlockParameters>& blockParameters,
        std::atomic<unsigned int>& unisonVoices,
        std::atomic<float>&        unisonDetune);

    void       startNote(int note, int velocity) override;
    void       processBuffer(float* output, unsigned int nFrames) override;
    void       updateUnison();

private:
    struct UnisonState {
        float phaseLeft   = 0.0f;
        float phaseRight  = 0.0f;
        float detuneLeft  = 0.0f;
        float detuneRight = 0.0f;
    };

    struct OscState {
        std::vector<UnisonState> voices;
    };

    std::vector<Oscillator>& oscillators;
    std::vector<Oscillator::BlockParameters>& blockParameters;
    std::vector<OscState>    states;

    std::atomic<unsigned int>& unisonVoices;
    std::atomic<float>&        unisonDetune;

    std::mt19937                          rng{std::random_device{}()};
    std::uniform_real_distribution<float> phaseDist{0.0f, 1.0f};
};