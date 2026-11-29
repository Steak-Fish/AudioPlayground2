#pragma once

#include <cmath>

inline float transposeSemitones(float baseHz, int semitoneOffset) {
    return baseHz * std::pow(2.0f, semitoneOffset / 12.0f);
}

inline float transposeCents(float baseHz, float centsOffset) {
    return baseHz * std::pow(2.0f, centsOffset / 1200.0f);
}