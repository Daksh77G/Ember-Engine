#ifndef SAVE_STORE_H
#define SAVE_STORE_H
#include <string>
#include <vector>
#include "Inventory.h"
#include "HouseContent.h"
struct SaveData {
    Inventory inventory;
    std::vector<std::string> openedChests;
    int ash = 0;
    int healthUpgrades = 0;
    bool prisonBroken = false;
    bool graveboundDefeated = false;
    bool cathedralKnightDefeated = false;
    bool graveboundIntroSeen = false;
    int checkpointRoom = -1;
    float checkpointX = 150.0f;
    float checkpointY = 400.0f;
    std::vector<int> discovered;
};
class SaveStore {
public:
    static bool ReadSingle(const std::string& path, SaveData& data);
    static bool Write(const std::string& path, const SaveData& data);
    static bool Exists(const std::string& path);
};
#endif



