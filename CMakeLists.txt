cmake_minimum_required(VERSION 3.20)
project(SL_F1_Racing VERSION 1.6 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
)
FetchContent_MakeAvailable(raylib)

add_executable(SL_F1_Racing
  src/main.cpp
    src/damage.cpp
  src/game.cpp
  src/physics.cpp
  src/ai.cpp
  src/tracks.cpp
  src/menu.cpp
)
target_include_directories(SL_F1_Racing PRIVATE src)
target_link_libraries(SL_F1_Racing PRIVATE raylib)
if(WIN32)
  target_link_libraries(SL_F1_Racing PRIVATE winmm)
endif()
