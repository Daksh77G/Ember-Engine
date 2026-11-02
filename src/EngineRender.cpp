#include "Engine.h"
#include "GameObject.h"
#include <cstdlib>

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 12, 12, 16, 255); 
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 38, 45, 54, 255); 
    for (size_t pIndex = 0; pIndex < platforms.size(); ++pIndex) {
        SDL_Rect plat = platforms[pIndex];
        SDL_Rect renderRect = { (int)(plat.x - cameraX), plat.y, plat.w, plat.h };
        SDL_RenderFillRect(renderer, &renderRect);
    }

    for (size_t i = 0; i < gameObjects.size(); ++i) {
        GameObject* obj = gameObjects[i];
        float oX = obj->GetX() - cameraX;
        float oY = obj->GetY();
        SDL_Rect bodyRect = { (int)(oX), (int)(oY), obj->GetWidth(), obj->GetHeight() };
        SDL_SetRenderDrawColor(renderer, 100, 45, 45, 255); 
        SDL_RenderFillRect(renderer, &bodyRect);
        
        SDL_Rect hornL = { (int)(oX + 10), (int)(oY - 10), 10, 10 };
        SDL_Rect hornR = { (int)(oX + 40), (int)(oY - 10), 10, 10 };
        SDL_SetRenderDrawColor(renderer, 230, 126, 34, 255); 
        SDL_RenderFillRect(renderer, &hornL);
        SDL_RenderFillRect(renderer, &hornR);
    }

    for (auto& p : particles) {
        float origPX = p.x; p.x -= cameraX; p.Render(renderer); p.x = origPX; 
    }

    float pX = playerX - cameraX;
    float pY = playerY;
    
    SDL_Rect cloakRect = { (int)(pX + 8), (int)(pY + 20), 48, 44 };
    if (currentState == PlayerState::DODGING) SDL_SetRenderDrawColor(renderer, 41, 128, 185, 255); 
    else SDL_SetRenderDrawColor(renderer, 110, 115, 130, 255); 
    SDL_RenderFillRect(renderer, &cloakRect);

    int bobbingOffset = (moveLeft || moveRight) ? (animFrame % 2 * 3) : 0;
    SDL_Rect headRect = { (int)(pX + 6), (int)(pY - 4 + bobbingOffset), 52, 28 };
    SDL_SetRenderDrawColor(renderer, 240, 240, 245, 255); 
    SDL_RenderFillRect(renderer, &headRect);

    int eyeLookShift = (facingDirection == 1) ? 6 : -6;
    SDL_Rect eyeL = { (int)(pX + 16 + eyeLookShift), (int)(pY + 6 + bobbingOffset), 10, 14 };
    SDL_Rect eyeR = { (int)(pX + 36 + eyeLookShift), (int)(pY + 6 + bobbingOffset), 10, 14 };
    SDL_SetRenderDrawColor(renderer, 16, 16, 20, 255); 
    SDL_RenderFillRect(renderer, &eyeL);
    SDL_RenderFillRect(renderer, &eyeR);

    if (isAttackActive) {
        SDL_Rect renderAttackBox = { (int)((float)(attackHitbox.x) - cameraX), attackHitbox.y, attackHitbox.w, attackHitbox.h };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 220); 
        SDL_RenderFillRect(renderer, &renderAttackBox);
    }

    SDL_Rect staminaBg = { 20, 20, 200, 12 };
    SDL_Rect staminaFg = { 20, 20, (int)(200 * (stamina / MAX_STAMINA)), 12 };
    SDL_SetRenderDrawColor(renderer, 40, 40, 45, 255);
    SDL_RenderFillRect(renderer, &staminaBg);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); 
    SDL_RenderFillRect(renderer, &staminaFg);

    SDL_RenderPresent(renderer);
}
