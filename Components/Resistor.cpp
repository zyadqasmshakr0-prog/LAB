#include "Resistor.h"
#include "../Graphics/TextRenderer.h"

Resistor::Resistor(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Resistor"; unit = "Ohm";
    pins.push_back(Pin("Pin1", {-40, 0})); pins.push_back(Pin("Pin2", {40, 0}));
    UpdatePinsWorldPositions();
}
void Resistor::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    Vector2 pts[9] = {RotatePoint({-40,0}),RotatePoint({-24,0}),RotatePoint({-20,-9}),RotatePoint({-12,9}),
                      RotatePoint({-4,-9}),RotatePoint({4,9}),RotatePoint({12,-9}),RotatePoint({20,9}),RotatePoint({24,0})};
    DrawSmoothLine(pts[0], pts[1], 2.2f, th.compLead);
    for (int i=1;i<8;++i) DrawSmoothLine(pts[i], pts[i+1], 2.5f, col);
    DrawSmoothLine(pts[8], pins[1].worldPosition, 2.2f, th.compLead);
    Vector2 ip = RotatePoint({-12,-26}), vp = RotatePoint({-14,13});
    TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    valueBox = {vp.x-3, vp.y-2, 48, 16};
    if (isEditingValue) { DrawRectangleRounded(valueBox,0.2f,4,th.buttonHover); TextRenderer::Draw(editBuffer+"_",vp.x,vp.y,12.0f,th.textMain); }
    else TextRenderer::Draw(value, vp.x, vp.y, 12.0f, th.textMuted);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string Resistor::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    return MakeSpiceId('R',id)+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" "+CleanSpiceValue(value);
}