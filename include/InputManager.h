#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H

#include "Player.h"
#include <SDL2/SDL.h>

class InputManager {
public:
    void ProcessEvents(Player& player, bool& isRunning,
                       bool& hasHitDoorThisSwing);
};

#endif
