#ifndef CAMERA_H
#define CAMERA_H
class Camera {
private:
    float x = 0.0f;
    float targetX = 0.0f;
    bool focusEnabled = false;
    float focusX = 0.0f;
    float shakeOffset = 0.0f;
public:
    void Follow(float playerX, int playerWidth, int screenWidth, int worldWidth);
    void SnapTo(float playerX, int playerWidth, int screenWidth, int worldWidth);
    float GetX() const;
    void SetFocus(float leftX) { focusX = leftX; focusEnabled = true; }
    void ClearFocus() { focusEnabled = false; }
    void SetShake(float offset) { shakeOffset = offset; }
};
#endif



