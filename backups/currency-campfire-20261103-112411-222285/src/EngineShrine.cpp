#include "Engine.h"
#include <cmath>
#include <iostream>

bool Engine::UpdateShrineRest(double deltaTime) {
    const float dt = static_cast<float>(deltaTime);

    if (shrineState.noticeTimer > 0.0f) {
        shrineState.noticeTimer -= dt;
    }

    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    const bool keyDown = keys[SDL_SCANCODE_R] != 0;
    const bool pressed = keyDown && !shrineState.keyWasDown;
    shrineState.keyWasDown = keyDown;

    if (!shrineState.resting && pressed && room.hasShrine) {
        const float distanceX = std::abs(
            player.x + Player::SIZE / 2.0f -
            (shrineHitbox.x + shrineHitbox.w / 2.0f)
        );
        const float feetDistance = std::abs(
            player.y + Player::SIZE -
            (shrineHitbox.y + shrineHitbox.h)
        );

        if (distanceX < 110.0f &&
            feetDistance < 6.0f &&
            std::abs(player.velocityY) < 40.0f &&
            player.currentState == PlayerState::IDLE) {
            shrineState.resting = true;
            shrineState.remaining = ShrineState::REST_DURATION;
            shrineState.restX = player.x;
            shrineState.restY = player.y;
            player.isAttackActive = false;
            player.velocityY = 0.0f;

            std::cout << "Resting at the shrine..." << std::endl;
        }
    }

    if (!shrineState.resting) return false;

    player.x = shrineState.restX;
    player.y = shrineState.restY;
    player.velocityY = 0.0f;
    player.currentState = PlayerState::IDLE;
    player.isAttackActive = false;
    player.stateTimer = 0.0f;
    player.healChannelTimer = 0.0f;
    player.isGrounded = true;

    shrineState.remaining -= dt;

    if (shrineState.remaining <= 0.0f) {
        shrineState.remaining = 0.0f;
        shrineState.resting = false;
        shrineState.noticeTimer = 2.5f;

        player.health = Player::MAX_HEALTH;
        player.stamina = Player::MAX_STAMINA;
        player.soulEnergy = Player::MAX_SOUL;

        shrineState.checkpointRoom = currentRoom;
        shrineState.checkpointX = shrineState.restX;
        shrineState.checkpointY = shrineState.restY;
        isShrineActivated = true;

        std::cout << "Rest complete: restored health, stamina, and soul. "
                     "Session checkpoint set." << std::endl;
    }

    return true;
}

void Engine::RespawnAtCheckpoint() {
    const bool hasCheckpoint = shrineState.checkpointRoom >= 0;
    const int targetRoom =
        hasCheckpoint ? shrineState.checkpointRoom : 0;

    if (!hasCheckpoint) {
        isPrisonDoorBroken = false;
        prisonDoorHP = 3;
    }

    currentRoom = -1;
    LoadRoom(targetRoom);

    player.x = hasCheckpoint ? shrineState.checkpointX : 150.0f;
    player.y = hasCheckpoint ? shrineState.checkpointY : 400.0f;
    player.velocityY = 0.0f;
    player.health = Player::MAX_HEALTH;
    player.stamina = Player::MAX_STAMINA;
    player.soulEnergy = 0.0f;
    player.currentState = PlayerState::IDLE;
    player.stateTimer = 0.0f;
    player.healChannelTimer = 0.0f;
    player.isAttackActive = false;
    player.isGrounded = false;
    camera.SnapTo(player.x, Player::SIZE, 1280, room.width);

    hasHitDoorThisSwing = false;
    shrineState.resting = false;
    shrineState.remaining = 0.0f;

    std::cout << "Respawned at "
              << (hasCheckpoint ? "shrine checkpoint." : "Ashen Keep.")
              << std::endl;
}
