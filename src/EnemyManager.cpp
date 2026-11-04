#include "EnemyManager.h"

void EnemyManager::Clear() {
    enemies.clear();
}

void EnemyManager::Spawn(float x, float y, int width, int height,
                         SDL_Color color, float travelRange) {
    enemies.push_back(std::make_unique<Enemy>(
        x, y, width, height, color, travelRange
    ));
}

void EnemyManager::UpdateAI(double deltaTime,
                            const std::vector<SDL_Rect>& platforms,
                            float playerX, float playerY, int playerWidth,
                            const std::vector<TerrainSegment>& terrain) {
    for (auto& enemy : enemies) {
        enemy->UpdateWithAI(deltaTime, platforms, playerX, playerY, playerWidth, terrain);
    }
}

std::vector<std::unique_ptr<Enemy>>& EnemyManager::GetEnemies() {
    return enemies;
}



