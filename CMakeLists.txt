cmake_minimum_required(VERSION 3.15)
project(EmberEngine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

# Includes our new standalone HUD file
add_executable(EmberEngine 
    src/main.cpp 
    src/Engine.cpp
    src/Player.cpp
    src/Room.cpp
    src/EnemyManager.cpp
    src/Camera.cpp
    src/InputManager.cpp
    src/Collision.cpp
    src/EngineUpdate.cpp
    src/EngineRender.cpp
    src/EngineRenderHUD.cpp
)

target_include_directories(EmberEngine PRIVATE include ${SDL2_INCLUDE_DIRS})
target_link_libraries(EmberEngine PRIVATE ${SDL2_LIBRARIES})
