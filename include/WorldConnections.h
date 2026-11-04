#ifndef WORLD_CONNECTIONS_H
#define WORLD_CONNECTIONS_H
#include <SDL2/SDL.h>
#include <string>
#include <vector>
enum class WorldGate { NONE, PRISON_BROKEN, GRAVEBOUND_DEFEATED };
enum class WorldActivation { AUTOMATIC, INTERACT_UP };
enum class WorldTransition { INSTANT, FADE };
struct WorldConnection {
    SDL_Rect hitbox={0,0,0,0};
    int targetRoom=-1;
    float spawnX=0,spawnY=0;
    std::string id;
    int sourceRoom=-1;
    WorldGate requirement=WorldGate::NONE;
    WorldActivation activation=WorldActivation::AUTOMATIC;
    WorldTransition transition=WorldTransition::INSTANT;
    bool drawMarker=false;
};
inline bool WorldGateAllows(WorldGate gate,bool prisonBroken,bool graveboundDefeated){
    return gate==WorldGate::NONE || (gate==WorldGate::PRISON_BROKEN&&prisonBroken) ||
        (gate==WorldGate::GRAVEBOUND_DEFEATED&&graveboundDefeated);
}
bool LoadWorldConnections(int sourceRoom,int sourceWidth,std::vector<WorldConnection>& result);
#endif
