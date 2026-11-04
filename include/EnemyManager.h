#ifndef ENEMYMANAGER_H
#define ENEMYMANAGER_H

#include "Enemy.h"

#include <memory>
#include <vector>

class EnemyManager {
private:
    std::vector<std::unique_ptr<Enemy>> enemies;

public:
    void Clear();

    void Spawn(float x, float y, int width, int height,
               SDL_Color color, float travelRange);

    void UpdateAI(double deltaTime,
                  const std::vector<SDL_Rect>& platforms,
                  float playerX, float playerY, int playerWidth,
                  const std::vector<TerrainSegment>& terrain = {});

    std::vector<std::unique_ptr<Enemy>>& GetEnemies();
};

#endif



