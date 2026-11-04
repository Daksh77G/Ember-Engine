#ifndef SHRINE_STATE_H
#define SHRINE_STATE_H
#include <string>
struct ShrineState {
    static constexpr float REST_DURATION = 1.25f;
    bool menuOpen = false;
    bool controlsOpen = false;
    int selection = 0;
    bool resting = false;
    float remaining = 0.0f;
    float noticeTimer = 0.0f;
    std::string message;
    float messageTimer = 0.0f;
    int checkpointRoom = -1;
    float checkpointX = 150.0f;
    float checkpointY = 400.0f;
    float restX = 0.0f;
    float restY = 0.0f;
};
#endif
