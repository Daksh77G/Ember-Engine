#include "Engine.h"

void Engine::RefreshWorldConnections(){
    doors.clear();
    for(const auto& connection:room.exits){
        if(connection.activation!=WorldActivation::AUTOMATIC ||
            !WorldGateAllows(connection.requirement,isPrisonDoorBroken,graveboundDefeated))continue;
        Door door={connection.hitbox,connection.targetRoom,connection.spawnX,connection.spawnY};
        door.fade=connection.transition==WorldTransition::FADE;
        door.drawMarker=connection.drawMarker;
        door.connectionId=connection.id;
        doors.push_back(door);
    }
}
