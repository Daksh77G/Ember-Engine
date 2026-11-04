#ifndef HOUSE_CONTENT_H
#define HOUSE_CONTENT_H
#include "Inventory.h"
#include <set>
#include <string>
#include <vector>

struct HouseDefinition {
    int room;
    const char* filename;
    const char* name;
    float townDoor;
    const char* chestId;
    const char* itemId;
    int quantity,ash;
};
inline const std::vector<HouseDefinition>& TownHouses(){
    static const std::vector<HouseDefinition> houses={
        {8,"mender_lodging.area","THE MENDERS LODGING",413,"mender_lodging_chest","iron_scrap",3,15},
        {9,"old_storehouse.area","THE OLD STOREHOUSE",823,"old_storehouse_chest","faded_cloth",4,20},
        {10,"wayfarer_room.area","THE WAYFARERS ROOM",1863,"wayfarer_room_chest","old_watch_token",1,25}
    };
    return houses;
}
inline const HouseDefinition* FindTownHouse(int room){
    for(const auto& house:TownHouses())if(house.room==room)return &house;
    return nullptr;
}
inline bool ValidOpenedChests(const std::vector<std::string>& ids){
    if(ids.size()>1024)return false;
    std::set<std::string> unique;
    for(const auto& id:ids)if(!Inventory::ValidId(id)||!unique.insert(id).second)return false;
    return true;
}
#endif
