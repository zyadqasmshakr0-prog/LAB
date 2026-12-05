#include "Capacitor.h"
#include "../Graphics/TextRenderer.h"

Capacitor::Capacitor(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Capacitor"; unit = "F";
    pins.push_back(Pin("Pin1", {-20,0})); pins.push_back(Pin("Pin2", {20,0}));
    UpdatePinsWorldPositions();
}
void Capacitor::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-5,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({5,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-5,-14}), RotatePoint({-5,14}), 3.2f, col);
    DrawSmoothLine(RotatePoint({5,-14}),  RotatePoint({5,14}),  3.2f, col);
    Vector2 ip = RotatePoint({-10,-28}), vp = RotatePoint({-14,16});
    TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    valueBox = {vp.x-3, vp.y-2, 50, 16};
    if (isEditingValue) { DrawRectangleRounded(valueBox,0.2f,4,th.buttonHover); TextRenderer::Draw(editBuffer+"_",vp.x,vp.y,12.0f,th.textMain); }
    else TextRenderer::Draw(value, vp.x, vp.y, 12.0f, th.textMuted);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string Capacitor::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    std::string m = "int_"+id;
    return "V_AM_"+id+" "+std::to_string(pins[0].netNode)+" "+m+" DC 0\n"+MakeSpiceId('C',id)+" "+m+" "+std::to_string(pins[1].netNode)+" "+CleanSpiceValue(value)+" ic=0";
}