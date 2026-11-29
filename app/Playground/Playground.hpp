#pragma once

#include <atomic>
#include <vector>
#include <array>
#include <cmath>

#include "Instrument.hpp"
#include "DebugBuffer.hpp"
#include "Audio.hpp"
#include "NOscillator.hpp"

class Playground {
public:

    NOscillator instrument{5};

    void process(float* out, unsigned int nFrames);
    void noteOn(int midiNote, float velocity);
    void noteOff(int midiNote);

    void render();

private:
    DebugBuffer debugBuffer{ (size_t) sampleRate / 20}; // 50 ms or so
    Audio audio{this};
};