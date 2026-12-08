#pragma once
#include "physics.hpp"
#include "tracks.hpp"
#include <vector>

struct AIDriver { CarPhysics car; float progress=0; float skill=0.85f; float lane=0; };
void UpdateAI(std::vector<AIDriver>& drivers, const Track& track, float dt);
