#include "Camera.h"
#include <algorithm>

void Camera::Follow(float playerX, int playerWidth, int screenWidth, int worldWidth) {
    const float maximum = static_cast<float>(std::max(0, worldWidth - screenWidth));
    targetX = std::clamp(playerX + playerWidth / 2.0f - screenWidth / 2.0f,
                         0.0f, maximum);
    x = std::clamp(x + (targetX - x) * 0.1f, 0.0f, maximum);
}
void Camera::SnapTo(float playerX, int playerWidth, int screenWidth, int worldWidth) {
    const float maximum = static_cast<float>(std::max(0, worldWidth - screenWidth));
    targetX = std::clamp(playerX + playerWidth / 2.0f - screenWidth / 2.0f,
                         0.0f, maximum);
    x = targetX;
    shakeOffset = 0.0f;
}
float Camera::GetX() const { return x + shakeOffset; }



