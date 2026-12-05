#include "MOSFET.h"
#include "../Graphics/TextRenderer.h"

MOSFET::MOSFET(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; typeValue = "NMOS"; vtoValue = "2.0"; type = "MOSFET"; unit = "";
    pins.push_back(Pin("Drain", {20,-40})); pins.push_back(Pin("Gate", {-40,0})); pins.push_back(Pin("Source", {20,40}));
    UpdatePinsWorldPositions();
}
void MOSFET::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawCircleV(position, 23.0f, Fade(col, isSelected ? 0.16f : 0.05f)); DrawCircleLinesV(position, 23.0f, col);
    DrawSmoothLine(pins[1].worldPosition, RotatePoint({-11,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-11,-14}), RotatePoint({-11,14}), 3.0f, col);
    DrawSmoothLine(RotatePoint({-4,-15}), RotatePoint({-4,-7}), 3.0f, col);
    DrawSmoothLine(RotatePoint({-4,-4}),  RotatePoint({-4,4}),  3.0f, col);
    DrawSmoothLine(RotatePoint({-4,7}),   RotatePoint({-4,15}), 3.0f, col);
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({20,-11}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({20,-11}), RotatePoint({-4,-11}), 2.2f, col);
    DrawSmoothLine(pins[2].worldPosition, RotatePoint({20,11}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({20,11}),  RotatePoint({-4,11}), 2.2f, col);
    DrawSmoothLine(RotatePoint({20,0}),   RotatePoint({-4,0}),  2.0f, col);
    DrawSmoothLine(RotatePoint({20,0}),   RotatePoint({20,11}), 2.0f, col);
    if (typeValue=="PMOS") DrawTriangle(RotatePoint({10,0}), RotatePoint({2,-4}), RotatePoint({2,4}), col);
    else DrawTriangle(RotatePoint({-2,0}), RotatePoint({6,4}), RotatePoint({6,-4}), col);
    TextRenderer::Draw(id, position.x-32, position.y-35, 12.0f, th.accent);
    TextRenderer::Draw(typeValue, position.x+26, position.y-6, 11.0f, ORANGE);
    for (int i=0;i<3;++i) DrawCircleV(pins[i].worldPosition, 3.8f, th.pinColor);
}
void MOSFET::UpdateValueInput(Vector2 mp) { Component::UpdateValueInput(mp); }
std::string MOSFET::GetSpiceString() const {
    if (pins.size()<3 || pins[0].netNode<0 || pins[1].netNode<0 || pins[2].netNode<0) return "";
    std::string m = "MMOD_"+id;
    bool isP = (typeValue=="PMOS" || typeValue=="pmos");
    std::string pol = isP ? "PMOS" : "NMOS";
    std::string vto = (isP ? "-" : "") + CleanSpiceValue(vtoValue);
    return MakeSpiceId('M',id)+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" "+std::to_string(pins[2].netNode)+" "+std::to_string(pins[2].netNode)+" "+m
         +"\n.model "+m+" "+pol+"(LEVEL=1 VTO="+vto+" KP=0.5 LAMBDA=0.01)";
}