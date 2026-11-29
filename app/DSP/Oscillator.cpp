#include "Oscillator.hpp"

#include <cmath>

#include "imgui.h"
#include "imgui-knobs.hpp"
#include "Pitch.hpp"

constexpr float SAMPLE_RATE_INV = 1.0f / 48000.0f;
constexpr float TWO_PI          = 6.2831853071795864769f;

namespace {

float waveformSample(Waveform waveform, float phase, float drive) {
    switch (waveform) {
        case Waveform::SINE:
            return std::sin(TWO_PI * phase);
        case Waveform::SQUARE:
            return phase < 0.5f ? -1.0f : 1.0f;
        case Waveform::SAW:
            return 2.0f * phase - 1.0f;
        case Waveform::TRIANGLE:
            return 4.0f * std::fabs(phase - 0.5f) - 1.0f;
        case Waveform::TANH:
            return std::tanh(drive * std::sin(TWO_PI * phase));
        default:
            return 0.0f;
    }
}

void advancePhase(float& phase, float increment) {
    phase += increment;
    if (phase >= 1.0f) {
        phase -= 1.0f;
    } else if (phase < 0.0f) {
        phase += 1.0f;
    }
}

} // namespace

Oscillator::Oscillator(Waveform wf, float g)
    : gain(g), waveform(static_cast<size_t>(wf)) {
}

Waveform Oscillator::getWaveform() const {
    return static_cast<Waveform>(waveform.load(RELAXED));
}

Oscillator::BlockParameters Oscillator::snapshotBlockParameters() {
    BlockParameters parameters;
    parameters.gain = gain.load(std::memory_order_relaxed);
    parameters.waveform = static_cast<Waveform>(
        waveform.load(std::memory_order_relaxed));

    const int semitones = offset_semitones.load(std::memory_order_relaxed);
    const int cents = offset_cents.load(std::memory_order_relaxed);
    parameters.drive = parameters.waveform == Waveform::TANH
                           ? drive.load(std::memory_order_relaxed)
                           : 1.0f;

    if (semitones != cachedSemitones || cents != cachedCents) {
        cachedPitchMultiplier = transposeCents(
            transposeSemitones(1.0f, semitones),
            static_cast<float>(cents));
        cachedSemitones = semitones;
        cachedCents = cents;
    }

    parameters.pitchMultiplier = cachedPitchMultiplier;
    return parameters;
}

void Oscillator::processBuffer(
    const BlockParameters& parameters,
    float frequencyLeft,
    float frequencyRight,
    float& phaseLeft,
    float& phaseRight,
    float* output,
    size_t nFrames) {
    if (parameters.gain == 0.0f) {
        return;
    }

    frequencyLeft *= parameters.pitchMultiplier;
    frequencyRight *= parameters.pitchMultiplier;
    const float incrementLeft = frequencyLeft * SAMPLE_RATE_INV;
    const float incrementRight = frequencyRight * SAMPLE_RATE_INV;

    for (size_t i = 0; i < nFrames; ++i) {
        output[i * 2] +=
            waveformSample(parameters.waveform, phaseLeft, parameters.drive) *
            parameters.gain;
        output[i * 2 + 1] +=
            waveformSample(parameters.waveform, phaseRight, parameters.drive) *
            parameters.gain;
        advancePhase(phaseLeft, incrementLeft);
        advancePhase(phaseRight, incrementRight);
    }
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
    if (getWaveform() == Waveform::TANH) drive.store(j.value("drive", 1.0f), RELAXED);
    offset_semitones.store(j.value("offset_semitones", 0), RELAXED);
    offset_cents.store(j.value("offset_cents", 0), RELAXED);
}