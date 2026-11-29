#include "Oscillator.hpp"

#include <cmath>

#include "imgui.h"
#include "imgui-knobs.hpp"
#include "Pitch.hpp"

Oscillator::Oscillator(Waveform wf, float g)
    : gain(g), waveform(static_cast<size_t>(wf)) {
}

Waveform Oscillator::getWaveform() const {
    return static_cast<Waveform>(waveform.load(RELAXED));
}

float Oscillator::process(float frequency, float& phase) {
    if (gain.load(RELAXED) == 0.0f) {
        return 0.0f;
    }
    // Simple sine wave oscillator
    float freq = frequency;
    freq       = transposeSemitones(freq, offset_semitones.load(RELAXED));
    freq       = transposeCents(freq, offset_cents.load(RELAXED));
    float g    = gain.load(RELAXED);

    float sample;

    switch (getWaveform()) {
        case Waveform::SINE:
            sample = std::sin(2.0f * M_PI * phase);
            break;
        case Waveform::SQUARE:
            sample = (std::fmod(std::floor(2.0 * phase), 2.0) * 2.0) - 1.0;
            break;
        case Waveform::SAW:
            sample = std::fmod(2 * phase, 2) - 1;
            break;
        case Waveform::TRIANGLE:
            sample = 4.0f * std::fabs(phase - 0.5f) - 1.0f;
            break;
        case Waveform::TANH:
            sample = std::tanh(drive * std::sin(2.0f * M_PI * phase));
            break;
        default:
            sample = 0;
    }

    phase += freq / 48000.0f;
    if (phase >= 1.0f) phase -= 1.0f;

    return sample * g;
}

void Oscillator::render() {
    int offsetSemitonesVal = offset_semitones.load(std::memory_order_relaxed);
    if (ImGuiKnobs::KnobInt("ST", &offsetSemitonesVal, -24, 24, 0.0f, "%i", ImGuiKnobVariant_Tick, 35.0f)) {
        offset_semitones.store(offsetSemitonesVal, std::memory_order_relaxed);
    }
    ImGui::SameLine();
    int offsetCentsVal = offset_cents.load(std::memory_order_relaxed);
    if (ImGuiKnobs::KnobInt("CT", &offsetCentsVal, -100, 100, 0.0f, "%i", ImGuiKnobVariant_Tick, 35.0f)) {
        offset_cents.store(offsetCentsVal, std::memory_order_relaxed);
    }
    ImGui::SameLine();

    float gainValue = gain.load(std::memory_order_relaxed);
    if (ImGuiKnobs::Knob("Gain", &gainValue, 0.0f, 1.0f, 0.0f, "%.3f %", ImGuiKnobVariant_Tick, 35.0f)) {
        gain.store(gainValue, std::memory_order_relaxed);
    }
    ImGui::SameLine();

    Waveform    wf       = static_cast<Waveform>(waveform.load(std::memory_order_relaxed));
    std::string wfString = waveformToString(wf);

    if (wf == Waveform::TANH) {
        float driveValue = drive.load(std::memory_order_relaxed);
        if (ImGuiKnobs::Knob("Drive", &driveValue, 0.0f, 5.0f, 0.0f, "%.3f %", ImGuiKnobVariant_Tick, 35.0f)) {
            drive.store(driveValue, std::memory_order_relaxed);
        }
        ImGui::SameLine();
    }

    if (ImGui::BeginCombo("##Waveform", wfString.c_str())) {
        for (int i = 0; i < static_cast<int>(Waveform::COUNT); i++) {
            bool is_selected = (i == static_cast<int>(wf));

            if (ImGui::Selectable(waveformToString(static_cast<Waveform>(i)).c_str(), is_selected)) {
                waveform.store(i, std::memory_order_relaxed);
                wf = static_cast<Waveform>(i);
            }

            if (is_selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
}

std::string waveformToString(Waveform waveform) {
    switch (waveform) {
        case Waveform::SINE:
            return ("Sine");
        case Waveform::SAW:
            return ("Saw");
        case Waveform::SQUARE:
            return ("Square");
        case Waveform::TRIANGLE:
            return ("Triangle");
        case Waveform::TANH:
            return ("Tanh");
        default:
            return ("Undefined");
    }
}

Waveform waveformFromString(const std::string& waveform) {
    if (waveform == "Sine")
        return Waveform::SINE;
    if (waveform == "Saw")
        return Waveform::SAW;
    if (waveform == "Square")
        return Waveform::SQUARE;
    if (waveform == "Triangle")
        return Waveform::TRIANGLE;
    if (waveform == "Tanh")
        return Waveform::TANH;

    return Waveform::SINE; // fallback
}

json Oscillator::serialize() const {
    json j = {
        {"waveform", waveformToString(getWaveform())},
        {"gain", gain.load(RELAXED)},
        {"offset_semitones", offset_semitones.load(RELAXED)},
        {"offset_cents", offset_cents.load(RELAXED)}};

    if (getWaveform() == Waveform::TANH) {
        j["drive"] = drive.load(RELAXED);
    }

    return j;
}

void Oscillator::deserialize(const json& j) {
    waveform.store(static_cast<size_t>(waveformFromString(j.value("waveform", "Sine"))), RELAXED);
    gain.store(j.value("gain", 0.1f), RELAXED);
    if(getWaveform() == Waveform::TANH) drive.store(j.value("drive", 1.0f), RELAXED);
    offset_semitones.store(j.value("offset_semitones", 0), RELAXED);
    offset_cents.store(j.value("offset_cents", 0), RELAXED);
}