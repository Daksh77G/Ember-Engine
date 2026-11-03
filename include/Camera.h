#ifndef CAMERA_H
#define CAMERA_H

class Camera {
private:
    float x = 0.0f;
    float targetX = 0.0f;

public:
    void Follow(float playerX, int playerWidth, int screenWidth);
    float GetX() const;
};

#endif
