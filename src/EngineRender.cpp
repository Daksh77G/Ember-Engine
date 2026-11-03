#include "Engine.h"
#include "GameObject.h"
#include <cstdlib>

void Engine::Render() {
    // 1. ATMOSPHERIC BASE CANVAS: Deep, moody dungeon indigo-charcoal
    SDL_SetRenderDrawColor(renderer, 16, 16, 22, 255); 
    SDL_RenderClear(renderer);

    // =================================================================
    // NEW PROCEDURAL PARALLAX BACKDROP LAYER
    // =================================================================
    // Multiplied by 0.3f so it moves much slower, faking deep 3D distance!
    float parallaxOffsetX = cameraX * 0.3f;

    // Draw Ancient Background Pillars spread across the 3200px map span
    for (int i = 0; i < 15; ++i) {
        int pillarX = (i * 240) - (int)parallaxOffsetX;
        
        // Massive shadowy backdrop arches
        SDL_Rect pillarBody = { pillarX, 50, 45, 570 };
        SDL_SetRenderDrawColor(renderer, 22, 23, 30, 255); // Darker brick silhouette
        SDL_RenderFillRect(renderer, &pillarBody);

        // Subtle structural trims on the pillars for depth
        SDL_Rect pillarCap = { pillarX - 5, 50, 55, 15 };
        SDL_Rect pillarBase = { pillarX - 5, 605, 55, 15 };
        SDL_SetRenderDrawColor(renderer, 26, 28, 36, 255);
        SDL_RenderFillRect(renderer, &pillarCap);
        SDL_RenderFillRect(renderer, &pillarBase);
    }

    // Draw Far-Distant Ruined Wall Brick Details
    SDL_SetRenderDrawColor(renderer, 20, 21, 28, 255);
    for (int b = 0; b < 20; ++b) {
        int brickX = ((b * 160) + 40) - (int)parallaxOffsetX;
        SDL_Rect farBrick1 = { brickX, 200, 30, 10 };
        SDL_Rect farBrick2 = { brickX + 70, 420, 40, 12 };
        SDL_RenderFillRect(renderer, &farBrick1);
        SDL_RenderFillRect(renderer, &farBrick2);
    }

    // =================================================================
    // FOREGROUND ENVIRONMENT LAYER (Moves at standard 1.0f speed)
    // =================================================================
    // Platforms
    SDL_SetRenderDrawColor(renderer, 36, 43, 54, 255); 
    for (size_t pIndex = 0; pIndex < platforms.size(); ++pIndex) {
        SDL_Rect plat = platforms[pIndex];
        SDL_Rect renderRect = { (int)(plat.x - cameraX), plat.y, plat.w, plat.h };
        SDL_RenderFillRect(renderer, &renderRect);
        
        SDL_Rect trimRect = { (int)(plat.x - cameraX), plat.y, plat.w, 4 };
        SDL_SetRenderDrawColor(renderer, 65, 78, 96, 255); 
        SDL_RenderFillRect(renderer, &trimRect);
    }

    // Doors
    for (size_t dIndex = 0; dIndex < doors.size(); ++dIndex) {
        Door door = doors[dIndex];
        SDL_Rect doorRect = { (int)(door.hitbox.x - cameraX), door.hitbox.y, door.hitbox.w, door.hitbox.h };
        SDL_SetRenderDrawColor(renderer, 52, 152, 219, 80); 
        SDL_RenderFillRect(renderer, &doorRect);
    }

    // Enemies
    for (size_t i = 0; i < gameObjects.size(); ++i) {
        GameObject* obj = gameObjects[i];
        float oX = obj->GetX() - cameraX;
        float oY = obj->GetY();
        SDL_Rect bodyRect = { (int)(oX), (int)(oY), obj->GetWidth(), obj->GetHeight() };
        SDL_SetRenderDrawColor(renderer, 52, 55, 64, 255); 
        SDL_RenderFillRect(renderer, &bodyRect);
        
        SDL_Rect eyeL = { (int)(oX + 12), (int)(oY + 16), 10, 10 };
        SDL_Rect eyeR = { (int)(oX + 38), (int)(oY + 16), 10, 10 };
        SDL_SetRenderDrawColor(renderer, 230, 126, 34, 255); 
        SDL_RenderFillRect(renderer, &eyeL);
        SDL_RenderFillRect(renderer, &eyeR);
    }

    // Particles
    for (auto& p : particles) {
        float origPX = p.x; p.x -= cameraX; p.Render(renderer); p.x = origPX; 
    }

    // Player Entity Design Layout
    float pX = playerX - cameraX;
    float pY = playerY;
    
    SDL_Rect cloakRect = { (int)(pX + 8), (int)(pY + 20), 48, 44 };
    if (currentState == PlayerState::DODGING) SDL_SetRenderDrawColor(renderer, 41, 128, 185, 180); 
    else if (currentState == PlayerState::HEALING) SDL_SetRenderDrawColor(renderer, 240, 240, 245, 220); 
    else SDL_SetRenderDrawColor(renderer, 108, 113, 125, 255); 
    SDL_RenderFillRect(renderer, &cloakRect);

    int bobbingOffset = (moveLeft || moveRight && currentState == PlayerState::IDLE) ? (animFrame % 2 * 3) : 0;
    SDL_Rect headRect = { (int)(pX + 6), (int)(pY - 4 + bobbingOffset), 52, 28 };
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); 
    SDL_RenderFillRect(renderer, &headRect);

    int eyeLookShift = (facingDirection == 1) ? 6 : -6;
    SDL_Rect pEyeL = { (int)(pX + 16 + eyeLookShift), (int)(pY + 6 + bobbingOffset), 10, 14 };
    SDL_Rect pEyeR = { (int)(pX + 36 + eyeLookShift), (int)(pY + 6 + bobbingOffset), 10, 14 };
    SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); 
    SDL_RenderFillRect(renderer, &pEyeL);
    SDL_RenderFillRect(renderer, &pEyeR);

    if (isAttackActive) {
        SDL_Rect renderAttackBox = { (int)((float)(attackHitbox.x) - cameraX), attackHitbox.y, attackHitbox.w, attackHitbox.h };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 220); 
        SDL_RenderFillRect(renderer, &renderAttackBox);
    }

    // HUD DESIGN
    // 1. Soul Orb
    SDL_Rect soulOrbBg = { 25, 25, 50, 50 };
    SDL_Rect soulFillRect = { 25, 25 + (int)(50 * (1.0f - (soulEnergy / MAX_SOUL))), 50, (int)(50 * (soulEnergy / MAX_SOUL)) };
    SDL_SetRenderDrawColor(renderer, 35, 36, 42, 255); 
    SDL_RenderFillRect(renderer, &soulOrbBg);
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); 
    SDL_RenderFillRect(renderer, &soulFillRect);

    // 2. Health Masks Loop
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); 
    for (int m = 0; m < playerHealth; ++m) {
        int mX = 95 + (m * 26);
        int mY = 32;
        SDL_Rect skullBase = { mX, mY, 18, 22 };
        SDL_RenderFillRect(renderer, &skullBase);
        SDL_Rect eyeNotchL = { mX + 3, mY + 6, 4, 6 };
        SDL_Rect eyeNotchR = { mX + 11, mY + 6, 4, 6 };
        SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); 
        SDL_RenderFillRect(renderer, &eyeNotchL);
        SDL_RenderFillRect(renderer, &eyeNotchR);
    }

    // 3. Stamina Bar
    SDL_Rect staminaBg = { 25, 85, 200, 10 };
    SDL_Rect staminaFg = { 25, 85, (int)(200 * (stamina / MAX_STAMINA)), 10 };
    SDL_SetRenderDrawColor(renderer, 44, 62, 80, 255);
    SDL_RenderFillRect(renderer, &staminaBg);
    SDL_SetRenderDrawColor(renderer, 46, 204, 113, 255); 
    SDL_RenderFillRect(renderer, &staminaFg);

    SDL_RenderPresent(renderer);
}
