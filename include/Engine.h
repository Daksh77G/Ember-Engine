#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>

// Set this to 1 once your Homebrew brew install command finishes completely!
#define USE_SDL_IMAGE 0

#if USE_SDL_IMAGE
#include <SDL2/SDL_image.h>
#endif

class Engine {
private:
    bool isRunning;
    SDL_Window* window;
    SDL_Renderer* renderer;

    const int TARGET_FPS = 60;
    const std::chrono::milliseconds FRAME_DELAY{1000 / TARGET_FPS};

    const int WINDOW_WIDTH = 800;
    const int WINDOW_HEIGHT = 600;

    // Player Variables
    float playerX;
    float playerY;
    float playerSpeed;
    const int PLAYER_SIZE = 64; 
    
    bool moveUp, moveDown, moveLeft, moveRight;

    // Graphics Variable
    SDL_Texture* playerTexture;

public:
    Engine();
    void Initialize();
    void ProcessInput();
    void Update(double deltaTime);
    void Render();
    void Clean();
    void Run();
    void Stop();
};

#endif // ENGINE_H
