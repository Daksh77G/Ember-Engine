#include "Player.h"
#include <algorithm>

// POLISH_A: actions share vertical physics; jump assistance never adds a midair jump.
void Player::UpdateMovement(double deltaTime) {
    const float dt = std::max(0.0f, static_cast<float>(deltaTime));
    attackCooldownRemaining = std::max(0.0f,attackCooldownRemaining-dt);
    if (isGrounded) coyoteTimer = COYOTE_TIME;
    else coyoteTimer = std::max(0.0f, coyoteTimer - dt);
    jumpBufferTimer = std::max(0.0f, jumpBufferTimer - dt);
    TryBufferedJump();

    if (currentState == PlayerState::IDLE) {
        if (moveLeft) x -= speed * dt;
        if (moveRight) x += speed * dt;
        stamina = std::min(MAX_STAMINA, stamina + STAMINA_REGEN_RATE * dt);
    } else if (currentState == PlayerState::DODGING) {
        x += rollDirX * speed * 2.5f * dt;
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            stateTimer = 0.0f;
            currentState = PlayerState::IDLE;
        }
    }

    // Falling, rising, and collision continue during attacks, dodges, and healing.
    velocityY += GRAVITY * dt;
    y += velocityY * dt;
}

void Player::Jump() {
    jumpBufferTimer = JUMP_BUFFER_TIME;
    TryBufferedJump();
}

bool Player::TryBufferedJump() {
    if (jumpBufferTimer <= 0.0f || currentState != PlayerState::IDLE ||
        (!isGrounded && coyoteTimer <= 0.0f)) return false;
    jumpBufferTimer = 0.0f;
    coyoteTimer = 0.0f;
    velocityY = JUMP_FORCE;
    isGrounded = false;
    return true;
}

void Player::StartDodge() {
    if (currentState == PlayerState::IDLE && stamina >= 30.0f) {
        stamina -= 30.0f;
        currentState = PlayerState::DODGING;
        stateTimer = 0.2f;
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
    const auto stats=GetWeaponCombatStats(equippedWeapon);
    if(currentState!=PlayerState::IDLE||attackCooldownRemaining>0.0001f||stamina<stats.staminaCost)return false;
    attackWeapon=equippedWeapon;stamina-=stats.staminaCost;
    currentState=PlayerState::ATTACKING;stateTimer=stats.attackDuration;isAttackActive=true;
    attackCooldownRemaining=stats.cooldown;attackCooldownDuration=stats.cooldown;
    UpdateAttack(0.0);return true;
}

void Player::UpdateAttack(double deltaTime) {
    stateTimer-=static_cast<float>(deltaTime);
    const auto stats=GetWeaponCombatStats(attackWeapon);
    attackHitbox={static_cast<int>(facingDirection==1?x+SIZE:x-stats.reach),
        static_cast<int>(y+8),stats.reach,48};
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
    // Vertical integration is owned by UpdateMovement().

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







