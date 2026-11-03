#ifndef SHRINE_STATE_H
#define SHRINE_STATE_H

struct ShrineState {
    static constexpr float REST_DURATION = 1.25f;

    bool resting = false;
    bool keyWasDown = false;
    float remaining = 0.0f;
    float noticeTimer = 0.0f;

    int checkpointRoom = -1;
    float checkpointX = 150.0f;
    float checkpointY = 400.0f;

    float restX = 0.0f;
    float restY = 0.0f;
};

#endif
