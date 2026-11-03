#include "Engine.h"
#include "GameObject.h"
#include "Font.h"
#include <cmath>

void DrawPixelString(SDL_Renderer* ren, const char* text, int x, int y, int size) {
    int spacing = size + 6;
    for (int i = 0; text[i] != '\0'; ++i) {
        if (text[i] != ' ') {
            DrawPixelChar(ren, text[i], x + (i * spacing), y, size);
        }
    }
}

void Engine::Render() {
    SDL_SetRenderDrawColor(renderer, 16, 16, 22, 255); 
    SDL_RenderClear(renderer);

    float parallaxOffsetX = cameraX * 0.3f;
    for (int i = 0; i < 15; ++i) {
        int pX = (i * 240) - (int)parallaxOffsetX;
        SDL_Rect body = { pX, 50, 45, 570 }, cap = { pX - 5, 50, 55, 15 }, bse = { pX - 5, 605, 55, 15 };
        SDL_SetRenderDrawColor(renderer, 22, 23, 30, 255); SDL_RenderFillRect(renderer, &body);
        SDL_SetRenderDrawColor(renderer, 26, 28, 36, 255); SDL_RenderFillRect(renderer, &cap); SDL_RenderFillRect(renderer, &bse);
    }

    if (currentRoom == 0) {
        int bX = 220 - (int)cameraX;
        SDL_Rect plate = { bX, 180, 400, 240 }, trim = { bX, 180, 400, 4 };
        SDL_SetRenderDrawColor(renderer, 28, 30, 40, 255); SDL_RenderFillRect(renderer, &plate);
        SDL_SetRenderDrawColor(renderer, 52, 73, 94, 255); SDL_RenderFillRect(renderer, &trim);
        DrawPixelString(renderer, "A-D MOVE", bX + 30, 205, 12);
        DrawPixelString(renderer, "W JUMP", bX + 30, 245, 12);
        DrawPixelString(renderer, "E ATTACK", bX + 30, 285, 12);
        DrawPixelString(renderer, "SHIFT DASH", bX + 30, 325, 12);
        DrawPixelString(renderer, "H HEAL", bX + 30, 365, 12);
    }

    // Platforms
    SDL_SetRenderDrawColor(renderer, 36, 43, 54, 255); 
    for (size_t i = 0; i < platforms.size(); ++i) {
        SDL_Rect r = { (int)(platforms[i].x - cameraX), platforms[i].y, platforms[i].w, platforms[i].h }, t = { (int)(platforms[i].x - cameraX), platforms[i].y, platforms[i].w, 4 };
        SDL_SetRenderDrawColor(renderer, 36, 43, 54, 255); SDL_RenderFillRect(renderer, &r);
        SDL_SetRenderDrawColor(renderer, 65, 78, 96, 255); SDL_RenderFillRect(renderer, &t);
    }

    // Iron Gate Bars (Cell Door in the middle)
    if (!isPrisonDoorBroken && currentRoom == 0) {
        SDL_Rect renderDoor = { (int)(prisonDoorRect.x - cameraX), prisonDoorRect.y, prisonDoorRect.w, prisonDoorRect.h };
        SDL_SetRenderDrawColor(renderer, 211, 84, 0, 255); 
        SDL_RenderFillRect(renderer, &renderDoor);

        SDL_SetRenderDrawColor(renderer, 192, 57, 43, 255); 
        if (prisonDoorHP <= 2) {
            SDL_Rect crack1 = { (int)(prisonDoorRect.x - cameraX), prisonDoorRect.y + 40, prisonDoorRect.w, 8 };
            SDL_RenderFillRect(renderer, &crack1);
        }
        if (prisonDoorHP <= 1) {
            SDL_Rect crack2 = { (int)(prisonDoorRect.x - cameraX), prisonDoorRect.y + 120, prisonDoorRect.w, 8 };
            SDL_RenderFillRect(renderer, &crack2);
        }
    }

    // THE CLEAN DIRECT PORTAL SYSTEM (Pure, luminous bone white with stone arch lintels)
    for (size_t dIndex = 0; dIndex < doors.size(); ++dIndex) {
        Door door = doors[dIndex];
        int dX = (int)(door.hitbox.x - cameraX);
        int dY = door.hitbox.y;
        
        SDL_Rect doorRect = { dX, dY, door.hitbox.w, door.hitbox.h };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255); 
        SDL_RenderFillRect(renderer, &doorRect);

        SDL_Rect lintel = { dX - 4, dY - 8, door.hitbox.w + 8, 8 };
        SDL_SetRenderDrawColor(renderer, 76, 92, 107, 255);
        SDL_RenderFillRect(renderer, &lintel);
    }

    // Enemies
    for (size_t i = 0; i < gameObjects.size(); ++i) {
        float oX = gameObjects[i]->GetX() - cameraX, oY = gameObjects[i]->GetY();
        SDL_Rect b = { (int)oX, (int)oY, gameObjects[i]->GetWidth(), gameObjects[i]->GetHeight() }, eL = { (int)oX + 12, (int)oY + 16, 10, 10 }, eR = { (int)oX + 38, (int)oY + 16, 10, 10 };
        SDL_SetRenderDrawColor(renderer, 52, 55, 64, 255); SDL_RenderFillRect(renderer, &b);
        SDL_SetRenderDrawColor(renderer, 230, 126, 34, 255); SDL_RenderFillRect(renderer, &eL); SDL_RenderFillRect(renderer, &eR);
    }

    for (auto& p : particles) { float origPX = p.x; p.x -= cameraX; p.Render(renderer); p.x = origPX; }

    float plX = playerX - cameraX, plY = playerY;
    SDL_Rect cloak = { (int)plX + 8, (int)plY + 20, 48, 44 };
    if (currentState == PlayerState::DODGING) SDL_SetRenderDrawColor(renderer, 41, 128, 185, 180); 
    else if (currentState == PlayerState::HEALING) SDL_SetRenderDrawColor(renderer, 240, 240, 245, 220); 
    else SDL_SetRenderDrawColor(renderer, 108, 113, 125, 255);
    SDL_RenderFillRect(renderer, &cloak);

    int bOffset = (moveLeft || moveRight && currentState == PlayerState::IDLE) ? (animFrame % 2 * 3) : 0;
    SDL_Rect head = { (int)plX + 6, (int)plY - 4 + bOffset, 52, 28 }, eL = { (int)plX + 16 + ((facingDirection==1)?6:-6), (int)plY + 6 + bOffset, 10, 14 }, eR = { (int)plX + 36 + ((facingDirection==1)?6:-6), (int)plY + 6 + bOffset, 10, 14 };
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); SDL_RenderFillRect(renderer, &head);
    SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); SDL_RenderFillRect(renderer, &eL); SDL_RenderFillRect(renderer, &eR);

    if (isAttackActive) {
        SDL_Rect r = { (int)((float)attackHitbox.x - cameraX), attackHitbox.y, attackHitbox.w, attackHitbox.h };
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 220); SDL_RenderFillRect(renderer, &r);
    }

    if (!isPrisonDoorBroken && currentRoom == 0 && (playerX + PLAYER_SIZE >= prisonDoorRect.x - 20)) {
        SDL_Rect b = { (int)plX + 14, (int)plY - 42, 36, 26 }, t1 = { (int)plX + 22, (int)plY - 36, 18, 4 }, t2 = { (int)plX + 22, (int)plY - 31, 14, 4 }, t3 = { (int)plX + 22, (int)plY - 26, 18, 4 }, t4 = { (int)plX + 22, (int)plY - 36, 4, 14 };
        SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); SDL_RenderFillRect(renderer, &b);
        SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); SDL_RenderFillRect(renderer, &t1); SDL_RenderFillRect(renderer, &t2); SDL_RenderFillRect(renderer, &t3); SDL_RenderFillRect(renderer, &t4);
    }
    
    this->RenderHUD();
}
