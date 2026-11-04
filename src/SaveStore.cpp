#include "SaveStore.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>

bool SaveStore::Exists(const std::string& path) {
    std::error_code error;
    return std::filesystem::exists(path, error) && !error;
}

bool SaveStore::ReadSingle(const std::string& path, SaveData& result) {
    std::ifstream input(path);
    SaveData data;
    std::string magic, key, extra;
    int version, broken;
    size_t count;
    if (!(input >> magic >> version) || magic != "ASHEN_HOLLOW_SAVE" || (version != 1 && version != 2 && version != 3 && version != 4 && version != 5)) return false;
    if (!(input >> key >> data.ash) || key != "ash" || data.ash < 0 || data.ash > 999999) return false;
    if (!(input >> key >> data.healthUpgrades) || key != "health_upgrades" || data.healthUpgrades < 0 || data.healthUpgrades > 5) return false;
    if (!(input >> key >> broken) || key != "prison_broken" || (broken != 0 && broken != 1)) return false;
    data.prisonBroken = broken != 0;
    if (!(input >> key >> data.checkpointRoom >> data.checkpointX >> data.checkpointY) ||
        key != "checkpoint" || data.checkpointRoom < -1 || data.checkpointRoom > 100000 ||
        !std::isfinite(data.checkpointX) || !std::isfinite(data.checkpointY) ||
        data.checkpointX < 0.0f || data.checkpointY < 0.0f || data.checkpointY > 656.0f) return false;
    if (!(input >> key >> count) || key != "discovered" || count > 1024) return false;
    std::set<int> unique;
    for (size_t i = 0; i < count; ++i) {
        int id;
        if (!(input >> id) || id < 0 || id > 100000 || !unique.insert(id).second) return false;
        data.discovered.push_back(id);
    }
    if (version >= 2) {
        int defeated, seen;
        if (!(input >> key >> defeated >> seen) || key != "gravebound" ||
            (defeated != 0 && defeated != 1) || (seen != 0 && seen != 1) ||
            (defeated == 1 && seen == 0)) return false;
        data.graveboundDefeated = defeated != 0;
        data.graveboundIntroSeen = seen != 0;
    }
    if (version >= 3) {
        size_t slots;
        if (!(input >> key >> slots) || key != "inventory" || slots > Inventory::CAPACITY) return false;
        data.inventory.items.clear();
        for (size_t i=0;i<slots;++i) {
            ItemStack item;
            if (!(input >> key >> item.id >> item.quantity) || key != "item") return false;
            data.inventory.items.push_back(item);
        }
        if (!(input >> key >> data.inventory.equippedWeapon) || key != "equipped_weapon" ||
            !data.inventory.IsValid()) return false;
    }
    if (version >= 4) {
        size_t chests;
        if (!(input >> key >> chests) || key != "chests" || chests > 1024) return false;
        data.openedChests.clear();
        for (size_t i=0;i<chests;++i) {
            std::string id;
            if (!(input >> key >> id) || key != "chest") return false;
            data.openedChests.push_back(id);
        }
        if (!ValidOpenedChests(data.openedChests)) return false;
    }
    if (version >= 5) {
        int defeated;
        if (!(input >> key >> defeated) || key != "cathedral_knight" || (defeated!=0 && defeated!=1)) return false;
        data.cathedralKnightDefeated=defeated!=0;
    }
    if (input >> extra) return false;
    if (!input.eof()) return false;
    result = data;
    return true;
}

bool SaveStore::Write(const std::string& path, const SaveData& data) {
    if (!data.inventory.IsValid() || !ValidOpenedChests(data.openedChests)) return false;
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path parent = fs::path(path).parent_path();
    if (!parent.empty()) fs::create_directories(parent, error);
    if (error) return false;
    const std::string temporary = path + ".tmp";
    {
        std::ofstream output(temporary, std::ios::trunc);
        if (!output) return false;
        output << "ASHEN_HOLLOW_SAVE 5\n"
               << "ash " << data.ash << '\n'
               << "health_upgrades " << data.healthUpgrades << '\n'
               << "prison_broken " << (data.prisonBroken ? 1 : 0) << '\n'
               << "checkpoint " << data.checkpointRoom << ' '
               << data.checkpointX << ' ' << data.checkpointY << '\n'
               << "discovered " << data.discovered.size();
        for (int id : data.discovered) output << ' ' << id;
        output << '\n';
        output << "gravebound " << (data.graveboundDefeated ? 1 : 0) << ' '
               << (data.graveboundIntroSeen ? 1 : 0) << '\n';
        output << "inventory " << data.inventory.items.size() << '\n';
        for (const auto& item : data.inventory.items) output << "item " << item.id << ' ' << item.quantity << '\n';
        output << "equipped_weapon " << data.inventory.equippedWeapon << '\n';
        output << "chests " << data.openedChests.size() << '\n';
        for (const auto& id : data.openedChests) output << "chest " << id << '\n';
        output << "cathedral_knight " << (data.cathedralKnightDefeated?1:0) << '\n';
        output.flush();
        if (!output) return false;
        output.close();
        if (output.fail()) return false;
    }
    SaveData verification;
    if (!ReadSingle(temporary, verification)) return false;
    SaveData previous;
    if (ReadSingle(path, previous)) {
        fs::copy_file(path, path + ".bak", fs::copy_options::overwrite_existing, error);
        if (error) return false;
    }
    return std::rename(temporary.c_str(), path.c_str()) == 0;
}



