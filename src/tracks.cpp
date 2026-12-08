#include "raylib.h"
#include "raymath.h"
#include "tracks.hpp"
#include <cmath>
#include <algorithm>

static Vector3 Lerp(Vector3 a, Vector3 b, float t) {
    return {a.x+(b.x-a.x)*t, a.y+(b.y-a.y)*t, a.z+(b.z-a.z)*t};
}
std::vector<Track> BuildTracks() {
    Track monaco{"MONACO", {{0,0,0},{45,0,-12},{72,0,-48},{55,0,-92},{8,0,-105},{-45,0,-82},{-68,0,-35},{-40,0,5}}, RED, WHITE, DARKBLUE, 15};
    Track monza{"MONZA", {{0,0,0},{85,0,0},{125,0,-35},{105,0,-105},{30,0,-125},{-55,0,-105},{-105,0,-45},{-75,0,15}}, ORANGE, WHITE, DARKGREEN, 20};
    Track silver{"SILVERSTONE", {{0,0,0},{65,0,-20},{115,0,-65},{90,0,-120},{25,0,-145},{-45,0,-125},{-105,0,-80},{-95,0,-20},{-45,0,20}}, BLUE, WHITE, GRAY, 19};
    return {monaco, monza, silver};
}
Vector3 TrackPoint(const Track& t, float v) {
    const int n=(int)t.points.size();
    float u=v*n; int i=((int)std::floor(u)%n+n)%n; float f=u-std::floor(u);
    return Lerp(t.points[i], t.points[(i+1)%n], f);
}
Vector3 TrackTangent(const Track& t, float v) {
    Vector3 a=TrackPoint(t,v), b=TrackPoint(t,v+0.002f);
    Vector3 d=Vector3Subtract(b,a); return Vector3Normalize(d);
}
float DistanceToTrack(const Track& t, Vector3 p) {
    float best=1e9f;
    for(int i=0;i<500;i++){ Vector3 q=TrackPoint(t,i/500.0f); best=std::min(best,Vector3Distance(p,q)); }
    return best;
}
