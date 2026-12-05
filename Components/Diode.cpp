#include "Diode.h"
#include "../Graphics/TextRenderer.h"

Diode::Diode(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Diode"; unit = "";
    pins.push_back(Pin("Anode", {-40,0})); pins.push_back(Pin("Cathode", {40,0}));
    UpdatePinsWorldPositions();
}
void Diode::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-11,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({11,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawTriangle(RotatePoint({-11,-11}), RotatePoint({-11,11}), RotatePoint({11,0}), col);
    DrawSmoothLine(RotatePoint({11,-12}), RotatePoint({11,12}), 3.2f, col);
    Vector2 ip = RotatePoint({-10,-26}), vp = RotatePoint({-18,14});
    TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    valueBox = {vp.x-3, vp.y-2, 54, 16};
    if (isEditingValue) { DrawRectangleRounded(valueBox,0.2f,4,th.buttonHover); TextRenderer::Draw(editBuffer+"_",vp.x,vp.y,11.0f,th.textMain); }
    else TextRenderer::Draw(value, vp.x, vp.y, 11.0f, th.textMuted);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string Diode::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    std::string m = "int_"+id;
    return "V_AM_"+id+" "+std::to_string(pins[0].netNode)+" "+m+" DC 0\n"+MakeSpiceId('D',id)+" "+m+" "+std::to_string(pins[1].netNode)+" DMOD";
}