#include "physics.hpp"
#include <algorithm>
#include <cmath>

static float SL_Clamp(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }

void UpdateCarPhysics(CarPhysics& c, const InputState& in, float dt, bool player) {
    dt = SL_Clamp(dt, 0.0f, 0.04f);
    c.throttle = SL_Clamp(in.throttle, 0, 1);
    c.brake = SL_Clamp(in.brake, 0, 1);
    c.steering = SL_Clamp(in.steering, -1, 1);

    const float forwardGrip = c.punctured ? 0.55f : (1.0f - c.tireWear * 0.34f);
    const float pressurePenalty = SL_Clamp(1.0f - std::abs(c.tirePressure - 22.0f) * 0.018f, 0.55f, 1.0f);
    const float tempPenalty = c.tireTemperature > 105 ? SL_Clamp(1.0f - (c.tireTemperature - 105) * 0.012f, 0.55f, 1.0f) : 1.0f;
    const float grip = forwardGrip * pressurePenalty * tempPenalty;

    float engineHealth = 1.0f - c.engineDamage * 0.72f;
    float suspensionHealth = 1.0f - c.suspensionDamage * 0.55f;
    float accel = c.throttle * 19.0f * engineHealth - c.brake * 31.0f;
    if (c.speed < 0 && c.throttle > 0) accel += 8.0f * c.throttle;
    if (c.speed > 0 && c.brake > 0) accel -= 5.0f * c.brake;
    accel -= c.speed * (0.20f + std::abs(c.speed) * 0.012f);
    if (in.handbrake) accel -= (c.speed > 0 ? 8.0f : -8.0f);

    c.speed += accel * dt;
    c.speed = SL_Clamp(c.speed, -12.0f, 94.0f);
    if (c.retired) c.speed *= 0.96f;

    const float speedFactor = SL_Clamp(std::abs(c.speed) / 8.0f, 0.0f, 1.0f);
    const float turnRate = 1.9f * speedFactor * (0.35f + grip * 0.65f) * suspensionHealth;
    c.heading += c.steering * turnRate * dt * (c.speed >= 0 ? 1.0f : -1.0f);

    const Vector3 forward{std::sin(c.heading), 0, std::cos(c.heading)};
    const Vector3 right{std::cos(c.heading), 0, -std::sin(c.heading)};
    const float lateralTarget = c.steering * c.speed * 0.20f;
    c.lateralSlip += (lateralTarget - c.lateralSlip) * SL_Clamp(dt * (in.handbrake ? 1.2f : 5.5f) * grip, 0, 1);
    c.position.x += (forward.x * c.speed + right.x * c.lateralSlip) * dt;
    c.position.z += (forward.z * c.speed + right.z * c.lateralSlip) * dt;

    const float load = c.brake * std::abs(c.speed) * 0.10f + c.throttle * 12.0f;
    c.tireTemperature += (load - (c.tireTemperature - 70.0f) * 0.10f) * dt;
    c.tireTemperature = SL_Clamp(c.tireTemperature, 40, 150);
    c.tireWear = SL_Clamp(c.tireWear + (0.0007f + std::abs(c.speed) * 0.000012f + load * 0.000008f) * dt, 0, 1);

    // In-game pressure rises with heat and hard braking; this is deliberately simplified.
    c.tirePressure += (c.tireTemperature - 75.0f) * 0.0009f * dt + c.brake * std::abs(c.speed) * 0.00007f * dt;
    c.tirePressure = SL_Clamp(c.tirePressure, 14, 38);
    if (c.tirePressure > 32.0f || c.tireTemperature > 142.0f) c.punctured = true;

    if (!player) {
        c.tireWear = SL_Clamp(c.tireWear, 0, 0.75f);
    }
}
