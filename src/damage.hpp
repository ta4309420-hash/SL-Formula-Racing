#pragma once
#include "raylib.h"
#include "raymath.h"
#include <vector>

struct DeformNode {
    Vector3 rest{};
    Vector3 position{};
    Vector3 velocity{};
    float mass = 1.0f;
    float dent = 0.0f;
};
struct DeformSpring {
    int a = 0, b = 0;
    float restLength = 0.0f;
    float stiffness = 90.0f;
};
struct DetachedPart {
    Vector3 position{};
    Vector3 velocity{};
    Vector3 rotation{};
    Vector3 spin{};
    Vector3 size{1,1,1};
    Color color = GRAY;
    int kind = 0; // 0 front wing, 1 rear wing, 2/3 sidepods, 4-7 individual wheels, 8/9 mirrors
    bool active = false;
};
class DamageModel {
public:
    void Reset();
    void Impact(Vector3 localPoint, Vector3 localDirection, float strength, Vector3 worldOrigin, float heading);
    void Update(float dt);
    const std::vector<DeformNode>& Nodes() const { return nodes; }
    const std::vector<DetachedPart>& Parts() const { return parts; }
    bool IsDetached(int kind) const;
    float OverallDeformation() const;
private:
    std::vector<DeformNode> nodes;
    std::vector<DeformSpring> springs;
    std::vector<DetachedPart> parts;
    void Detach(int kind, Vector3 at, Vector3 impulse, Vector3 worldOrigin, float heading);
};
