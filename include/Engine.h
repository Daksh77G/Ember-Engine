#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>
#include <string>
#include <vector>
#include "GameObject.h"

class Engine {
private:
    bool isRunning;
    SDL_Window* window;
    SDL_Renderer* renderer;

    const int TARGET_FPS = 60;
    const std::chrono::milliseconds FRAME_DELAY{1000 / TARGET_FPS};

    int windowWidth;
    int windowHeight;
    std::string windowTitle;
    float playerSpeed;

    // Controllable Player positions
    float playerX;
    float playerY;
    const int PLAYER_SIZE = 64; 
    bool moveUp, moveDown, moveLeft, moveRight;

    // Engine Object Registry Container
    std::vector<GameObject*> gameObjects;

    void LoadConfiguration();
    void Initialize();
    void ProcessInput();
    void Update(double deltaTime);
    void Render();
    void Clean();

public:
    Engine();
    void Run();
    void Stop();
};

#endif // ENGINE_H
