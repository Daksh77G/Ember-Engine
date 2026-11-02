#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>

class Engine {
private:
    bool isRunning;
    SDL_Window* window;
    SDL_Renderer* renderer;

    const int TARGET_FPS = 60;
    const std::chrono::milliseconds FRAME_DELAY{1000 / TARGET_FPS};

    // Window Dimensions
    const int WINDOW_WIDTH = 800;
    const int WINDOW_HEIGHT = 600;

    // Player Variables
    float playerX;
    float playerY;
    float playerSpeed;
    const int PLAYER_SIZE = 50; // Size of our square
    
    bool moveUp, moveDown, moveLeft, moveRight;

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
