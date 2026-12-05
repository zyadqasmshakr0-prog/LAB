#include "Transistor.h"
#include "../Graphics/TextRenderer.h"

Transistor::Transistor(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Transistor"; unit = "";
    pins.push_back(Pin("Collector", {20,-40})); pins.push_back(Pin("Base", {-40,0})); pins.push_back(Pin("Emitter", {20,40}));
    UpdatePinsWorldPositions();
}
void Transistor::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawCircleV(position, 22.0f, Fade(col, isSelected ? 0.16f : 0.05f)); DrawCircleLinesV(position, 22.0f, col);
    DrawSmoothLine(pins[1].worldPosition, RotatePoint({-8,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-8,-13}), RotatePoint({-8,13}), 3.5f, col);
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({20,-16}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({20,-16}), RotatePoint({10,-16}), 2.2f, col);
    DrawSmoothLine(RotatePoint({-8,-5}),  RotatePoint({10,-16}), 2.4f, col);
    DrawSmoothLine(pins[2].worldPosition, RotatePoint({20,16}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({20,16}),  RotatePoint({10,16}), 2.2f, col);
    DrawSmoothLine(RotatePoint({-8,5}),   RotatePoint({10,16}), 2.4f, col);
    if (typeValue=="PNP"||typeValue=="pnp") DrawTriangle(RotatePoint({-3,8}),RotatePoint({5,9}),RotatePoint({1,16}),col);
    else DrawTriangle(RotatePoint({10,16}),RotatePoint({5,9}),RotatePoint({1,15}),col);
    TextRenderer::Draw(id, position.x-32, position.y-34, 12.0f, th.accent);
    TextRenderer::Draw(typeValue, position.x+26, position.y-6, 11.0f, ORANGE);
    for (int i=0;i<3;++i) DrawCircleV(pins[i].worldPosition, 3.8f, th.pinColor);
}
void Transistor::UpdateValueInput(Vector2 mp) { Component::UpdateValueInput(mp); }
std::string Transistor::GetSpiceString() const {
    if (pins.size()<3 || pins[0].netNode<0 || pins[1].netNode<0 || pins[2].netNode<0) return "";
    std::string m = "MOD_"+id, p = (typeValue=="PNP"||typeValue=="pnp")?"PNP":"NPN";
    return MakeSpiceId('Q',id)+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" "+std::to_string(pins[2].netNode)+" "+m+"\n.model "+m+" "+p+"(IS=1e-14 BF="+betaValue+" VAF=100)";
}