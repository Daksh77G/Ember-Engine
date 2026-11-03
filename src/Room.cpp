#include "Room.h"

Room::Room()
    : id(-1), name(""), platforms() {}

void Room::Load(int roomID, bool prisonDoorBroken) {
    id = roomID;
    name.clear();
    platforms.clear();

    if (id == 0) {
        name = "THE ASHEN KEEP";

        platforms.push_back({0, 620, 1280, 100});
        platforms.push_back({0, 0, 40, 720});

        if (!prisonDoorBroken) {
            platforms.push_back({700, 0, 40, 720});
        } else {
            platforms.push_back({700, 0, 36, 260});
        }
    }
    else if (id == 1) {
        name = "FORGOTTEN CORRIDORS";

        platforms.push_back({0, 620, 2400, 100});
        platforms.push_back({500, 480, 300, 25});
        platforms.push_back({1200, 480, 350, 25});
    }
    else if (id == 2) {
        name = "SACRED EMBER SHRINE";

        platforms.push_back({0, 620, 1800, 100});
        platforms.push_back({200, 480, 250, 25});
        platforms.push_back({500, 360, 250, 25});
        platforms.push_back({800, 240, 300, 25});
    }
}
