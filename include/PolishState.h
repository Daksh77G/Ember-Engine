#ifndef POLISH_STATE_H
#define POLISH_STATE_H
#include <string>
struct PolishState {
    bool shakeEnabled = true;
    float playerFlash = 0.0f;
    float shakeTimer = 0.0f;
    float staminaPulse = 0.0f;
    float soulPulse = 0.0f;
    float messageTimer = 0.0f;
    std::string message;
};
#endif
