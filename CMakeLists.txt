cmake_minimum_required(VERSION 3.15)

project(AshenHollow VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

set(PNG_INCLUDE_DIR "/usr/local/opt/libpng/include")
set(PNG_LIBRARY "/usr/local/opt/libpng/lib/libpng.dylib")

add_executable(AshenHollow
    src/main.cpp
    src/Engine.cpp
    src/Player.cpp
    src/Room.cpp
    src/WorldConnections.cpp
    src/EngineWorld.cpp
    src/EngineWorldSkeleton.cpp
    src/EngineCathedralApproach.cpp
    src/EngineCathedralKnight.cpp
    src/EnemyManager.cpp
    src/Camera.cpp
    src/InputManager.cpp
    src/Collision.cpp
    src/EngineUpdate.cpp
    src/EngineShrine.cpp
    src/EngineProgression.cpp
    src/EnginePolish.cpp
    src/EngineGraveyardSign.cpp
    src/EngineGraveyardScenery.cpp
    src/EngineGraveyardArena.cpp
    src/EngineGraveboundIntro.cpp
    src/EngineGraveboundCombat.cpp
    src/EngineGraveboundVictory.cpp
    src/EngineGravekeeper.cpp
    src/EngineFrontend.cpp
    src/EngineTitle.cpp
    src/EngineLevelDesign.cpp
    src/EngineGrass.cpp
    src/EngineNaturalTerrain.cpp
    src/EngineArtPolish.cpp
    src/EngineTownEntrance.cpp
    src/EngineTownResidents.cpp
    src/EngineWater.cpp
    src/EngineLighting.cpp
    src/LightingSystem.cpp
    src/EngineSave.cpp
    src/SaveStore.cpp
    src/EngineRender.cpp
    src/EngineWeapons.cpp
    src/EngineInventory.cpp
    src/EngineHouses.cpp
    src/EngineRenderHUD.cpp
    src/Texture.cpp
)

target_include_directories(AshenHollow PRIVATE
    include
    ${SDL2_INCLUDE_DIRS}
    ${PNG_INCLUDE_DIR}
)

target_link_libraries(AshenHollow PRIVATE
    ${SDL2_LIBRARIES}
    ${PNG_LIBRARY}
)





















