#include "Engine.h"
#include <algorithm>
#include <iostream>
#include <string>

void DrawPixelString(SDL_Renderer*, const char*, int, int, int);

void Engine::AwardAsh(int amount) {
    progression.Earn(amount);
    std::cout << "Earned " << amount << " Ash. Balance: "
              << progression.ash << std::endl;
}

void Engine::RenderShrineMenu() {
    if (!shrineState.menuOpen) return;
    if (shrineState.controlsOpen) { RenderShrineControls(); return; }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect screen = {0, 0, 1280, 720};
    SDL_SetRenderDrawColor(renderer, 8, 6, 15, 175);
    SDL_RenderFillRect(renderer, &screen);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);

    SDL_Rect panel = {260, 105, 760, 510};
    SDL_SetRenderDrawColor(renderer, 30, 26, 42, 255);
    SDL_RenderFillRect(renderer, &panel);
    SDL_SetRenderDrawColor(renderer, 119, 95, 133, 255);
    SDL_RenderDrawRect(renderer, &panel);
    SDL_Rect accent = {261, 106, 758, 4};
    SDL_SetRenderDrawColor(renderer, 224, 159, 85, 255);
    SDL_RenderFillRect(renderer, &accent);

    auto label = [&](const std::string& text, int x, int y, int size = 12) {
        DrawPixelString(renderer, text.c_str(), x, y, size);
    };
    label(currentRoom == 5 ? "GRAVEYARD SHRINE" : "EMBER SHRINE", 305, 140, 18);
    label("ASH " + std::to_string(progression.ash), 305, 190);
    label("HEALTH " + std::to_string(player.health) + " / " +
          std::to_string(player.maxHealth), 625, 190);

    const char* options[] = {"REST", "INCREASE MAX HEALTH", "SAVE PROGRESS", "CONTROLS", "LEAVE"};
    for (int i = 0; i < 5; ++i) {
        const int y = 235 + i * 48;
        if (i == shrineState.selection) {
            SDL_Rect selected = {285, y - 12, 710, 48};
            SDL_SetRenderDrawColor(renderer, 62, 48, 73, 255);
            SDL_RenderFillRect(renderer, &selected);
            SDL_Rect marker = {287, y - 12, 4, 48};
            SDL_SetRenderDrawColor(renderer, 237, 171, 89, 255);
            SDL_RenderFillRect(renderer, &marker);
        }
        label(options[i], 310, y);
        if (i == 0) label("FREE", 865, y);
        if (i == 1) {
            label(progression.CanUpgrade()
                  ? std::to_string(progression.HealthUpgradeCost()) + " ASH"
                  : "MAX", 825, y);
        }
    }
    if (shrineState.resting) {
        label("RESTING AT THE EMBER", 310, 460, 12);
        SDL_Rect back = {310, 495, 660, 8};
        const float progress = std::clamp(
            1.0f - shrineState.remaining / ShrineState::REST_DURATION,
            0.0f, 1.0f);
        SDL_Rect fill = {310, 495, static_cast<int>(660 * progress), 8};
        SDL_SetRenderDrawColor(renderer, 62, 49, 73, 255);
        SDL_RenderFillRect(renderer, &back);
        SDL_SetRenderDrawColor(renderer, 237, 171, 89, 255);
        SDL_RenderFillRect(renderer, &fill);
    } else if (shrineState.messageTimer > 0.0f) {
        label(shrineState.message, 310, 470, 12);
    }
    label("W/S SELECT   ENTER CONFIRM   ESC CLOSE", 310, 555, 9);
    label("PROGRESS SAVES AT REST AND ON EXIT", 310, 585, 9);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}



