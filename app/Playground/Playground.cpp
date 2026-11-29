#include "Playground.hpp"

#include <cmath>
#include <iostream>

#include "imgui.h"
#include "imgui-knobs.hpp"
#include "implot.h"

Playground::Playground(bool startAudio) {
    if (startAudio) {
        audio = std::make_unique<Audio>(this);
    }
}

void Playground::processBuffer(float* out, unsigned int nFrames) {
    instrument.processBuffer(out, nFrames);
    for (unsigned int i = 0; i < nFrames; ++i) {
        debugBuffer.write({out[i * 2], out[i * 2 + 1]});
    }
};

void Playground::noteOn(int midiNote, float velocity) {

    instrument.startNote(midiNote, static_cast<int>(velocity * 127));
}

void Playground::noteOff(int midiNote) {
    instrument.stopNote(midiNote);
}

void Playground::render() {
    ImGui::Begin("Playground");

    //ImGui::Text("Sample Rate: %.1f", sampleRate);

    if (audio) {
        audio->render();
    }
    instrument.render();

    std::vector<StereoPair> waveform;
    debugBuffer.getSnapshot(waveform);

    if (ImPlot::BeginPlot("Debug Waveform")) {
        ImPlot::SetupAxisLimits(ImAxis_X1, 0, waveform.size(), ImGuiCond_Always);
        ImPlot::SetupAxisLimits(ImAxis_Y1, -1.0, 1.0, ImGuiCond_Always);

        ImPlot::PlotLine(
            "Left",
            &waveform[0].left,
            static_cast<int>(waveform.size()),
            1.0,
            0.0,
            {ImPlotProp_Stride, sizeof(StereoPair)});

        ImPlot::PlotLine(
            "Right",
            &waveform[0].right,
            static_cast<int>(waveform.size()),
            1.0,
            0.0,
            {ImPlotProp_Stride, sizeof(StereoPair)});

        ImPlot::EndPlot();
    }

    if (ImGui::Button("Panic", ImVec2(128, 64))) {
        instrument.panic();
    }

    ImGui::End();
}