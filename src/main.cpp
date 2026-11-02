#include <iostream>
#include <chrono>
#include <thread>
#include <SDL2/SDL.h>

class Engine {
private:
    bool isRunning;
    SDL_Window* window;
    SDL_Renderer* renderer;

    const int TARGET_FPS = 60;
    const std::chrono::milliseconds FRAME_DELAY{1000 / TARGET_FPS};

    // Player Implementation Variables
    float playerX;
    float playerY;
    float playerSpeed;
    bool moveUp, moveDown, moveLeft, moveRight;

public:
    Engine() : isRunning(false), window(nullptr), renderer(nullptr),
               playerX(375.0f), playerY(275.0f), playerSpeed(300.0f), // 300 pixels per second
               moveUp(false), moveDown(false), moveLeft(false), moveRight(false) {}

    void Initialize() {
        std::cout << "Ember Engine initializing..." << std::endl;
        
        if (SDL_Init(SDL_INIT_VIDEO) < 0) {
            std::cerr << "SDL could not initialize! SDL_Error: " << SDL_GetError() << std::endl;
            return;
        }

        window = SDL_CreateWindow("Ember Engine - 2D Game Loop", 
                                  SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                                  800, 600, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);
        if (!window) {
            std::cerr << "Window could not be created! SDL_Error: " << SDL_GetError() << std::endl;
            return;
        }

        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!renderer) {
            std::cerr << "Renderer could not be created! SDL_Error: " << SDL_GetError() << std::endl;
            return;
        }

        isRunning = true;
    }

    void ProcessInput() {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                isRunning = false;
            }
            
            // Check for key presses
            if (event.type == SDL_KEYDOWN) {
                switch (event.key.keysym.sym) {
                    case SDLK_ESCAPE: isRunning = false; break;
                    case SDLK_w: case SDLK_UP:    moveUp = true; break;
                    case SDLK_s: case SDLK_DOWN:  moveDown = true; break;
                    case SDLK_a: case SDLK_LEFT:  moveLeft = true; break;
                    case SDLK_d: case SDLK_RIGHT: moveRight = true; break;
                }
            }
            
            // Check for key releases
            if (event.type == SDL_KEYUP) {
                switch (event.key.keysym.sym) {
                    case SDLK_w: case SDLK_UP:    moveUp = false; break;
                    case SDLK_s: case SDLK_DOWN:  moveDown = false; break;
                    case SDLK_a: case SDLK_LEFT:  moveLeft = false; break;
                    case SDLK_d: case SDLK_RIGHT: moveRight = false; break;
                }
            }
        }
    }

    void Update(double deltaTime) {
        // Move the player smoothly based on delta time (independent of frame rate)
        if (moveUp)    playerY -= playerSpeed * deltaTime;
        if (moveDown)  playerY += playerSpeed * deltaTime;
        if (moveLeft)  playerX -= playerSpeed * deltaTime;
        if (moveRight) playerX += playerSpeed * deltaTime;
    }

    void Render() {
        // 1. Clear the screen to dark blue canvas
        SDL_SetRenderDrawColor(renderer, 33, 43, 53, 255);
        SDL_RenderClear(renderer);

        // 2. Draw the player (a 50x50 neon green square)
        SDL_Rect playerRect = { static_cast<int>(playerX), static_cast<int>(playerY), 50, 50 };
        SDL_SetRenderDrawColor(renderer, 57, 255, 20, 255); // Neon Green
        SDL_RenderFillRect(renderer, &playerRect);

        // 3. Swap buffers
        SDL_RenderPresent(renderer);
    }

    void Clean() {
        std::cout << "Ember Engine cleaning up..." << std::endl;
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
    }

    void Run() {
        Initialize();

        auto lastTime = std::chrono::high_resolution_clock::now();

        while (isRunning) {
            ProcessInput();

            auto currentTime = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> elapsed = currentTime - lastTime;
            lastTime = currentTime;
            double deltaTime = elapsed.count();

            Update(deltaTime);
            Render();

            auto frameEndTime = std::chrono::high_resolution_clock::now();
            auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - currentTime);
            if (frameDuration < FRAME_DELAY) {
                std::this_thread::sleep_for(FRAME_DELAY - frameDuration);
            }
        }

        Clean();
    }
};

int main(int argc, char* argv[]) {
    Engine engine;
    engine.Run();
    return 0;
}
