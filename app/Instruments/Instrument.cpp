#include "Instrument.hpp"

#include <iostream>

constexpr unsigned int PresetFileVersion = 1;

void Instrument::serialize(json& j) const {
    j["name"]    = name;
    j["version"] = PresetFileVersion;
    j["gain"]    = gain.load();

    j["envelope"] = envelope.serialize();
}

void Instrument::deserialize(const json& j) {
    name = j.value("name", "Unnamed instrument");
    if (j["version"] != PresetFileVersion) {
        std::cout << "Preset version is invalid, continue with caution." << std::endl;
    }
    gain.store(j.value("gain", 0.5f), RELAXED);
    if (j.contains("envelope")) {
        envelope.deserialize(j["envelope"]);
    }
}

void Instrument::panic() {
    for (auto& voice : voices) {
        voice->panic();
    }
    activeNotes.clear();
}

void Instrument::startNote(int note, int velocity) {
    if (voices.empty()) return;

    // Pick the next voice in round-robin
    Voice* voice = voices[nextVoiceIndex];
    voice->startNote(note, velocity);

    // Track which voice is playing this note
    activeNotes[note] = voice;

    // Move to the next voice, wrap around
    nextVoiceIndex = (nextVoiceIndex + 1) % voices.size();
}

void Instrument::stopNote(int note) {
    auto it = activeNotes.find(note);
    if (it != activeNotes.end()) {
        it->second->stopNote();
        //activeNotes.erase(it);
    }
}
