#include "Camera.h"
#include <algorithm>

void Camera::Follow(float playerX, int playerWidth, int screenWidth) {
    targetX = playerX + playerWidth / 2.0f - screenWidth / 2.0f;
    targetX = std::max(0.0f, targetX);

    x += (targetX - x) * 0.1f;
}

float Camera::GetX() const {
    return x;
}
