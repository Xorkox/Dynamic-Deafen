#pragma once
#include <cmath>
struct RunState {
    float target = 0;
    bool active = false;
    void begin(float start, bool startPos, float normal, float offset) {
        target = startPos ? start + offset : normal;
        active = std::isfinite(target) && target <= 100.f;
    }
    bool reached(float progress) const { return active && std::isfinite(progress) && progress >= target; }
    void stop() { active = false; }
};
