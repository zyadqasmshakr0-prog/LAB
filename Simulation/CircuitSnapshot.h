#pragma once
#include "../Libraries/raylib/raylib.h"
#include <string>
#include <vector>

struct CompSnapshot {
    std::string type, id, value, e1, e2, e3;
    Vector2 pos = {0,0};
    float rot = 0.0f, fVal = 50.0f;
    bool bVal = false;
    int iVal = 1;
};

struct WireSnapshot {
    int c1 = -1, p1 = -1, c2 = -1, p2 = -1;
    std::vector<Vector2> waypoints;
};

struct CircuitSnapshot {
    std::vector<CompSnapshot> comps;
    std::vector<WireSnapshot> wires;
    int nextNum = 1;
};