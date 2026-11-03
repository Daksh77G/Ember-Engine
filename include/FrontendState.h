#ifndef FRONTEND_STATE_H
#define FRONTEND_STATE_H
#include <string>
enum class FrontendMode { TITLE, PLAYING, PAUSED, FADE_TITLE, FADE_WORLD, FADE_QUIT, FADE_RETURN };
struct FrontendState {
    static constexpr float REVEAL_SECONDS = 5.0f;
    FrontendMode mode = FrontendMode::TITLE;
    int selection = 1;
    bool hasSave = false;
    bool saveExists = false;
    bool confirmNew = false;
    int confirmation = 1;
    bool pendingContinue = false;
    bool quitFromTitle = true;
    bool sessionStarted = false;
    float elapsed = 0.0f;
    float clock = 0.0f;
    float titleReveal = 0.0f;
    std::string message;
    std::string saveNotice;
    float saveNoticeTimer = 0.0f;
};
#endif
