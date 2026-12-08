#pragma once
#include "raylib.h"
#include "raymath.h"
enum class Screen { MainMenu, TrackSelect, Settings, Tutorial, Racing, Paused, Results };
struct MenuAction { bool start=false, tutorial=false, quit=false; };
MenuAction DrawMenu(Screen& screen, int& trackIndex, float& volume, bool& showFps,
                    int& quality, bool& fullscreen, float& cameraDistance);
