#include "Engine.h"
#include "GameObject.h"
#include <cstdlib>

void Engine::Render() {
    // Atmospheric dark cave colors (Deep charcoal indigo)
    SDL_SetRenderDrawColor(renderer, 24, 25, 34, 255); 
    SDL_RenderClear(renderer);

    // Drawing beautifully textured-looking slate blocks
    for (size_t pIndex = 0; pIndex < platforms.size(); ++pIndex) {
        SDL_Rect plat = platforms[pIndex];
        SDL_Rect renderRect = { (int)(plat.x - cameraX), plat.y, plat.w, plat.h };
        SDL_SetRenderDrawColor(renderer, 44, 53, 64, 255); // Inner ancient stone color
        SDL_RenderFillRect(renderer, &renderRect);
        
        SDL_Rect trimRect = { (int)(plat.x - cameraX), plat.y, plat.w, 4 };
        SDL_SetRenderDrawColor(renderer, 76, 92, 107, 255); // Top highlights border
        SDL_RenderFillRect(renderer, &trimRect);
    }

    // Portals/Doors (Moody deep violet mist)
    for (size_t dIndex = 0; dIndex < doors.size(); ++dIndex) {
        Door door = doors[dIndex];
        SDL_Rect doorRect = { (int)(door.hitbox.x - cameraX), door.hitbox.y, door.hitbox.w, door.hitbox.h };
        SDL_SetRenderDrawColor(renderer, 142, 68, 173, 100); 
        SDL_RenderFillRect(renderer, &doorRect);
    }

    // Enemies (Rendered with glowing amber eyes)
    for (size_t i = 0; i < gameObjects.size(); ++i) {
        GameObject* obj = gameObjects[i];
        float oX = obj->GetX() - cameraX;
        float oY = obj->GetY();
        SDL_Rect bodyRect = { (int)(oX), (int)(oY), obj->GetWidth(), obj->GetHeight() };
        SDL_SetRenderDrawColor(renderer, 58, 62, 69, 255); // Infected bug chitin armor shell
        SDL_RenderFillRect(renderer, &bodyRect);
        
        SDL_Rect eyeL = { (int)(oX + 12), (int)(oY + 16), 10, 10 };
        SDL_Rect eyeR = { (int)(oX + 38), (int)(oY + 16), 10, 10 };
        SDL_SetRenderDrawColor(renderer, 243, 156, 18, 255); // Radiance orange eyes
        SDL_RenderFillRect(renderer, &eyeL);
        SDL_RenderFillRect(renderer, &eyeR);
    }

    for (auto& p : particles) {
        float origPX = p.x; p.x -= cameraX; p.Render(renderer); p.x = origPX; 
    }

    // Hollow Knight Character Rendering Pipeline
    float pX = playerX - cameraX;
    float pY = playerY;
    
    SDL_Rect cloakRect = { (int)(pX + 8), (int)(pY + 20), 48, 44 };
    if (currentState == PlayerState::DODGING) SDL_SetRenderDrawColor(renderer, 41, 128, 185, 200); 
    else SDL_SetRenderDrawColor(renderer, 127, 140, 141, 255); // Fine ash grey cloak
    SDL_RenderFillRect(renderer, &cloakRect);

    int bobbingOffset = (moveLeft || moveRight) ? (animFrame % 2 * 3) : 0;
    SDL_Rect headRect = { (int)(pX + 6), (int)(pY - 4 + bobbingOffset), 52, 28 };
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); // Pale white vessel mask
    SDL_RenderFillRect(renderer, &headRect);

    int eyeLookShift = (facingDirection == 1) ? 6 : -6;
    SDL_Rect pEyeL = { (int)(pX + 16 + eyeLookShift), (int)(pY + 6 + bobbingOffset), 10, 14 };
    SDL_Rect pEyeR = { (int)(pX + 36 + eyeLookShift), (int)(pY + 6 + bobbingOffset), 10, 14 };
    SDL_SetRenderDrawColor(renderer, 24, 25, 34, 255); // Void pitch black eyes
    SDL_RenderFillRect(renderer, &pEyeL);
    SDL_RenderFillRect(renderer, &pEyeR);

    // 4. DRAW THE SWORD SLASH WEAPON OVERLAY
    if (isAttackActive) {
        SDL_Rect renderAttackBox = { (int)((float)(attackHitbox.x) - cameraX), attackHitbox.y, attackHitbox.w, attackHitbox.h };
        
        if (swordSlashTexture) {
            // HIGH PERFORMANCE TEXTURE DRAW: Flip the sprite arc mirrors relative to moving inputs
            SDL_RendererFlip flip = (facingDirection == -1) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(renderer, swordSlashTexture, nullptr, &renderAttackBox, 0.0, nullptr, flip);
        } else {
            // Elegant white sword blur trail fallback
            SDL_SetRenderDrawColor(renderer, 255, 255, 255, 220); 
            SDL_RenderFillRect(renderer, &renderAttackBox);
        }
    }

    // HUD Design Layering
    SDL_Rect staminaBg = { 25, 25, 200, 14 };
    SDL_Rect staminaFg = { 25, 25, (int)(200 * (stamina / MAX_STAMINA)), 14 };
    SDL_SetRenderDrawColor(renderer, 44, 62, 80, 255);
    SDL_RenderFillRect(renderer, &staminaBg);
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); // Pure white soul vessel meter
    SDL_RenderFillRect(renderer, &staminaFg);

    SDL_RenderPresent(renderer);
}
