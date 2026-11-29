#pragma once

#define RELAXED std::memory_order_relaxed

#include "imgui.h"
#include "imgui-knobs.hpp"

constexpr unsigned int sampleRate = 48000;
extern unsigned int bufferFrames;

#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct StereoPair {
    float left = 0.0f;
    float right = 0.0f;

    StereoPair& operator+=(const StereoPair& other) {
        left += other.left;
        right += other.right;
        return *this;
    }

    StereoPair& operator-=(const StereoPair& other) {
        left -= other.left;
        right -= other.right;
        return *this;
    }

    StereoPair& operator*=(float scalar) {
        left *= scalar;
        right *= scalar;
        return *this;
    }

    StereoPair& operator/=(float scalar) {
        left /= scalar;
        right /= scalar;
        return *this;
    }
};