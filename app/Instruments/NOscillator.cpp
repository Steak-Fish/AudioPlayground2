#include "NOscillator.hpp"

#include "imgui.h"
#include "imgui-knobs.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace {
constexpr size_t MAX_PROCESS_CHUNK = 256;
}

NOscillator::NOscillator(int size) {

    oscillators.reserve(size);
    for (int i = 0; i < size; ++i) {
        oscillators.push_back(Oscillator(Waveform::SAW, 1.0f / (float)size));
    }

    blockParameters.resize(oscillators.size());
    for (int i = 0; i < 30; ++i) {
        voices.push_back(new NOscillatorVoice(
            envelope, oscillators, blockParameters, unisonVoices, unisonDetune));
    }
}

void NOscillator::processBuffer(float* output, unsigned int nFrames) {
    std::fill_n(output, static_cast<size_t>(nFrames) * 2, 0.0f);
    if (mute.load(RELAXED)) {
        return;
    }

    for (size_t i = 0; i < oscillators.size(); ++i) {
        blockParameters[i] = oscillators[i].snapshotBlockParameters();
    }

    for (auto& voice : voices) {
        voice->processBuffer(output, nFrames);
    }

    const float outputGain = voices.empty()
                                 ? 0.0f
                                 : gain.load(RELAXED) /
                                       static_cast<float>(voices.size());
    for (size_t i = 0; i < static_cast<size_t>(nFrames) * 2; ++i) {
        output[i] *= outputGain;
    }
}

void NOscillator::setWaveform(size_t index, Waveform waveform) {
    oscillators.at(index).waveform.store(
        static_cast<size_t>(waveform), RELAXED);
}

void NOscillator::setOscillatorTransposition(
    size_t index, int semitones, int cents) {
    auto& oscillator = oscillators.at(index);
    oscillator.offset_semitones.store(semitones, RELAXED);
    oscillator.offset_cents.store(cents, RELAXED);
}

void NOscillator::render() {
    ImGui::Text("N-Oscillator");
    ImGui::BeginGroup();
    bool muted = mute.load(RELAXED);
    ImGui::Checkbox("Muted##N-Oscillator", &muted);
    mute.store(muted, RELAXED);

    ImGui::Checkbox("Editing##N-Oscillator", &editing);
    ImGui::EndGroup();

    ImGui::SameLine();

    float gainValue = gain.load();
    ImGuiKnobs::Knob("Gain", &gainValue, 0.0f, 1.0f, 0.0f, "%.3f %", ImGuiKnobVariant_Tick, 40.0f);
    gain.store(gainValue, RELAXED);

    if (editing) {
        ImGui::Begin("N-Oscillator Editor");
        envelope.render();
        for (size_t i = 0; i < oscillators.size(); ++i) {
            ImGui::PushID(static_cast<int>(i));
            ImGui::Text("Oscillator %zu", i);
            oscillators[i].render();
            ImGui::Separator();
            ImGui::PopID();
        }

        if (ImGui::Button("Save")) {
            json j;
            serialize(j);

            std::ofstream file("preset.json");
            file << j.dump(4);
        }

        ImGui::SameLine();

        if (ImGui::Button("Load")) {

            std::ifstream file("preset.json");

            json j;
            file >> j;
            deserialize(j);
        }
        ImGui::End();
    }
}

NOscillatorVoice::NOscillatorVoice(
    ADSR_Envelope&             env,
    std::vector<Oscillator>&   oscillators,
    std::vector<Oscillator::BlockParameters>& blockParameters,
    std::atomic<unsigned int>& unisonVoices,
    std::atomic<float>&        unisonDetune)
    : Voice(env),
      oscillators(oscillators),
      blockParameters(blockParameters),
      unisonVoices(unisonVoices),
      unisonDetune(unisonDetune) {
    states.resize(oscillators.size());

    updateUnison();
}

void NOscillatorVoice::updateUnison() {
    unsigned int count = unisonVoices.load(RELAXED);

    for (auto& osc : states) {
        if (osc.voices.size() != count) {
            osc.voices.resize(count);

            for (auto& voice : osc.voices) {
                voice.phaseLeft  = 0.0f;
                voice.phaseRight = 0.0f;

                const float detune = unisonDetune.load(RELAXED);
                const float amount = ((float)rand() / RAND_MAX * 2.0f - 1.0f) * detune;

                voice.detuneLeft  = amount;
                voice.detuneRight = -amount;
            }
        }
    }
}

void NOscillatorVoice::processBuffer(float* output, unsigned int nFrames) {
    updateUnison();

    float count = 0.0f;
    for (const auto& oscState : states) {
        count += static_cast<float>(oscState.voices.size());
    }
    const float voiceGain = count == 0.0f ? 0.0f : velocity / count;

    std::array<float, MAX_PROCESS_CHUNK> amplitudes;
    std::array<float, MAX_PROCESS_CHUNK * 2> voiceSamples;

    for (size_t offset = 0; offset < nFrames;) {
        const size_t chunkFrames = std::min(
            MAX_PROCESS_CHUNK, static_cast<size_t>(nFrames) - offset);
        size_t activeFrames = 0;

        for (; activeFrames < chunkFrames; ++activeFrames) {
            const float envelopeAmp = envelope.update(state);
            if (state.stage == ADSR_Envelope::Stage::Idle) {
                break;
            }
            amplitudes[activeFrames] = envelopeAmp * voiceGain;
        }

        if (activeFrames > 0) {
            float* chunkOutput = output + offset * 2;
            std::fill_n(voiceSamples.data(), activeFrames * 2, 0.0f);

            for (size_t i = 0; i < oscillators.size(); ++i) {
                auto& osc = oscillators[i];

                for (auto& unison : states[i].voices) {
                    const float freqLeft =
                        frequency * (1.0f + unison.detuneLeft);
                    const float freqRight =
                        frequency * (1.0f + unison.detuneRight);

                    osc.processBuffer(
                        blockParameters[i],
                        freqLeft,
                        freqRight,
                        unison.phaseLeft,
                        unison.phaseRight,
                        voiceSamples.data(),
                        activeFrames);
                }
            }

            for (size_t i = 0; i < activeFrames; ++i) {
                const float amplitude = amplitudes[i];
                chunkOutput[i * 2] += voiceSamples[i * 2] * amplitude;
                chunkOutput[i * 2 + 1] +=
                    voiceSamples[i * 2 + 1] * amplitude;
            }
        }

        offset += chunkFrames;
    }
}

void NOscillatorVoice::startNote(int note, int velocity) {
    Voice::startNote(note, velocity);

    for (auto& oscState : states) {
        for (auto& unison : oscState.voices) {
            float phase  = phaseDist(rng);
            float offset = phaseDist(rng) * 0.25f - 0.125f;

            unison.phaseLeft  = std::fmod(phase - offset + 1.0f, 1.0f);
            unison.phaseRight = std::fmod(phase + offset + 1.0f, 1.0f);
        }
    }
}

void NOscillator::serialize(json& j) const {
    Instrument::serialize(j);

    j["oscillators"] = json::array();

    for (auto& osc : oscillators) {
        j["oscillators"].push_back(osc.serialize());
    }
}

void NOscillator::deserialize(const json& j) {
    Instrument::deserialize(j);

    auto& oscs = j["oscillators"];

    for (size_t i = 0; i < oscs.size(); i++) {
        oscillators[i].deserialize(oscs[i]);
    }
}