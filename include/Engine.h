#ifndef ENGINE_H
#define ENGINE_H

#include <SDL2/SDL.h>
#include <chrono>
#include <string>
#include <vector>
#include "GameObject.h"
#include "Particle.h"

// Turn this off so the compiler skips the missing package!
#define USE_SDL_IMAGE 0

enum class PlayerState {
    IDLE,
    DODGING,
    ATTACKING
};

struct Door {
    SDL_Rect hitbox;
    int targetRoom;      
    float spawnPlayerX;  
    float spawnPlayerY;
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

    // Player Variables
    float playerX;
    float playerY;
    float velocityY; 
    const int PLAYER_SIZE = 64; 
    
    // Physics Constants
    const float GRAVITY = 1800.0f;     
    const float JUMP_FORCE = -750.0f;  
    bool isGrounded;                   

    // Movement & Combat Triggers
    bool moveLeft, moveRight;
    int facingDirection; 

    // State Mechanics
    PlayerState currentState;
    float stamina;
    const float MAX_STAMINA = 100.0f;
    const float STAMINA_REGEN_RATE = 40.0f;
    float stateTimer;
    float rollDirX;

    SDL_Rect attackHitbox;
    bool isAttackActive;
    int animFrame;
    float animTimer;

    // Camera and Level Geometry Bounds
    float cameraX;
    int currentRoom; 
    
    std::vector<SDL_Rect> platforms;
    std::vector<Door> doors; 

    // Engine Containers
    std::vector<GameObject*> gameObjects;
    std::vector<Particle> particles;

    void LoadConfiguration();
    void Initialize();
    void ProcessInput();
    void Update(double deltaTime);
    void Render();
    void Clean();
    
    void LoadRoom(int roomID);

public:
    Engine();
    void Run();
    void Stop();
};

#endif // ENGINE_H
