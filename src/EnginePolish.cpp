#include "Engine.h"
#include <algorithm>
#include <cmath>

void Engine::ResetPolish() {
    const bool shakeEnabled=polish.shakeEnabled;
    polish=PolishState();
    polish.shakeEnabled=shakeEnabled;
    camera.SetShake(0.0f);
    player.ClearJumpBuffer();
    player.coyoteTimer=0.0f;
}

void Engine::UpdatePolish(double deltaTime,bool active) {
    const float dt=std::max(0.0f,static_cast<float>(deltaTime));
    polish.messageTimer=std::max(0.0f,polish.messageTimer-dt);
    polish.staminaPulse=std::max(0.0f,polish.staminaPulse-dt);
    polish.soulPulse=std::max(0.0f,polish.soulPulse-dt);
    if (!active) {
        player.moveLeft=false;
        player.moveRight=false;
        player.ClearJumpBuffer();
        player.coyoteTimer=0.0f;
        polish.shakeTimer=0.0f;
        camera.SetShake(0.0f);
        return;
    }
    polish.playerFlash=std::max(0.0f,polish.playerFlash-dt);
    polish.shakeTimer=std::max(0.0f,polish.shakeTimer-dt);
    const float envelope=polish.shakeTimer/0.16f;
    const float offset=polish.shakeEnabled
        ? std::sin(polish.shakeTimer*100.0f)*2.5f*envelope : 0.0f;
    camera.SetShake(offset);
}

void Engine::NotifyPlayerHit() {
    polish.playerFlash=0.12f;
    polish.shakeTimer=0.16f;
}

void Engine::ShowActionFeedback(const std::string& message,bool stamina,bool soul) {
    polish.message=message;
    polish.messageTimer=1.15f;
    if(stamina) polish.staminaPulse=0.45f;
    if(soul) polish.soulPulse=0.45f;
}
