#include "Playground.hpp"

#include <cmath>
#include <iostream>

#include "imgui.h"
#include "imgui-knobs.hpp"
#include "implot.h"

void Playground::process(float* out, unsigned int nFrames) {

    //if(!instrument) return;

    for (unsigned int i = 0; i < nFrames; i++) {

        StereoPair sample = instrument.process();

        debugBuffer.write(sample);

        out[i * 2 + 0] = sample.left;  //gain.load(RELAXED); // L
        out[i * 2 + 1] = sample.right; //gain.load(RELAXED); // R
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

    audio.render();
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