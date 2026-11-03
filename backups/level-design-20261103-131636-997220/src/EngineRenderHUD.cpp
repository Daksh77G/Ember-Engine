#include "Engine.h"
#include "Font.h"
#include <cmath>
#include <string>

void DrawPixelString(SDL_Renderer* ren, const char* text, int x, int y, int size);

void Engine::RenderHUD() {
    // 1. ANCIENT MYTHIC CHECKPOINT REST SYSTEM
    if (room.hasShrine) {
        const int sX =
            static_cast<int>(shrineHitbox.x - camera.GetX());
        const int sY = shrineHitbox.y;

        SDL_Rect altarBase = {sX - 10, sY + 40, 60, 60};
        SDL_SetRenderDrawColor(renderer, 62, 51, 77, 255);
        SDL_RenderFillRect(renderer, &altarBase);

        SDL_Rect altarTrim = {sX - 14, sY + 40, 68, 6};
        SDL_SetRenderDrawColor(renderer, 111, 87, 130, 255);
        SDL_RenderFillRect(renderer, &altarTrim);

        SDL_Rect flameCore = {sX + 7, sY + 9, 26, 31};
        const Uint8 green =
            static_cast<Uint8>(165 + std::sin(shrineGlowTimer) * 25);
        SDL_SetRenderDrawColor(renderer, 255, green, 61, 255);
        SDL_RenderFillRect(renderer, &flameCore);

        const float distanceX = std::abs(
            player.x + Player::SIZE / 2.0f -
            (shrineHitbox.x + shrineHitbox.w / 2.0f)
        );
        const float feetDistance = std::abs(
            player.y + Player::SIZE -
            (shrineHitbox.y + shrineHitbox.h)
        );

        if (shrineState.resting) {
            DrawPixelString(renderer, "RESTING", sX - 40, sY - 55, 10);

            SDL_Rect back = {sX - 40, sY - 28, 120, 6};
            const float progress =
                1.0f - shrineState.remaining / ShrineState::REST_DURATION;
            SDL_Rect fill = {
                sX - 40, sY - 28,
                static_cast<int>(120.0f * progress), 6
            };

            SDL_SetRenderDrawColor(renderer, 48, 40, 59, 255);
            SDL_RenderFillRect(renderer, &back);
            SDL_SetRenderDrawColor(renderer, 244, 181, 91, 255);
            SDL_RenderFillRect(renderer, &fill);
        } else if (shrineState.noticeTimer > 0.0f) {
            DrawPixelString(renderer, "RESTORED", sX - 55, sY - 40, 10);
        } else if (distanceX < 110.0f && feetDistance < 30.0f) {
            DrawPixelString(renderer, "R CAMPFIRE", sX - 55, sY - 40, 10);
        }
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

    const std::string ashText = "ASH " + std::to_string(progression.ash);
    DrawPixelString(renderer, ashText.c_str(), 1030, 35, 12);
    if (progression.rewardNoticeTimer > 0.0f) {
        const std::string rewardText = "+" +
            std::to_string(progression.rewardNoticeAmount) + " ASH";
        DrawPixelString(renderer, rewardText.c_str(), 1030, 68, 9);
    }
    RenderShrineMenu();
    RenderFrontendOverlay();
    SDL_RenderPresent(renderer);
}





