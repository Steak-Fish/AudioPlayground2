#pragma once

#include <atomic>
#include <vector>

#include "Pitch.hpp"

#define RELAXED std::memory_order_relaxed

struct DebugBuffer {
    std::vector<StereoPair> buffer;
    std::atomic<size_t>     writeIndex{0};

    DebugBuffer(size_t size) : buffer(size) {
    }

    void write(StereoPair value) {
        const size_t index            = writeIndex.fetch_add(1, RELAXED);
        buffer[index % buffer.size()] = value;
    }

    void getSnapshot(std::vector<StereoPair>& out) {
        size_t idx = writeIndex.load(RELAXED);
        out.resize(buffer.size());
        for (size_t i = 0; i < buffer.size(); ++i)
            out[i] = buffer[(idx + i) % buffer.size()];
    }
};