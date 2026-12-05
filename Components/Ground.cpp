#include "Ground.h"
#include "../Graphics/TextRenderer.h"

Ground::Ground(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Ground"; unit = "";
    pins.push_back(Pin("Pin1", {0,-20})); UpdatePinsWorldPositions();
}
void Ground::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : Color{60,205,120,255};
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({0,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-16,0}), RotatePoint({16,0}), 2.8f, col);
    DrawSmoothLine(RotatePoint({-11,6}), RotatePoint({11,6}), 2.5f, col);
    DrawSmoothLine(RotatePoint({-6,12}), RotatePoint({6,12}), 2.2f, col);
    TextRenderer::Draw("GND", position.x+18, position.y-4, 11.0f, th.textMuted);
    DrawCircleV(pins[0].worldPosition, 3.8f, col);
}
std::string Ground::GetSpiceString() const { return "* Ground node 0"; }