#include "Room.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <utility>

Room::Room() = default;

bool Room::Load(int roomID, bool prisonDoorBroken) {
    std::ifstream registry("assets/areas/world.txt");
    std::string entry, filename;
    int entryID;
    while (std::getline(registry, entry)) {
        entry = entry.substr(0, entry.find('#'));
        std::istringstream row(entry);
        std::string candidate;
        if (row >> entryID >> candidate) {
            if (entryID == roomID) { filename = candidate; break; }
        }
    }
    if (filename.empty()) {
        std::cerr << "Area ID missing from world.txt: " << roomID << '\n';
        return false;
    }
    std::ifstream input("assets/areas/" + filename);
    if (!input) {
        std::cerr << "Cannot open area: " << filename << '\n';
        return false;
    }

    Room next;
    next.id = roomID;
    std::string line;
    int lineNumber = 0;
    auto fail = [&]() {
        std::cerr << "Invalid area data: " << filename
                  << ':' << lineNumber << '\n';
        return false;
    };
    while (std::getline(input, line)) {
        ++lineNumber;
        line = line.substr(0, line.find('#'));
        std::istringstream row(line);
        std::string key;
        if (!(row >> key)) continue;
        if (key == "name") {
            std::getline(row >> std::ws, next.name);
            if (next.name.empty()) return fail();
        } else if (key == "width") {
            if (!(row >> next.width) || next.width < 1280) return fail();
        } else if (key == "outdoors") {
            int value;
            if (!(row >> value) || (value != 0 && value != 1)) return fail();
            next.outdoors = value != 0;
        } else if (key == "background") {
            int r, g, b;
            if (!(row >> r >> g >> b) || r < 0 || r > 255 ||
                g < 0 || g > 255 || b < 0 || b > 255) return fail();
            next.background = {static_cast<Uint8>(r), static_cast<Uint8>(g),
                               static_cast<Uint8>(b), 255};
        } else if (key == "platform" || key == "platform_intact" ||
                   key == "platform_broken" || key == "solid") {
            SDL_Rect rect;
            if (!(row >> rect.x >> rect.y >> rect.w >> rect.h) ||
                rect.w <= 0 || rect.h <= 0) return fail();
            if (key == "platform" || key == "solid" ||
                (key == "platform_intact" && !prisonDoorBroken) ||
                (key == "platform_broken" && prisonDoorBroken)) {
                next.platforms.push_back(rect);
                if (key == "solid" || rect.h >= 80) next.solids.push_back(rect);
            }
        } else if (key == "exit" || key == "exit_open") {
            AreaExit exit;
            if (!(row >> exit.hitbox.x >> exit.hitbox.y >> exit.hitbox.w
                      >> exit.hitbox.h >> exit.targetRoom
                      >> exit.spawnX >> exit.spawnY) ||
                exit.hitbox.w <= 0 || exit.hitbox.h <= 0) return fail();
            if (key == "exit" || prisonDoorBroken) next.exits.push_back(exit);
        } else if (key == "enemy") {
            AreaEnemy enemy;
            int r, g, b;
            if (!(row >> enemy.x >> enemy.y >> enemy.width >> enemy.height
                      >> enemy.range >> r >> g >> b) ||
                enemy.width <= 0 || enemy.height <= 0 ||
                r < 0 || r > 255 || g < 0 || g > 255 ||
                b < 0 || b > 255) return fail();
            enemy.color = {static_cast<Uint8>(r), static_cast<Uint8>(g),
                           static_cast<Uint8>(b), 255};
            next.enemySpawns.push_back(enemy);
        } else if (key == "prop") {
            AreaProp prop;
            if (!(row >> prop.kind >> prop.bounds.x >> prop.bounds.y
                      >> prop.bounds.w >> prop.bounds.h) ||
                prop.bounds.w <= 0 || prop.bounds.h <= 0) return fail();
            if (prop.kind != "arch" && prop.kind != "window" &&
                prop.kind != "pillar" && prop.kind != "statue" &&
                prop.kind != "rubble" && prop.kind != "banner" &&
                prop.kind != "lantern") return fail();
            next.props.push_back(prop);
        } else if (key == "shrine") {
            if (!(row >> next.shrine.x >> next.shrine.y
                      >> next.shrine.w >> next.shrine.h) ||
                next.shrine.w <= 0 || next.shrine.h <= 0) return fail();
            next.hasShrine = true;
        } else {
            return fail();
        }
    }
    if (next.name.empty() || next.platforms.empty()) return fail();
    *this = std::move(next);
    return true;
}



