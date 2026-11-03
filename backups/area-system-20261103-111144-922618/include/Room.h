#ifndef ROOM_H
#define ROOM_H

#include <SDL2/SDL.h>
#include <string>
#include <vector>

class Room {
public:
    int id;
    std::string name;
    std::vector<SDL_Rect> platforms;

    Room();

    void Load(int roomID, bool prisonDoorBroken);
};

#endif
