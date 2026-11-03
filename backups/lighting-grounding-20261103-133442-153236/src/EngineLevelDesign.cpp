#include "Engine.h"
#include <algorithm>
#include <cmath>
#include <limits>

// LEVEL_DESIGN_V1: solids have side/ceiling collision; ledges remain one-way.
bool Engine::ResolvePlayerPlatforms(float previousX, float previousY) {
    const float epsilon = 0.5f;
    const float dx = player.x - previousX;
    player.x = std::clamp(player.x, 0.0f,
        static_cast<float>(std::max(0, room.width - Player::SIZE)));

    for (const SDL_Rect& solid : room.solids) {
        const bool verticalOverlap = previousY + Player::SIZE > solid.y + epsilon &&
                                     previousY < solid.y + solid.h - epsilon;
        if (!verticalOverlap) continue;
        if (dx > 0.0f && previousX + Player::SIZE <= solid.x + epsilon &&
            player.x + Player::SIZE > solid.x) {
            player.x = static_cast<float>(solid.x - Player::SIZE);
        } else if (dx < 0.0f && previousX >= solid.x + solid.w - epsilon &&
                   player.x < solid.x + solid.w) {
            player.x = static_cast<float>(solid.x + solid.w);
        }
    }
    player.x = std::clamp(player.x, 0.0f,
        static_cast<float>(std::max(0, room.width - Player::SIZE)));

    player.isGrounded = false;
    if (player.velocityY >= 0.0f) {
        float landingTop = std::numeric_limits<float>::max();
        for (const SDL_Rect& platform : room.platforms) {
            const bool horizontalOverlap = player.x + Player::SIZE > platform.x &&
                                           player.x < platform.x + platform.w;
            if (horizontalOverlap &&
                previousY + Player::SIZE <= platform.y + epsilon &&
                player.y + Player::SIZE >= platform.y - epsilon) {
                landingTop = std::min(landingTop, static_cast<float>(platform.y));
            }
        }
        if (landingTop != std::numeric_limits<float>::max()) {
            player.y = landingTop - Player::SIZE;
            player.velocityY = 0.0f;
            player.isGrounded = true;
        }
    } else {
        float ceilingBottom = -std::numeric_limits<float>::max();
        for (const SDL_Rect& solid : room.solids) {
            if (player.x + Player::SIZE > solid.x &&
                player.x < solid.x + solid.w &&
                previousY >= solid.y + solid.h - epsilon &&
                player.y <= solid.y + solid.h) {
                ceilingBottom = std::max(ceilingBottom,
                    static_cast<float>(solid.y + solid.h));
            }
        }
        if (ceilingBottom != -std::numeric_limits<float>::max()) {
            player.y = ceilingBottom;
            player.velocityY = 0.0f;
        }
    }

    // Resolve rare initial overlaps, for example after combat knockback.
    for (const SDL_Rect& solid : room.solids) {
        const float left = player.x + Player::SIZE - solid.x;
        const float right = solid.x + solid.w - player.x;
        const float top = player.y + Player::SIZE - solid.y;
        const float bottom = solid.y + solid.h - player.y;
        if (left <= epsilon || right <= epsilon || top <= epsilon || bottom <= epsilon) continue;
        const float smallest = std::min(std::min(left, right), std::min(top, bottom));
        if (smallest == top) {
            player.y = static_cast<float>(solid.y - Player::SIZE);
            player.velocityY = 0.0f;
            player.isGrounded = true;
        } else if (smallest == bottom) {
            player.y = static_cast<float>(solid.y + solid.h);
            player.velocityY = std::max(0.0f, player.velocityY);
        } else if (smallest == left) player.x = static_cast<float>(solid.x - Player::SIZE);
        else player.x = static_cast<float>(solid.x + solid.w);
    }

    if (player.y <= 900.0f) return false;
    --player.health;
    if (player.health <= 0) {
        RespawnAtCheckpoint();
        return true;
    }
    float bestScore = std::numeric_limits<float>::max();
    float safeX = 100.0f, safeY = 556.0f;
    bool found = false;
    for (const SDL_Rect& solid : room.solids) {
        if (solid.w < 128 || solid.h < 80 || solid.y < 100 || solid.y > 700) continue;
        const float candidateX = std::clamp(player.x,
            static_cast<float>(solid.x + 16),
            static_cast<float>(solid.x + solid.w - Player::SIZE - 16));
        float score = std::abs(candidateX - player.x) + std::abs(solid.y - 620) * 0.15f;
        for (const auto& enemy : enemyManager.GetEnemies()) {
            if (std::abs(enemy->GetX() - candidateX) < 180.0f &&
                std::abs(enemy->GetY() + enemy->GetHeight() - solid.y) < 90.0f) score += 300.0f;
        }
        if (score < bestScore) {
            bestScore = score;
            safeX = candidateX;
            safeY = static_cast<float>(solid.y - Player::SIZE);
            found = true;
        }
    }
    if (!found) {
        RespawnAtCheckpoint();
        return true;
    }
    player.x = safeX;
    player.y = safeY;
    player.velocityY = 0.0f;
    player.currentState = PlayerState::IDLE;
    player.isAttackActive = false;
    player.stateTimer = 0.0f;
    player.healChannelTimer = 0.0f;
    player.isGrounded = true;
    playerHurtTimer = 1.0f;
    hitEnemiesThisSwing.clear();
    camera.SnapTo(player.x, Player::SIZE, 1280, room.width);
    return true;
}

void Engine::RenderRoomDecor() {
    for (const AreaProp& prop : room.props) {
        SDL_Rect destination = prop.bounds;
        destination.x = static_cast<int>(destination.x - camera.GetX());
        if (destination.x + destination.w < 0 || destination.x > 1280) continue;
        SDL_Rect source = {0,0,0,0};
        if (prop.kind == "arch") source = {24,10,174,294};
        else if (prop.kind == "window") source = {542,14,90,288};
        else if (prop.kind == "pillar") source = {374,12,44,292};
        else if (prop.kind == "statue") source = {748,325,92,214};
        else if (prop.kind == "rubble") source = {747,560,185,130};
        else if (prop.kind == "banner") source = {728,14,47,194};
        else if (prop.kind == "lantern") source = {464,326,42,122};
        if (architectureTexture.IsLoaded() &&
            architectureTexture.GetWidth() == 936 && architectureTexture.GetHeight() == 700 &&
            source.w > 0) {
            architectureTexture.Render(renderer, destination, &source);
        }
    }
}
