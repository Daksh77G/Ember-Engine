#include "Engine.h"
#include "Enemy.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <thread>
#include <cstdlib>
#include <algorithm>

Engine::Engine() : isRunning(false), window(nullptr), renderer(nullptr),
                   windowWidth(1280), windowHeight(720), windowTitle("Ember Engine - The Prison Escape"),
                   playerSpeed(400.0f), playerX(150.0f), playerY(400.0f), velocityY(0.0f),
                   isGrounded(false), moveLeft(false), moveRight(false), facingDirection(1),
                   currentState(PlayerState::IDLE), stamina(100.0f), stateTimer(0.0f), rollDirX(0.0f),
                   isAttackActive(false), animFrame(0), animTimer(0.0f), cameraX(0.0f), cameraTargetX(0.0f),
                   currentRoom(-1), playerHealth(5), soulEnergy(0.0f), healChannelTimer(0.0f),
                   prisonDoorHP(3), isPrisonDoorBroken(false), hasHitDoorThisSwing(false),
                   isShrineActivated(false), shrineGlowTimer(0.0f) {
    LoadConfiguration();
    attackHitbox = { 0, 0, 0, 0 };
    // LAYOUT REVERSAL: The cell bars sit at x=700. The room exit gateway sits at the far right wall (x=1150).
    prisonDoorRect = { 700, 420, 24, 200 }; 
    shrineHitbox = { 1050, 520, 40, 100 }; 
}

void Engine::LoadRoom(int roomID) {
    if (currentRoom == roomID) return;
    
    std::cout << "Transitioning to Area Segment ID: " << roomID << std::endl;
    currentRoom = roomID;

    for (auto obj : gameObjects) delete obj;
    gameObjects.clear();
    platforms.clear();
    doors.clear();
    particles.clear();

    if (currentRoom == 0) {
        platforms.push_back({ 0, 620, 1280, 100 }); 
        platforms.push_back({ 0, 0, 40, 720 });     
        
        if (!isPrisonDoorBroken) {
            platforms.push_back({ 700, 0, 40, 720 }); // The solid iron door locks you inside the cell
        } else {
            // Once broken, the cell wall crumbles into broken archway pillars
            platforms.push_back({ 700, 0, 40, 300 });   
            platforms.push_back({ 700, 520, 40, 100 });  
            
            // The active white gateway is hidden back at the far right wall of the whole room!
            doors.push_back({ { 1150, 520, 40, 100 }, 1, 100.0f, 450.0f });
        }
    } 
    else if (currentRoom == 1) {
        platforms.push_back({ 0, 620, 2400, 100 });   
        platforms.push_back({ 500, 480, 300, 25 });   
        platforms.push_back({ 1200, 480, 350, 25 });  
        gameObjects.push_back(new Enemy(600.0f,  560.0f, 60, 60, {220, 50, 50, 255}, 160.0f));
        gameObjects.push_back(new Enemy(1400.0f, 420.0f, 60, 60, {220, 50, 50, 255}, -200.0f));
        
        doors.push_back({ { 10, 520, 40, 100 }, 0, 1050.0f, 450.0f }); 
        doors.push_back({ { 2350, 520, 40, 100 }, 2, 100.0f, 450.0f });
    }
    else if (currentRoom == 2) {
        platforms.push_back({ 0, 620, 1800, 100 }); 
        platforms.push_back({ 200, 480, 250, 25 }); 
        platforms.push_back({ 500, 360, 250, 25 });
        platforms.push_back({ 800, 240, 300, 25 }); 
        gameObjects.push_back(new Enemy(650.0f, 300.0f, 50, 50, {150, 40, 200, 255}, 140.0f));
        
        doors.push_back({ { 10, 520, 40, 100 }, 1, 2200.0f, 450.0f });
    }
}

void Engine::LoadConfiguration() {
    std::ifstream configFile("config.txt");
    if (!configFile.is_open()) return;
    std::string line;
    while (std::getline(configFile, line)) {
        std::istringstream sin(line);
        std::string key;
        if (std::getline(sin, key, '=')) {
            std::string value;
            if (std::getline(sin, value)) {
                if (key == "window_width")  windowWidth = std::stoi(value);
                else if (key == "window_height") windowHeight = std::stoi(value);
            }
        }
    }
    configFile.close();
}

void Engine::Initialize() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) return;
    window = SDL_CreateWindow(windowTitle.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 
                              windowWidth, windowHeight, SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI);
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_RenderSetLogicalSize(renderer, 1280, 720);
    LoadRoom(0);
    isRunning = true;
}

void Engine::ProcessInput() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) isRunning = false;
        if (event.type == SDL_KEYDOWN) {
            switch (event.key.keysym.sym) {
                case SDLK_ESCAPE: isRunning = false; break;
                case SDLK_a: case SDLK_LEFT:  moveLeft = true; facingDirection = -1; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = true; facingDirection = 1; break;
                case SDLK_w: case SDLK_UP:
                    if (isGrounded && currentState == PlayerState::IDLE) {
                        velocityY = JUMP_FORCE;
                        isGrounded = false;
                    }
                    break;
                case SDLK_LSHIFT:
                    if (currentState == PlayerState::IDLE && stamina >= 30.0f) {
                        stamina -= 30.0f;
                        currentState = PlayerState::DODGING;
                        stateTimer = 0.2f;
                        velocityY = 0.0f;
                        rollDirX = (float)(facingDirection);
                    }
                    break;
                case SDLK_e:
                    if (currentState == PlayerState::IDLE && stamina >= 20.0f) {
                        stamina -= 20.0f;
                        currentState = PlayerState::ATTACKING;
                        stateTimer = 0.15f; 
                        isAttackActive = true;
                        hasHitDoorThisSwing = false; 
                    }
                    break;
                case SDLK_h:
                    if (currentState == PlayerState::IDLE && soulEnergy >= 33.0f && playerHealth < MAX_HEALTH && isGrounded) {
                        currentState = PlayerState::HEALING;
                        healChannelTimer = 0.8f; 
                    }
                    break;
            }
        }
        if (event.type == SDL_KEYUP) {
            switch (event.key.keysym.sym) {
                case SDLK_a: case SDLK_LEFT:  moveLeft = false; break;
                case SDLK_d: case SDLK_RIGHT: moveRight = false; break;
                case SDLK_h:
                    if (currentState == PlayerState::HEALING) {
                        currentState = PlayerState::IDLE;
                    }
                    break;
            }
        }
    }
}
