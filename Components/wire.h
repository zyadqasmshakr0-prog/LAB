#pragma once
#include <cmath>
#include <vector>
#include "raylib.h"
#include "Component.h"

class Wire {
public:
    Pin* connectedStartPin = nullptr;
    Pin* connectedEndPin = nullptr;

    Vector2 startPos;
    Vector2 endPos;
    std::vector<Vector2> waypoints;
    bool isSelected = false;

    double voltage = 0.0;
    double current = 0.0;
    bool isFlowingForward = true;
    Color wireColor = GRAY;
    bool showSimulationData = false;

    Wire(Vector2 start, Vector2 end);
    void Draw();

    std::vector<Vector2> GetOrthogonalPoints() const;
    bool HitTest(Vector2 worldPos, int threshold = 8) const;

    bool IsConnectedTo(const Pin* pin) const {
        if (pin == nullptr) return false;
        return (pin == connectedStartPin || pin == connectedEndPin);
    }
};