#pragma once

#include <vector>
#include <map>
#include <string>
#include "Voice.hpp"

class Instrument {
public:
    Instrument()                 = default;
    virtual void processBuffer(float* output, unsigned int nFrames) = 0;
    virtual void       render()  = 0;
    virtual void       serialize(json& j) const;
    virtual void       deserialize(const json& j);

    void panic();

    void startNote(int note, int velocity);
    void stopNote(int note);

protected:
    std::string        name;
    std::atomic<float> gain{0.5f};
    std::atomic<bool>  mute{false};
    ADSR_Envelope      envelope;

    bool                  editing = true;
    std::vector<Voice*>   voices;
    std::map<int, Voice*> activeNotes;
    int                   nextVoiceIndex = 0;
};