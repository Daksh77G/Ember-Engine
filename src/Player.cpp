#include "Player.h"
#include <algorithm>

void Player::UpdateMovement(double deltaTime) {
    if (currentState == PlayerState::IDLE) {
        if (moveLeft) {
            x -= speed * deltaTime;
        }

        if (moveRight) {
            x += speed * deltaTime;
        }

        velocityY += GRAVITY * deltaTime;
        y += velocityY * deltaTime;

        stamina = std::min(
            MAX_STAMINA,
            stamina + STAMINA_REGEN_RATE * static_cast<float>(deltaTime)
        );
    }
    else if (currentState == PlayerState::DODGING) {
        x += rollDirX * (speed * 2.5f) * deltaTime;

        stateTimer -= static_cast<float>(deltaTime);

        if (stateTimer <= 0.0f) {
            currentState = PlayerState::IDLE;
        }
    }
}

void Player::Jump() {
    if (isGrounded && currentState == PlayerState::IDLE) {
        velocityY = JUMP_FORCE;
        isGrounded = false;
    }
}

void Player::StartDodge() {
    if (currentState == PlayerState::IDLE && stamina >= 30.0f) {
        stamina -= 30.0f;
        currentState = PlayerState::DODGING;
        stateTimer = 0.2f;
        velocityY = 0.0f;
        rollDirX = static_cast<float>(facingDirection);
    }
}

void Player::UpdateAnimation(double deltaTime) {
    animTimer += static_cast<float>(deltaTime);

    if (animTimer >= 0.15f) {
        animTimer = 0.0f;
        animFrame = (animFrame + 1) % 4;
    }
}

bool Player::StartAttack() {
    if (currentState != PlayerState::IDLE || stamina < 20.0f) {
        return false;
    }

    stamina -= 20.0f;
    currentState = PlayerState::ATTACKING;
    stateTimer = 0.15f;
    isAttackActive = true;

    return true;
}

void Player::UpdateAttack(double deltaTime) {
    stateTimer -= static_cast<float>(deltaTime);

    if (facingDirection == 1) {
        attackHitbox = {
            static_cast<int>(x + SIZE),
            static_cast<int>(y + 8),
            70,
            48
        };
    } else {
        attackHitbox = {
            static_cast<int>(x - 70),
            static_cast<int>(y + 8),
            70,
            48
        };
    }
}

void Player::FinishAttack() {
    if (stateTimer <= 0.0f) {
        currentState = PlayerState::IDLE;
        isAttackActive = false;
    }
}

bool Player::StartHealing() {
    if (currentState != PlayerState::IDLE ||
        soulEnergy < 33.0f ||
        health >= maxHealth ||
        !isGrounded) {
        return false;
    }

    currentState = PlayerState::HEALING;
    healChannelTimer = 0.8f;

    return true;
}

bool Player::UpdateHealing(double deltaTime) {
    velocityY += GRAVITY * deltaTime;
    y += velocityY * deltaTime;

    healChannelTimer -= static_cast<float>(deltaTime);

    if (healChannelTimer <= 0.0f) {
        soulEnergy -= 33.0f;
        health = std::min(maxHealth, health + 1);
        currentState = PlayerState::IDLE;

        return true;
    }

    return false;
}

void Player::CancelHealing() {
    if (currentState == PlayerState::HEALING) {
        currentState = PlayerState::IDLE;
    }
}


