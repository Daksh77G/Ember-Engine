#ifndef PROGRESSION_H
#define PROGRESSION_H
#include <algorithm>
struct Progression {
    static constexpr int KILL_REWARD = 10;
    static constexpr int MAX_UPGRADES = 5;
    int ash = 0;
    int healthUpgrades = 0;
    float rewardNoticeTimer = 0.0f;
    int rewardNoticeAmount = 0;
    int HealthUpgradeCost() const { return 30 + healthUpgrades * 20; }
    bool CanUpgrade() const { return healthUpgrades < MAX_UPGRADES; }
    bool BuyHealthUpgrade() {
        const int cost = HealthUpgradeCost();
        if (!CanUpgrade() || ash < cost) return false;
        ash -= cost;
        ++healthUpgrades;
        return true;
    }
    void Earn(int amount) {
        if (amount <= 0) return;
        const int credited = std::min(amount, 999999 - ash);
        ash += credited;
        rewardNoticeAmount = credited;
        rewardNoticeTimer = 2.0f;
    }
};
#endif
