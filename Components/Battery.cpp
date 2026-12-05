#include "Battery.h"
#include "../Graphics/TextRenderer.h"
#include <sstream>

Battery::Battery(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = CleanSpiceValue(val); voltageValue = value;
    amperageValue = "2"; internalResistanceValue = "0.1"; type = "Battery"; unit = "V";
    pins.push_back(Pin("Positive", {0,-20})); pins.push_back(Pin("Negative", {0,20}));
    UpdatePinsWorldPositions();
}
void Battery::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    bool overload = showSimulationData && (std::abs(current) > ParseSpiceNumber(amperageValue));
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({0,-11}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({0,11}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-18,-11}), RotatePoint({18,-11}), 2.6f, {235,85,85,255});
    DrawSmoothLine(RotatePoint({-9,-4}),   RotatePoint({9,-4}),   4.2f, col);
    DrawSmoothLine(RotatePoint({-18,4}),   RotatePoint({18,4}),   2.6f, col);
    DrawSmoothLine(RotatePoint({-9,11}),   RotatePoint({9,11}),   4.2f, {85,155,245,255});
    Vector2 pp = RotatePoint({-22,-24}), ip = RotatePoint({-44,-7}), vp = RotatePoint({24,-14});
    TextRenderer::Draw("+", pp.x, pp.y, 14.0f, {240,80,80,255});
    TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    valueBox = {vp.x-3, vp.y-2, 52, 16};
    if (isEditingValue) { DrawRectangleRounded(valueBox,0.2f,4,th.buttonHover); TextRenderer::Draw(editBuffer+"_",vp.x,vp.y,12.0f,th.textMain); }
    else TextRenderer::Draw(value+"V / "+amperageValue+"A", vp.x, vp.y, 11.0f, overload ? RED : Color{80,220,130,255});
    if (overload) TextRenderer::Draw("OVERLOAD!", position.x - 28, position.y + 22, 11.0f, RED);
    DrawCircleV(pins[0].worldPosition, 4.0f, {235,80,80,255}); DrawCircleV(pins[1].worldPosition, 4.0f, {85,155,245,255});
}
void Battery::UpdateValueInput(Vector2 mp) {
    Component::UpdateValueInput(mp);
    if (!isEditingValue && !value.empty()) { value = CleanSpiceValue(value); voltageValue = value; }
}
std::string Battery::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    double rInt = ParseSpiceNumber(internalResistanceValue);
    std::string vn = MakeSpiceId('V', id);
    if (rInt > 1e-4) {
        std::string mid = "bat_" + id;
        return vn + " " + mid + " " + std::to_string(pins[1].netNode) + " DC " + CleanSpiceValue(value) + "\n"
             + "R_INT_" + id + " " + std::to_string(pins[0].netNode) + " " + mid + " " + CleanSpiceValue(internalResistanceValue);
    }
    return vn + " " + std::to_string(pins[0].netNode) + " " + std::to_string(pins[1].netNode) + " DC " + CleanSpiceValue(value);
}