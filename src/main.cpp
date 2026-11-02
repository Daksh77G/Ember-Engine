#include <iostream>
#include <chrono>
#include <thread>

class Engine {
private:
    bool isRunning;
    const int TARGET_FPS = 60;
    const std::chrono::milliseconds FRAME_DELAY{1000 / TARGET_FPS};

public:
    Engine() : isRunning(false) {}

    void Initialize() {
        std::cout << "Ember Engine initializing..." << std::endl;
        // Window context, input, and graphics library initialization goes here
        isRunning = true;
    }

    void ProcessInput() {
        // Poll events (e.g., check keyboard / close window actions)
    }

    void Update(double deltaTime) {
        // Update game objects, positions, and physics using deltaTime (seconds)
    }

    void Render() {
        // Clear screen and draw sprites / textures
    }

    void Clean() {
        std::cout << "Ember Engine cleaning up and shutting down..." << std::endl;
    }

    void Run() {
        Initialize();

        auto lastTime = std::chrono::high_resolution_clock::now();

        // Core Game Loop
        while (isRunning) {
            auto currentTime = std::chrono::high_resolution_clock::now();
            std::chrono::duration<double> elapsed = currentTime - lastTime;
            lastTime = currentTime;
            double deltaTime = elapsed.count(); // Time elapsed in seconds

            ProcessInput();
            Update(deltaTime);
            Render();

            // Cap the frame rate to prevent pegging the CPU core to 100%
            auto frameEndTime = std::chrono::high_resolution_clock::now();
            auto frameDuration = std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - currentTime);
            if (frameDuration < FRAME_DELAY) {
                std::this_thread::sleep_for(FRAME_DELAY - frameDuration);
            }
        }

        Clean();
    }

    void Stop() {
        isRunning = false;
    }
};

int main() {
    Engine engine;
    engine.Run();
    return 0;
}
