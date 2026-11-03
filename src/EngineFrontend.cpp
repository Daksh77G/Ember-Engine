#include "Engine.h"
#include <algorithm>

bool Engine::ShouldRenderTitle() const {
    return frontend.mode == FrontendMode::TITLE ||
           frontend.mode == FrontendMode::FADE_TITLE ||
           (frontend.mode == FrontendMode::FADE_QUIT && frontend.quitFromTitle);
}

void Engine::OpenPauseMenu() {
    player.ClearJumpBuffer();
    player.coyoteTimer = 0.0f;
    frontend.mode = FrontendMode::PAUSED;
    frontend.selection = 0;
    player.moveLeft = false;
    player.moveRight = false;
}

void Engine::BeginQuit() {
    if (frontend.sessionStarted && !SaveGame()) return;
    frontend.quitFromTitle = ShouldRenderTitle();
    frontend.elapsed = 0.0f;
    frontend.mode = FrontendMode::FADE_QUIT;
}

bool Engine::HandleFrontendEvent(const SDL_Event& event) {
    if (frontend.mode == FrontendMode::PLAYING) return false;
    if (event.type != SDL_KEYDOWN || event.key.repeat) return true;
    const SDL_Keycode key = event.key.keysym.sym;
    const bool up = key == SDLK_w || key == SDLK_UP;
    const bool down = key == SDLK_s || key == SDLK_DOWN;
    const bool confirm = key == SDLK_RETURN || key == SDLK_KP_ENTER;
    if (frontend.mode == FrontendMode::TITLE) {
        if (frontend.confirmNew) {
            if (up || down || key == SDLK_a || key == SDLK_d ||
                key == SDLK_LEFT || key == SDLK_RIGHT) {
                frontend.confirmation = 1 - frontend.confirmation;
            } else if (key == SDLK_ESCAPE) {
                frontend.confirmNew = false;
            } else if (confirm) {
                if (frontend.confirmation == 0) {
                    frontend.confirmNew = false;
                    frontend.pendingContinue = false;
                    frontend.elapsed = 0.0f;
                    frontend.mode = FrontendMode::FADE_TITLE;
                } else frontend.confirmNew = false;
            }
            return true;
        }
        if (up || down) {
            const int step = up ? 2 : 1;
            do { frontend.selection = (frontend.selection + step) % 3; }
            while (frontend.selection == 0 && !frontend.hasSave);
        } else if (confirm) {
            if (frontend.selection == 2) BeginQuit();
            else if (frontend.selection == 1 && frontend.saveExists) {
                frontend.confirmNew = true;
                frontend.confirmation = 1;
            } else {
                frontend.pendingContinue = frontend.selection == 0;
                frontend.elapsed = 0.0f;
                frontend.mode = FrontendMode::FADE_TITLE;
            }
        }
    } else if (frontend.mode == FrontendMode::PAUSED) {
        if (key == SDLK_ESCAPE) frontend.mode = FrontendMode::PLAYING;
        else if (up || down) frontend.selection = (frontend.selection + (up ? 2 : 1)) % 3;
        else if (confirm) {
            if (frontend.selection == 0) frontend.mode = FrontendMode::PLAYING;
            else if (frontend.selection == 1) {
                if (SaveGame()) {
                    frontend.elapsed = 0.0f;
                    frontend.mode = FrontendMode::FADE_RETURN;
                }
            } else BeginQuit();
        }
    }
    return true;
}

bool Engine::UpdateFrontend(double deltaTime) {
    const float dt = std::max(0.0f, static_cast<float>(deltaTime));
    frontend.clock += dt;
    frontend.saveNoticeTimer = std::max(0.0f, frontend.saveNoticeTimer - dt);
    if (frontend.mode == FrontendMode::PLAYING) return false;
    if (frontend.mode == FrontendMode::TITLE) {
        frontend.titleReveal = std::min(1.0f, frontend.titleReveal + dt / 0.8f);
    } else if (frontend.mode == FrontendMode::FADE_TITLE) {
        frontend.elapsed += dt;
        if (frontend.elapsed >= 0.45f) {
            SaveData data;
            bool recovered = false;
            const bool available = !frontend.pendingContinue || FindValidSave(data, recovered);
            if (!available || !StartSession(data)) {
                frontend.mode = FrontendMode::TITLE;
                frontend.titleReveal = 0.0f;
                RefreshContinue();
                frontend.message = "COULD NOT LOAD GAME - CHECK AREA FILES";
                return true;
            }
            if (!frontend.pendingContinue) SaveGame();
            if (recovered) {
                frontend.saveNotice = "LOADED BACKUP SAVE";
                frontend.saveNoticeTimer = 7.0f;
            }
            frontend.elapsed = 0.0f;
            frontend.mode = FrontendMode::FADE_WORLD;
        }
    } else if (frontend.mode == FrontendMode::FADE_WORLD) {
        frontend.elapsed += dt;
        if (frontend.elapsed >= FrontendState::REVEAL_SECONDS) {
            frontend.elapsed = FrontendState::REVEAL_SECONDS;
            frontend.mode = FrontendMode::PLAYING;
        }
    } else if (frontend.mode == FrontendMode::FADE_RETURN) {
        frontend.elapsed += dt;
        if (frontend.elapsed >= 0.45f) {
            frontend.sessionStarted = false;
            frontend.mode = FrontendMode::TITLE;
            frontend.titleReveal = 0.0f;
            frontend.elapsed = 0.0f;
            RefreshContinue();
        }
    } else if (frontend.mode == FrontendMode::FADE_QUIT) {
        frontend.elapsed += dt;
        if (frontend.elapsed >= 0.45f) isRunning = false;
    }
    return true;
}



