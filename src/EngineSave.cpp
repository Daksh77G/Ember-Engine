#include "Engine.h"
#include <cmath>
#include <iostream>

namespace { const char* SAVE_PATH = "saves/slot1.sav"; }

bool Engine::ValidateSaveWorld(const SaveData& data) {
    if (!data.inventory.IsValid() || !ValidOpenedChests(data.openedChests)) return false;
    Room check;
    const int target = data.checkpointRoom >= 0 ? data.checkpointRoom : 0;
    if (!check.Load(target, data.prisonBroken)) return false;
    if (data.checkpointRoom >= 0) {
        if (!data.prisonBroken || !check.hasShrine ||
            data.checkpointX > check.width - Player::SIZE ||
            std::abs(data.checkpointY + Player::SIZE -
                     (check.shrine.y + check.shrine.h)) > 6.0f ||
            std::abs(data.checkpointX + Player::SIZE / 2.0f -
                     (check.shrine.x + check.shrine.w / 2.0f)) >= 110.0f) return false;
    }
    for (int id : data.discovered) {
        Room discovered;
        if (!discovered.Load(id, data.prisonBroken)) return false;
    }
    return true;
}

bool Engine::FindValidSave(SaveData& data, bool& recovered) {
    recovered = false;
    SaveData candidate;
    if (SaveStore::ReadSingle(SAVE_PATH, candidate) && ValidateSaveWorld(candidate)) {
        data = candidate;
        return true;
    }
    if (SaveStore::ReadSingle(std::string(SAVE_PATH) + ".bak", candidate) &&
        ValidateSaveWorld(candidate)) {
        data = candidate;
        recovered = true;
        return true;
    }
    return false;
}

void Engine::RefreshContinue() {
    SaveData data;
    bool recovered = false;
    frontend.saveExists = SaveStore::Exists(SAVE_PATH) ||
        SaveStore::Exists(std::string(SAVE_PATH) + ".bak");
    frontend.hasSave = FindValidSave(data, recovered);
    frontend.selection = frontend.hasSave ? 0 : 1;
    frontend.confirmNew = false;
    frontend.message.clear();
    if (frontend.hasSave && recovered) frontend.message = "BACKUP SAVE AVAILABLE";
    else if (frontend.saveExists && !frontend.hasSave)
        frontend.message = "SAVE UNREADABLE - NEW GAME REQUIRES CONFIRMATION";
}

bool Engine::SaveGame() {
    if (!frontend.sessionStarted) return true;
    SaveData data;
    data.inventory = inventory;
    data.openedChests.assign(openedChests.begin(),openedChests.end());
    data.ash = progression.ash;
    data.healthUpgrades = progression.healthUpgrades;
    data.prisonBroken = isPrisonDoorBroken;
    data.graveboundDefeated = graveboundDefeated;
    data.cathedralKnightDefeated = cathedralKnightDefeated;
    data.graveboundIntroSeen = graveboundIntroSeen;
    data.checkpointRoom = shrineState.checkpointRoom;
    data.checkpointX = shrineState.checkpointX;
    data.checkpointY = shrineState.checkpointY;
    data.discovered.assign(discoveredAreas.begin(), discoveredAreas.end());
    const bool success = SaveStore::Write(SAVE_PATH, data);
    frontend.saveNotice = success ? "PROGRESS SAVED" : "SAVE FAILED - CHECK TERMINAL";
    frontend.saveNoticeTimer = success ? 2.0f : 6.0f;
    if (success) {
        frontend.hasSave = true;
        frontend.saveExists = true;
    } else {
        std::cerr << "Could not write " << SAVE_PATH
                  << ". Existing save was not replaced." << std::endl;
    }
    return success;
}

bool Engine::StartSession(const SaveData& data) {
    if (!ValidateSaveWorld(data)) return false;
    player = Player();
    inventory = data.inventory;
    openedChests = std::set<std::string>(data.openedChests.begin(),data.openedChests.end());
    inventoryOpen = false;
    SyncInventoryWeapon();
    progression = Progression();
    shrineState = ShrineState();
    progression.ash = data.ash;
    progression.healthUpgrades = data.healthUpgrades;
    player.maxHealth = Player::MAX_HEALTH + progression.healthUpgrades;
    player.health = player.maxHealth;
    isPrisonDoorBroken = data.prisonBroken;
    graveboundDefeated = data.graveboundDefeated;
    cathedralKnightDefeated = data.cathedralKnightDefeated;
    graveboundIntroSeen = data.graveboundIntroSeen;
    prisonDoorHP = isPrisonDoorBroken ? 0 : 3;
    isShrineActivated = data.checkpointRoom >= 0;
    shrineState.checkpointRoom = data.checkpointRoom;
    shrineState.checkpointX = data.checkpointX;
    shrineState.checkpointY = data.checkpointY;
    discoveredAreas.clear();
    discoveredAreas.insert(data.discovered.begin(), data.discovered.end());
    const int target = data.checkpointRoom >= 0 ? data.checkpointRoom : 0;
    currentRoom = -1;
    LoadRoom(target);
    if (currentRoom != target) return false;
    player.x = data.checkpointRoom >= 0 ? data.checkpointX : 150.0f;
    player.y = data.checkpointRoom >= 0 ? data.checkpointY : 400.0f;
    player.soulEnergy = data.checkpointRoom >= 0 ? Player::MAX_SOUL : 0.0f;
    player.moveLeft = false;
    player.moveRight = false;
    playerHurtTimer = 1.0f;
    hasHitDoorThisSwing = false;
    hitEnemiesThisSwing.clear();
    camera.SnapTo(player.x, Player::SIZE, 1280, room.width);
    frontend.sessionStarted = true;
    if(cathedralKnightDefeated) ClaimVesperGreatsword(false);
    return true;
}



