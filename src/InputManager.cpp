#include "InputManager.h"

void InputManager::ProcessEvents(Player& player, bool& isRunning,
                                 bool& hasHitDoorThisSwing) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) {
            isRunning = false;
        }

        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE:
                    isRunning = false;
                    break;

                case SDLK_a:
                case SDLK_LEFT:
                    player.moveLeft = true;
                    player.facingDirection = -1;
                    break;

                case SDLK_d:
                case SDLK_RIGHT:
                    player.moveRight = true;
                    player.facingDirection = 1;
                    break;

                case SDLK_w:
                case SDLK_UP:
                    player.Jump();
                    break;

                case SDLK_LSHIFT:
                    player.StartDodge();
                    break;

                case SDLK_e:
                    if (player.StartAttack()) {
                        hasHitDoorThisSwing = false;
                    }
                    break;

                case SDLK_h:
                    player.StartHealing();
                    break;
            }
        }

        if (event.type == SDL_KEYUP) {
            switch (event.key.keysym.sym) {
                case SDLK_a:
                case SDLK_LEFT:
                    player.moveLeft = false;
                    break;

                case SDLK_d:
                case SDLK_RIGHT:
                    player.moveRight = false;
                    break;

                case SDLK_h:
                    player.CancelHealing();
                    break;
            }
        }
    }
}
