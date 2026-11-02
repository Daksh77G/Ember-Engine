#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>
#include <string>
#include <vector>
#include "GameObject.h"
#include "Particle.h"

// Souls Player States
enum class PlayerState {
    IDLE,
    ATTACKING,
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

    // Player Core Variables
    float playerX;
    float playerY;
    const int PLAYER_SIZE = 64; 
    bool moveUp, moveDown, moveLeft, moveRight;

    // Souls Combat Subsystems
    PlayerState currentState;
    float stamina;
    const float MAX_STAMINA = 100.0f;
    const float STAMINA_REGEN_RATE = 40.0f; // per second
    
    float stateTimer; // Tracks how long an attack or dodge lasts
    float rollDirX, rollDirY; // Locks in dodge direction vector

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
