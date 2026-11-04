#ifndef PLAYER_H
#define PLAYER_H

#include <SDL2/SDL.h>
#include "Weapon.h"

enum class PlayerState {
    IDLE,
    DODGING,
    ATTACKING,
    HEALING
};

class Player {
public:
    static constexpr int SIZE = 64;
    static constexpr int MAX_HEALTH = 5;
    static constexpr float GRAVITY = 1800.0f;
    static constexpr float JUMP_FORCE = -750.0f;
    static constexpr float MAX_STAMINA = 100.0f;
    static constexpr float STAMINA_REGEN_RATE = 40.0f;
    static constexpr float MAX_SOUL = 100.0f;

    static constexpr float COYOTE_TIME = 0.08f;
    static constexpr float JUMP_BUFFER_TIME = 0.12f;
    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;

    WeaponId equippedWeapon = WeaponId::WORN_IRON_SWORD;
    WeaponId attackWeapon = WeaponId::WORN_IRON_SWORD;
    float attackCooldownRemaining = 0.0f;
    float attackCooldownDuration = 0.0f;
    int GetAttackDamage() const { return GetWeaponCombatStats(attackWeapon).damage; }
    float x;
    float y;
    float velocityY;
    float speed;

    bool isGrounded;
    bool moveLeft;
    bool moveRight;
    int facingDirection;

    PlayerState currentState;
    float stamina;
    float stateTimer;
    float rollDirX;

    SDL_Rect attackHitbox;
    bool isAttackActive;
    int animFrame;
    float animTimer;

    int health;
    int maxHealth = MAX_HEALTH;
    float soulEnergy;
    float healChannelTimer;

    Player()
        : x(150.0f), y(400.0f), velocityY(0.0f), speed(400.0f),
          isGrounded(false), moveLeft(false), moveRight(false),
          facingDirection(1), currentState(PlayerState::IDLE),
          stamina(100.0f), stateTimer(0.0f), rollDirX(0.0f),
          attackHitbox{0, 0, 0, 0}, isAttackActive(false),
          animFrame(0), animTimer(0.0f), health(5),
          soulEnergy(0.0f), healChannelTimer(0.0f) {}

    void UpdateMovement(double deltaTime);
    void UpdateAnimation(double deltaTime);
    void Jump();
    bool TryBufferedJump();
    void ClearJumpBuffer() { jumpBufferTimer = 0.0f; }
    void StartDodge();

    bool StartAttack();
    void UpdateAttack(double deltaTime);
    void FinishAttack();

    bool StartHealing();
    bool UpdateHealing(double deltaTime);
    void CancelHealing();
};

#endif







