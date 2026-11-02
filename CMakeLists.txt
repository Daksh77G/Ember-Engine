cmake_minimum_required(VERSION 3.15)
project(EmberEngine VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

# Include both C++ files in the compilation target
add_executable(EmberEngine 
    src/main.cpp 
    src/Engine.cpp
)

# Point CMake to your include directory for headers
target_include_directories(EmberEngine PRIVATE include ${SDL2_INCLUDE_DIRS})
target_link_libraries(EmberEngine PRIVATE ${SDL2_LIBRARIES})
