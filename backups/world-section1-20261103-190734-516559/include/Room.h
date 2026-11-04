#ifndef ROOM_H
#define ROOM_H
#include <SDL2/SDL.h>
#include <string>
#include <vector>
#include "Terrain.h"

struct AreaExit {
    SDL_Rect hitbox;
    int targetRoom;
    float spawnX, spawnY;
};
struct AreaEnemy {
    float x, y;
    int width, height;
    float range;
    SDL_Color color;
};
struct AreaProp {
    std::string kind;
    SDL_Rect bounds;
};
class Room {
public:
    int id = -1;
    std::string name;
    int width = 1280;
    SDL_Color background = {34, 31, 46, 255};
    std::vector<SDL_Rect> platforms;
    std::vector<SDL_Rect> solids;
    std::vector<TerrainSegment> terrain;
    std::vector<SDL_Rect> terrainOccluders;
    bool naturalTerrain = false;
    std::vector<AreaProp> props;
    std::vector<AreaExit> exits;
    std::vector<AreaEnemy> enemySpawns;
    bool outdoors = false;
    bool hasShrine = false;
    SDL_Rect shrine = {0, 0, 0, 0};
    Room();
    bool Load(int roomID, bool prisonDoorBroken);
};
#endif






