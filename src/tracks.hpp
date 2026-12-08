#pragma once
#include "raylib.h"
#include "raymath.h"
#include <string>
#include <vector>

struct Track {
    std::string name;
    std::vector<Vector3> points;
    Color curbA, curbB, grandstand;
    float roadWidth = 18.0f;
};

std::vector<Track> BuildTracks();
Vector3 TrackPoint(const Track& track, float t);
Vector3 TrackTangent(const Track& track, float t);
float DistanceToTrack(const Track& track, Vector3 p);
