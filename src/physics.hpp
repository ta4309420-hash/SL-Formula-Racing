#pragma once
#include "raylib.h"
#include "raymath.h"

struct CarPhysics {
    Vector3 position{0, 0.55f, 0};
    float heading = 0.0f;
    float speed = 0.0f;          // m/s
    float lateralSlip = 0.0f;
    float throttle = 0.0f;
    float brake = 0.0f;
    float steering = 0.0f;
    float tireWear = 0.0f;       // 0..1
    float tirePressure = 22.0f;  // PSI, simplified game model
    float tireTemperature = 75.0f;
    bool punctured = false;
    float bodyDamage = 0.0f;       // 0..1
    float frontWingDamage = 0.0f;  // 0..1
    float suspensionDamage = 0.0f; // 0..1
    float engineDamage = 0.0f;     // 0..1
    bool retired = false;
};

struct InputState {
    float throttle = 0, brake = 0, steering = 0;
    bool handbrake = false;
};

void UpdateCarPhysics(CarPhysics& car, const InputState& input, float dt, bool player);
