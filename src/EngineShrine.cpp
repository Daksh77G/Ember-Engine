#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <iostream>

void Engine::TryOpenShrineMenu() {
    if (shrineState.menuOpen || !room.hasShrine || player.health <= 0 ||
        player.currentState != PlayerState::IDLE) return;
    const float distanceX = std::abs(
        player.x + Player::SIZE / 2.0f -
        (shrineHitbox.x + shrineHitbox.w / 2.0f));
    const float feetDistance = std::abs(
        player.y + Player::SIZE - (shrineHitbox.y + shrineHitbox.h));
    if (distanceX >= 110.0f || feetDistance >= 6.0f ||
        std::abs(player.velocityY) >= 40.0f) return;

    player.ClearJumpBuffer();
    player.coyoteTimer = 0.0f;
    shrineState.menuOpen = true;
    shrineState.selection = 0;
    shrineState.controlsOpen = false;
    shrineState.restX = player.x;
    shrineState.restY = player.y;
    shrineState.message.clear();
    shrineState.messageTimer = 0.0f;
    player.moveLeft = false;
    player.moveRight = false;
    player.velocityY = 0.0f;
    player.isAttackActive = false;
    hitEnemiesThisSwing.clear();
}

void Engine::HandleShrineMenuKey(SDL_Keycode key) {
    if (!shrineState.menuOpen || shrineState.resting) return;
    if (shrineState.controlsOpen) {
        if (key == SDLK_ESCAPE || key == SDLK_r || key == SDLK_RETURN || key == SDLK_KP_ENTER) shrineState.controlsOpen = false;
        return;
    }
    if (key == SDLK_ESCAPE || key == SDLK_r) {
        shrineState.menuOpen = false;
        player.moveLeft = false;
        player.moveRight = false;
        return;
    }
    if (key == SDLK_w || key == SDLK_UP) {
        shrineState.selection = (shrineState.selection + 4) % 5;
    } else if (key == SDLK_s || key == SDLK_DOWN) {
        shrineState.selection = (shrineState.selection + 1) % 5;
    } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
        if (shrineState.selection == 0) {
            shrineState.resting = true;
            shrineState.remaining = ShrineState::REST_DURATION;
            shrineState.message = "RESTING AT THE EMBER";
            shrineState.messageTimer = 0.0f;
        } else if (shrineState.selection == 1) {
            if (!progression.CanUpgrade()) {
                shrineState.message = "MAXIMUM HEALTH REACHED";
            } else if (!progression.BuyHealthUpgrade()) {
                shrineState.message = "NOT ENOUGH ASH";
            } else {
                player.maxHealth = Player::MAX_HEALTH + progression.healthUpgrades;
                player.health = std::min(player.maxHealth, player.health + 1);
                shrineState.message = SaveGame()
                    ? "MAX HEALTH INCREASED - SAVED" : "UPGRADED - SAVE FAILED";
            }
            shrineState.messageTimer = 2.5f;
        } else if (shrineState.selection == 2) {
            shrineState.message = SaveGame() ? "PROGRESS SAVED" : "SAVE FAILED";
            shrineState.messageTimer = 2.5f;
        } else if (shrineState.selection == 3) {
            shrineState.controlsOpen = true;
        } else {
            shrineState.menuOpen = false;
            player.moveLeft = false;
            player.moveRight = false;
        }
    }
}

bool Engine::UpdateShrineRest(double deltaTime) {
    const float dt = static_cast<float>(deltaTime);
    shrineState.noticeTimer = std::max(0.0f, shrineState.noticeTimer - dt);
    shrineState.messageTimer = std::max(0.0f, shrineState.messageTimer - dt);
    if (!shrineState.menuOpen) return false;

    player.x = shrineState.restX;
    player.y = shrineState.restY;
    player.velocityY = 0.0f;
    player.moveLeft = false;
    player.moveRight = false;
    player.currentState = PlayerState::IDLE;
    player.isAttackActive = false;
    player.stateTimer = 0.0f;
    player.healChannelTimer = 0.0f;
    player.isGrounded = true;

    if (shrineState.resting) {
        shrineState.remaining = std::max(0.0f, shrineState.remaining - dt);
        if (shrineState.remaining <= 0.0f) {
            shrineState.resting = false;
            shrineState.noticeTimer = 2.5f;
            shrineState.message = "RESTORED - CHECKPOINT SET";
            shrineState.messageTimer = 3.0f;
            player.health = player.maxHealth;
            player.stamina = Player::MAX_STAMINA;
            player.soulEnergy = Player::MAX_SOUL;
            shrineState.checkpointRoom = currentRoom;
            shrineState.checkpointX = shrineState.restX;
            shrineState.checkpointY = shrineState.restY;
            isShrineActivated = true;
            shrineState.message = SaveGame()
                ? "RESTORED - PROGRESS SAVED" : "RESTORED - SAVE FAILED";
            std::cout << "Rest complete. Session checkpoint set." << std::endl;
        }
    }
    return true;
}

void Engine::RespawnAtCheckpoint() {
    const bool hasCheckpoint = shrineState.checkpointRoom >= 0;
    const int targetRoom = hasCheckpoint ? shrineState.checkpointRoom : 0;
    if (!isPrisonDoorBroken) prisonDoorHP = 3;
    currentRoom = -1;
    LoadRoom(targetRoom);
    player.x = hasCheckpoint ? shrineState.checkpointX : 150.0f;
    player.y = hasCheckpoint ? shrineState.checkpointY : 400.0f;
    player.velocityY = 0.0f;
    player.health = player.maxHealth;
    player.stamina = Player::MAX_STAMINA;
    player.soulEnergy = 0.0f;
    player.currentState = PlayerState::IDLE;
    player.stateTimer = 0.0f;
    player.healChannelTimer = 0.0f;
    player.attackCooldownRemaining = 0.0f;
    player.attackCooldownDuration = 0.0f;
    player.isAttackActive = false;
    player.isGrounded = false;
    player.moveLeft = false;
    player.moveRight = false;
    camera.SnapTo(player.x, Player::SIZE, 1280, room.width);
    hasHitDoorThisSwing = false;
    hitEnemiesThisSwing.clear();
    playerHurtTimer = 1.0f;
    shrineState.menuOpen = false;
    shrineState.resting = false;
    shrineState.remaining = 0.0f;
    std::cout << "Respawned. Ash and upgrades retained for this session."
              << std::endl;
}






