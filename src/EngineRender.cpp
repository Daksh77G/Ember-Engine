#include "Engine.h"
#include "GameObject.h"
#include <cstdlib>

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 16, 16, 22, 255); 
    SDL_RenderClear(renderer);

    float parallaxOffsetX = cameraX * 0.3f;
    for (int i = 0; i < 15; ++i) {
        int pillarX = (i * 240) - (int)parallaxOffsetX;
        SDL_Rect pillarBody = { pillarX, 50, 45, 570 };
        SDL_SetRenderDrawColor(renderer, 22, 23, 30, 255); 
        SDL_RenderFillRect(renderer, &pillarBody);
        SDL_Rect pillarCap = { pillarX - 5, 50, 55, 15 };
        SDL_Rect pillarBase = { pillarX - 5, 605, 55, 15 };
        SDL_SetRenderDrawColor(renderer, 26, 28, 36, 255);
        SDL_RenderFillRect(renderer, &pillarCap);
        SDL_RenderFillRect(renderer, &pillarBase);
    }

    // =================================================================
    // NEW PROCEDURAL TUTORIAL ENGRAVING BOARDS
    // =================================================================
    if (currentRoom == 0) {
        int boardX = 250 - (int)cameraX;
        // Large background slate stone plate
        SDL_Rect boardPlate = { boardX, 220, 300, 200 };
        SDL_SetRenderDrawColor(renderer, 23, 24, 33, 255);
        SDL_RenderFillRect(renderer, &boardPlate);
        
        // Procedural key indicators detailing the controls list mapping
        SDL_Rect movingKeyBox = { boardX + 30, 250, 60, 30 }; // A/D Box
        SDL_Rect jumpingKeyBox = { boardX + 30, 300, 60, 30 }; // W Box
        SDL_Rect attackKeyBox = { boardX + 30, 350, 60, 30 }; // E Box
        SDL_Rect dashKeyBox = { boardX + 160, 250, 100, 30 }; // Shift Box
        SDL_Rect focusKeyBox = { boardX + 160, 300, 100, 30 }; // H Box
        
        SDL_SetRenderDrawColor(renderer, 44, 53, 64, 255); // Runic blue-grey bricks
        SDL_RenderFillRect(renderer, &movingKeyBox);
        SDL_RenderFillRect(renderer, &jumpingKeyBox);
        SDL_RenderFillRect(renderer, &attackKeyBox);
        SDL_SetRenderDrawColor(renderer, 52, 73, 94, 255); // Cool accent boxes
        SDL_RenderFillRect(renderer, &dashKeyBox);
        SDL_RenderFillRect(renderer, &focusKeyBox);

        // Drawing clean rune slots on top of keys to represent inscriptions
        SDL_SetRenderDrawColor(renderer, 76, 92, 107, 255);
        SDL_Rect markerA = { boardX+40, 262, 10, 4 }; SDL_Rect markerD = { boardX+70, 262, 10, 4 };
        SDL_Rect markerW = { boardX+55, 312, 10, 6 };
        SDL_Rect markerE = { boardX+55, 362, 12, 4 };
        SDL_Rect markerShift = { boardX+190, 262, 40, 4 };
        SDL_Rect markerH = { boardX+200, 312, 20, 6 };
        SDL_RenderFillRect(renderer, &markerA); SDL_RenderFillRect(renderer, &markerD);
        SDL_RenderFillRect(renderer, &markerW); SDL_RenderFillRect(renderer, &markerE);
        SDL_RenderFillRect(renderer, &markerShift); SDL_RenderFillRect(renderer, &markerH);
    }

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

    // Iron Gate Bars
    if (!isPrisonDoorBroken && currentRoom == 0) {
        SDL_Rect renderDoor = { (int)(prisonDoorRect.x - cameraX), prisonDoorRect.y, prisonDoorRect.w, prisonDoorRect.h };
        SDL_SetRenderDrawColor(renderer, 211, 84, 0, 255); 
        SDL_RenderFillRect(renderer, &renderDoor);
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

    for (auto& p : particles) {
        float origPX = p.x; p.x -= cameraX; p.Render(renderer); p.x = origPX; 
    }

    // Player Entity Layout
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

    if (!isPrisonDoorBroken && currentRoom == 0 && (playerX + PLAYER_SIZE >= prisonDoorRect.x - 20)) {
        SDL_Rect promptBg = { (int)(pX + 14), (int)(pY - 42), 36, 26 };
        SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); 
        SDL_RenderFillRect(renderer, &promptBg);
        
        SDL_Rect promptTextBar = { (int)(pX + 22), (int)(pY - 36), 18, 4 };
        SDL_Rect promptTextMid = { (int)(pX + 22), (int)(pY - 31), 14, 4 };
        SDL_Rect promptTextLow = { (int)(pX + 22), (int)(pY - 26), 18, 4 };
        SDL_Rect promptTextBack = { (int)(pX + 22), (int)(pY - 36), 4, 14 };
        SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); 
        SDL_RenderFillRect(renderer, &promptTextBar);
        SDL_RenderFillRect(renderer, &promptTextMid);
        SDL_RenderFillRect(renderer, &promptTextLow);
        SDL_RenderFillRect(renderer, &promptTextBack);
    }

    // HUD DESIGN
    SDL_Rect soulOrbBg = { 25, 25, 50, 50 };
    SDL_Rect soulFillRect = { 25, 25 + (int)(50 * (1.0f - (soulEnergy / MAX_SOUL))), 50, (int)(50 * (soulEnergy / MAX_SOUL)) };
    SDL_SetRenderDrawColor(renderer, 35, 36, 42, 255); 
    SDL_RenderFillRect(renderer, &soulOrbBg);
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); 
    SDL_RenderFillRect(renderer, &soulFillRect);

    for (int m = 0; m < playerHealth; ++m) {
        int mX = 95 + (m * 26);
        int mY = 32;
        SDL_Rect skullBase = { mX, mY, 18, 22 };
        SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); 
        SDL_RenderFillRect(renderer, &skullBase);
        SDL_Rect eyeNotchL = { mX + 3, mY + 6, 4, 6 };
        SDL_Rect eyeNotchR = { mX + 11, mY + 6, 4, 6 };
        SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); 
        SDL_RenderFillRect(renderer, &eyeNotchL);
        SDL_RenderFillRect(renderer, &eyeNotchR);
    }

    SDL_Rect staminaBg = { 25, 85, 200, 10 };
    SDL_Rect staminaFg = { 25, 85, (int)(200 * (stamina / MAX_STAMINA)), 10 };
    SDL_SetRenderDrawColor(renderer, 44, 62, 80, 255);
    SDL_RenderFillRect(renderer, &staminaBg);
    SDL_SetRenderDrawColor(renderer, 46, 204, 113, 255); 
    SDL_RenderFillRect(renderer, &staminaFg);

    // Render tutorial keys over HUD if standing stationary in room 0
    SDL_Rect tutorialOverlayCard = { 20, 110, 160, 90 };
    SDL_SetRenderDrawColor(renderer, 20, 20, 26, 180);
    SDL_RenderFillRect(renderer, &tutorialOverlayCard);

    SDL_RenderPresent(renderer);
}
