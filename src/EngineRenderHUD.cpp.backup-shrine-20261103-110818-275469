#include "Engine.h"
#include "Font.h"
#include <cmath>

void DrawPixelString(SDL_Renderer* ren, const char* text, int x, int y, int size);

void Engine::RenderHUD() {
    // 1. ANCIENT MYTHIC CHECKPOINT REST SYSTEM
    if (currentRoom == 2) {
        int sX = (int)(shrineHitbox.x - camera.GetX());
        int sY = shrineHitbox.y;
        
        SDL_Rect altarBase = { sX - 10, sY + 40, 60, 60 };
        SDL_SetRenderDrawColor(renderer, 44, 62, 80, 255);
        SDL_RenderFillRect(renderer, &altarBase);

        Uint8 glowValue = static_cast<Uint8>(180 + sin(shrineGlowTimer) * 75);
        SDL_Rect flameCore = { sX, sY + 6, 40, 34 };
        
        if (isShrineActivated) {
            SDL_SetRenderDrawColor(renderer, 241, 196, 15, glowValue); 
            DrawPixelString(renderer, "SHRINE AWAKENED", sX - 55, sY - 40, 10);
        } else {
            SDL_SetRenderDrawColor(renderer, 230, 126, 34, glowValue); 
            DrawPixelString(renderer, "COMMUNE WITH ALTAR", sX - 65, sY - 40, 10);
        }
        SDL_RenderFillRect(renderer, &flameCore);
    }

    if (currentRoom == 1) {
        DrawPixelString(renderer, "E TO SLASH INFECTED CRAWLERS", 440, 650, 10);
    }

    // =================================================================
    // FIXED CHRONO SYNCHRONIZED TITLE FADING OVERLAYS
    // =================================================================
    if (areaTitleCardTimer > 0.0f) {
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        
        Uint8 alphaText = 255;
        if (areaTitleCardTimer < 1.0f) {
            alphaText = static_cast<Uint8>(areaTitleCardTimer * 255.0f);
        }

        // FIX: The dark banner backing mask now scales its opacity perfectly along with the text!
        SDL_Rect cinBar = { 0, 300, 1280, 60 };
        SDL_SetRenderDrawColor(renderer, 10, 10, 14, static_cast<Uint8>(alphaText * 0.75f));
        SDL_RenderFillRect(renderer, &cinBar);

        SDL_SetRenderDrawColor(renderer, 236, 240, 241, alphaText);
        DrawPixelString(renderer, currentAreaName, 460, 318, 14);

        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
    }

    // 3. HUD METERS
    SDL_Rect sOrb = { 25, 25, 50, 50 }, sFill = { 25, 25 + (int)(50 * (1.0f - (player.soulEnergy / Player::MAX_SOUL))), 50, (int)(50 * (player.soulEnergy / Player::MAX_SOUL)) };
    SDL_SetRenderDrawColor(renderer, 35, 36, 42, 255); SDL_RenderFillRect(renderer, &sOrb);
    SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); SDL_RenderFillRect(renderer, &sFill);

    for (int m = 0; m < player.health; ++m) {
        int mX = 95 + (m * 26), mY = 32;
        SDL_Rect sB = { mX, mY, 18, 22 }, nL = { mX + 3, mY + 6, 4, 6 }, nR = { mX + 11, mY + 6, 4, 6 };
        SDL_SetRenderDrawColor(renderer, 236, 240, 241, 255); SDL_RenderFillRect(renderer, &sB);
        SDL_SetRenderDrawColor(renderer, 14, 15, 22, 255); SDL_RenderFillRect(renderer, &nL); SDL_RenderFillRect(renderer, &nR);
    }

    SDL_Rect stB = { 25, 85, 200, 10 }, stF = { 25, 85, (int)(200 * (player.stamina / Player::MAX_STAMINA)), 10 };
    SDL_SetRenderDrawColor(renderer, 44, 62, 80, 255); SDL_RenderFillRect(renderer, &stB);
    SDL_SetRenderDrawColor(renderer, 46, 204, 113, 255); SDL_RenderFillRect(renderer, &stF);

    SDL_RenderPresent(renderer);
}
