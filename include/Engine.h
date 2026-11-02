#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>
#include <string>
#include <vector>
#include "GameObject.h"
#include "Particle.h"

enum class PlayerState {
    IDLE,
    DODGING
};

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

    // Player Physics & Side-Scrolling Variables
    float playerX;
    float playerY;
    float velocityY; // Tracks vertical falling/jumping speed
    const int PLAYER_SIZE = 64; 
    
    // Physics Constants
    const float GRAVITY = 1800.0f;     // Pixels per second squared
    const float JUMP_FORCE = -750.0f;  // Negative because Y goes down on screen
    bool isGrounded;                   // True if standing on a solid platform

    // Movement Triggers
    bool moveLeft, moveRight;

    // Hollow Knight Combat & Stamina
    PlayerState currentState;
    float stamina;
    const float MAX_STAMINA = 100.0f;
    const float STAMINA_REGEN_RATE = 40.0f;
    float stateTimer;
    float rollDirX;

    // Environmental Ground Layout Context
    SDL_Rect groundPlatform;

    // Engine Containers
    std::vector<GameObject*> gameObjects;
    std::vector<Particle> particles;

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
