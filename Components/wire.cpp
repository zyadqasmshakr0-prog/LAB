#include "wire.h"
#include <cmath>

Wire::Wire(Vector2 start, Vector2 end)
    : startPos(start), endPos(end), isSelected(false),
      connectedStartPin(nullptr), connectedEndPin(nullptr),
      voltage(0.0), current(0.0), isFlowingForward(true),
      wireColor(DARKGRAY), showSimulationData(false) {}

std::vector<Vector2> Wire::GetOrthogonalPoints() const {
    std::vector<Vector2> pts;
    pts.push_back(startPos);

    Vector2 curr = startPos;
    for (const auto& wp : waypoints) {
        Vector2 corner = { wp.x, curr.y };
        if (std::abs(corner.x - curr.x) > 0.5f || std::abs(corner.y - curr.y) > 0.5f)
            pts.push_back(corner);
        if (std::abs(wp.x - corner.x) > 0.5f || std::abs(wp.y - corner.y) > 0.5f)
            pts.push_back(wp);
        curr = wp;
    }

    Vector2 finalCorner = { endPos.x, curr.y };
    if (std::abs(finalCorner.x - curr.x) > 0.5f || std::abs(finalCorner.y - curr.y) > 0.5f)
        pts.push_back(finalCorner);
    pts.push_back(endPos);
    return pts;
}

bool Wire::HitTest(Vector2 worldPos, int threshold) const {
    auto pts = GetOrthogonalPoints();
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        if (CheckCollisionPointLine(worldPos, pts[i], pts[i + 1], threshold)) {
            return true;
        }
    }
    return false;
}

void Wire::Draw() {
    if (connectedStartPin != nullptr) startPos = connectedStartPin->worldPosition;
    if (connectedEndPin != nullptr)   endPos   = connectedEndPin->worldPosition;

    if (showSimulationData) {
        if (voltage > 3.5)       wireColor = {225, 60, 60, 255};
        else if (voltage > 0.2)  wireColor = {235, 155, 30, 255};
        else if (voltage < -0.2) wireColor = {50, 120, 235, 255};
        else                     wireColor = {45, 160, 95, 255};
    } else {
        wireColor = {90, 100, 115, 255};
    }

    Color finalColor = isSelected ? SKYBLUE : wireColor;
    float thickness = isSelected ? 4.2f : 2.8f;

    auto pts = GetOrthogonalPoints();

    // رسم خطوط السلك القائمة
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        DrawLineEx(pts[i], pts[i + 1], thickness, finalColor);
        DrawCircleV(pts[i], thickness * 0.5f, finalColor);
    }

    // حركة شحنات التيار بدقة فوق نفس مسار السلك القائم
    if (showSimulationData) {
        double absCurrent = std::abs(current);
        if (absCurrent >= 1e-5) {
            std::vector<float> segLen;
            float totalLen = 0.0f;
            for (size_t i = 0; i + 1 < pts.size(); ++i) {
                float dx = pts[i + 1].x - pts[i].x;
                float dy = pts[i + 1].y - pts[i].y;
                float l = std::sqrt(dx * dx + dy * dy);
                segLen.push_back(l);
                totalLen += l;
            }

            if (totalLen > 5.0f) {
                float spacing = 22.0f;
                float speed = (float)(35.0 + std::min(absCurrent * 1800.0, 240.0));
                float offset = std::fmod((float)GetTime() * speed, spacing);
                bool forward = isFlowingForward;

                Color dotCol = {255, 235, 90, 255};
                for (float d = 0.0f; d < totalLen; d += spacing) {
                    float dist = forward ? (d + offset) : (d - offset);
                    while (dist >= totalLen) dist -= totalLen;
                    while (dist < 0.0f) dist += totalLen;

                    float acc = 0.0f;
                    Vector2 dotPos = pts.front();
                    for (size_t s = 0; s < segLen.size(); ++s) {
                        if (dist <= acc + segLen[s]) {
                            float t = (segLen[s] > 0.001f) ? (dist - acc) / segLen[s] : 0.0f;
                            dotPos.x = pts[s].x + (pts[s + 1].x - pts[s].x) * t;
                            dotPos.y = pts[s].y + (pts[s + 1].y - pts[s].y) * t;
                            break;
                        }
                        acc += segLen[s];
                    }
                    DrawCircleV(dotPos, 3.2f, finalColor);
                    DrawCircleV(dotPos, 1.7f, dotCol);
                }
            }
        }
    }
}