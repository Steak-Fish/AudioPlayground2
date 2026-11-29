#include <stdio.h>
#include <iostream>
#include <cmath>
#include <atomic>
#include <thread>

#include "Playground.hpp"
#include "imgui.h"
#include "engine.hpp"
#include "implot.h"

#include <chrono>
#include <iomanip>
#include <vector>
#include <numeric>

void gameLogic(const Nova::FrameCtx&, void* userData) {
    Playground& playground = *reinterpret_cast<Playground*>(userData);

    playground.render();
}

int main(void) {

    Playground         playground = Playground();
    Nova::EngineConfig config;
    config.userData               = &playground;
    config.appMajorVer            = 2;
    config.appMinorVer            = 3;
    config.appPatchVer            = 0;
    config.title                  = "Audio Playground 2";

    Nova::Engine engine(config);

    ImPlot::CreateContext();

    engine.loop(gameLogic);

    return 0;
}