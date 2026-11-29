#include "NOscillator.hpp"

#include "imgui.h"
#include "imgui-knobs.hpp"

#include <stdexcept>

NOscillator::NOscillator(int size) {

    oscillators.reserve(size);
    for (int i = 0; i < size; ++i) {
        oscillators.push_back(Oscillator(Waveform::SAW, 1.0f / (float)size));
    }

    for (int i = 0; i < 30; ++i) {
        voices.push_back(new NOscillatorVoice(envelope, oscillators, unisonVoices, unisonDetune));
    }
}

StereoPair NOscillator::process() {
    if (mute.load(RELAXED)) {
        return {0.0f, 0.0f};
    }
    StereoPair mixedSample;
    for (auto& voice : voices) {
        mixedSample += voice->process();
    }
    mixedSample /= static_cast<float>(voices.size()); // Normalize and apply gain
    mixedSample *= gain.load(RELAXED);

    return mixedSample;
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
    std::atomic<unsigned int>& unisonVoices,
    std::atomic<float>&        unisonDetune)
    : Voice(env),
      oscillators(oscillators),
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

StereoPair NOscillatorVoice::process() {
    updateUnison();
    float envelopeAmp = envelope.update(state);

    if (state.stage == ADSR_Envelope::Stage::Idle) {
        return {0.0f, 0.0f};
    }

    float left  = 0.0f;
    float right = 0.0f;

    float count = 0.0f;

    for (size_t i = 0; i < oscillators.size(); ++i) {
        auto& osc = oscillators[i];

        for (auto& unison : states[i].voices) {
            float freqLeft  = frequency * (1.0f + unison.detuneLeft);
            float freqRight = frequency * (1.0f + unison.detuneRight);

            left += osc.process(freqLeft, unison.phaseLeft);
            right += osc.process(freqRight, unison.phaseRight);

            count += 1.0f;
        }
    }

    float amp = velocity * envelopeAmp / count;

    return {
        left * amp,
        right * amp};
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