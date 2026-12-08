#include "raylib.h"
#include "raymath.h"
#include "ai.hpp"
#include <cmath>
#include <algorithm>

void UpdateAI(std::vector<AIDriver>& ds, const Track& track, float dt) {
    for (auto& d: ds) {
        Vector3 target=TrackPoint(track,d.progress+0.008f);
        Vector3 tangent=TrackTangent(track,d.progress);
        Vector3 right{tangent.z,0,-tangent.x};
        target=Vector3Add(target,Vector3Scale(right,d.lane));
        Vector3 to=Vector3Subtract(target,d.car.position);
        float desired=std::atan2(to.x,to.z);
        float err=desired-d.car.heading;
        while(err>PI)err-=2*PI; while(err<-PI)err+=2*PI;
        float steer=std::clamp(err*2.0f,-1.0f,1.0f);
        float curve=std::abs(err);
        float targetSpeed=(curve>0.45f?25.0f:curve>0.2f?43.0f:65.0f)*d.skill;
        InputState in;
        in.steering=steer;
        in.throttle=d.car.speed<targetSpeed?0.82f:0.18f;
        in.brake=d.car.speed>targetSpeed+4?0.65f:0.0f;
        UpdateCarPhysics(d.car,in,dt,false);
        if(DistanceToTrack(track,d.car.position)<track.roadWidth*0.45f)
            d.progress+=std::max(0.00008f,d.car.speed*dt/480.0f);
        if(d.progress>=1.0f)d.progress-=1.0f;
    }
}
