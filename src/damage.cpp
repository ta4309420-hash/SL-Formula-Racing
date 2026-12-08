#include "damage.hpp"
#include <cmath>
#include <algorithm>

static float Len(Vector3 v) { return std::sqrt(v.x*v.x+v.y*v.y+v.z*v.z); }
static Vector3 Sub(Vector3 a, Vector3 b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
static Vector3 Add(Vector3 a, Vector3 b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
static Vector3 Mul(Vector3 a, float s) { return {a.x*s,a.y*s,a.z*s}; }

void DamageModel::Reset() {
    nodes.clear(); springs.clear(); parts.clear();
    // 3 x 3 x 3 chassis control lattice. The outer nodes form the visible shell.
    for (int x=0;x<3;x++) for (int y=0;y<3;y++) for (int z=0;z<3;z++) {
        Vector3 p{(x-1)*0.58f, 0.48f+y*0.25f, (z-1)*1.12f};
        nodes.push_back({p,p,{0,0,0},1.0f,0.0f});
    }
    auto idx=[](int x,int y,int z){ return x*9+y*3+z; };
    for(int x=0;x<3;x++) for(int y=0;y<3;y++) for(int z=0;z<3;z++) {
        int a=idx(x,y,z);
        if(x<2) springs.push_back({a,idx(x+1,y,z),0,115});
        if(y<2) springs.push_back({a,idx(x,y+1,z),0,115});
        if(z<2) springs.push_back({a,idx(x,y,z+1),0,115});
        if(x<2&&z<2) springs.push_back({a,idx(x+1,y,z+1),0,48});
    }
    for(auto& s:springs) s.restLength=Len(Sub(nodes[s.a].rest,nodes[s.b].rest));
}
bool DamageModel::IsDetached(int kind) const {
    for(const auto& p:parts) if(p.kind==kind&&p.active) return true;
    return false;
}
static Vector3 RotateY(Vector3 v, float a) {
    return {v.x*std::cos(a)+v.z*std::sin(a), v.y, -v.x*std::sin(a)+v.z*std::cos(a)};
}
void DamageModel::Detach(int kind, Vector3 at, Vector3 impulse, Vector3 worldOrigin, float heading) {
    if(IsDetached(kind)) return;
    DetachedPart p;
    p.kind=kind;
    Vector3 rotated=RotateY(at,heading);
    p.position=Add(worldOrigin,rotated);
    p.velocity=RotateY(impulse,heading);
    p.spin={impulse.z*0.7f,impulse.x*0.5f,-impulse.x*0.6f};
    p.active=true;
    switch(kind) {
        case 0: p.size={2.5f,0.12f,0.42f}; p.color={24,27,32,255}; break;
        case 1: p.size={2.4f,0.14f,0.48f}; p.color={24,27,32,255}; break;
        case 2: case 3: p.size={0.78f,0.38f,0.92f}; p.color={25,180,90,255}; break;
        case 4: case 5: case 6: case 7: p.size={0.82f,0.82f,0.36f}; p.color=BLACK; break;
        case 8: case 9: p.size={0.20f,0.12f,0.22f}; p.color={18,22,28,255}; break;
        default: p.size={0.42f,0.42f,0.42f}; p.color=BLACK; break;
    }
    parts.push_back(p);
}
void DamageModel::Impact(Vector3 point, Vector3 direction, float strength, Vector3 worldOrigin, float heading) {
    strength=std::clamp(strength,0.0f,1.0f);
    if(strength<=0.015f) return;
    float best=999.0f;
    for(auto& n:nodes) {
        float d=Len(Sub(n.position,point));
        float influence=std::max(0.0f,1.0f-d/1.65f);
        if(influence>0) {
            // Push nodes inward, then let the spring lattice settle into a dented shape.
            Vector3 push=Mul(direction,-(0.10f+strength*0.85f)*influence);
            n.velocity=Add(n.velocity,push);
            n.dent=std::clamp(n.dent+strength*influence*0.85f,0.0f,1.0f);
        }
        best=std::min(best,d);
    }
    // Parts can break away after a sufficiently strong local impact.
    if(point.z>1.45f && strength>0.38f) Detach(0,{0,0.28f,2.3f},Mul(direction,2.0f+strength*7.0f),worldOrigin,heading);
    if(point.z<-1.35f && strength>0.52f) Detach(1,{0,1.0f,-1.9f},Mul(direction,2.0f+strength*6.0f),worldOrigin,heading);
    if(point.x<-0.42f && std::abs(point.z)<0.9f && strength>0.48f) Detach(2,{-0.7f,0.5f,-0.25f},Mul(direction,2.0f+strength*6.0f),worldOrigin,heading);
    if(point.x>0.42f && std::abs(point.z)<0.9f && strength>0.48f) Detach(3,{0.7f,0.5f,-0.25f},Mul(direction,2.0f+strength*6.0f),worldOrigin,heading);
    if(best<0.7f && strength>0.72f) {
        const int wheelKind = (point.x<0 ? 4 : 5) + (point.z<0 ? 2 : 0);
        const float wx = point.x<0 ? -1.05f : 1.05f;
        const float wz = point.z<0 ? -1.4f : 1.4f;
        Detach(wheelKind,{wx,0.42f,wz},Mul(direction,3.0f+strength*5.0f),worldOrigin,heading);
    }
    if(std::abs(point.x)>0.48f && point.z<0.2f && point.z>-0.9f && strength>0.30f)
        Detach(point.x<0?8:9,{point.x<0?-0.72f:0.72f,0.92f,-0.72f},Mul(direction,1.8f+strength*4.0f),worldOrigin,heading);
}
void DamageModel::Update(float dt) {
    dt=std::clamp(dt,0.0f,0.04f);
    // Spring forces settle the local chassis lattice; detached parts simulate in world space.
    for(const auto& s:springs) {
        auto& a=nodes[s.a]; auto& b=nodes[s.b];
        Vector3 delta=Sub(b.position,a.position); float len=Len(delta);
        if(len<0.0001f) continue;
        Vector3 dir=Mul(delta,1.0f/len);
        float force=(len-s.restLength)*s.stiffness;
        a.velocity=Add(a.velocity,Mul(dir,force*dt/a.mass));
        b.velocity=Sub(b.velocity,Mul(dir,force*dt/b.mass));
    }
    for(auto& n:nodes) {
        n.velocity=Mul(n.velocity,0.965f);
        n.position=Add(n.position,Mul(n.velocity,dt));
        // A dent is plastic: gradually damp motion, but do not snap the node back to rest.
        n.position.y=std::max(0.12f,n.position.y);
    }
    for(auto& p:parts) if(p.active) {
        p.velocity.y-=9.8f*dt;
        p.position=Add(p.position,Mul(p.velocity,dt));
        p.rotation=Add(p.rotation,Mul(p.spin,dt));
        p.velocity=Mul(p.velocity,0.985f);
        if(p.position.y<0.18f) {
            p.position.y=0.18f;
            p.velocity.y=std::abs(p.velocity.y)*0.28f;
            p.velocity.x*=0.82f; p.velocity.z*=0.82f;
            p.spin=Mul(p.spin,0.82f);
            if(Len(p.velocity)<0.12f) p.velocity={0,0,0};
            if(Len(p.spin)<0.08f) p.spin={0,0,0};
        }
    }
}
float DamageModel::OverallDeformation() const {
    if(nodes.empty()) return 0;
    float sum=0;
    for(const auto& n:nodes) sum+=Len(Sub(n.position,n.rest));
    return std::clamp(sum/(nodes.size()*0.75f),0.0f,1.0f);
}
