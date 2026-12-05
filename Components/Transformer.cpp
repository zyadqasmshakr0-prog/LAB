#include "Transformer.h"
#include "../Graphics/TextRenderer.h"

Transformer::Transformer(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; l1Value = "10mH"; l2Value = "10mH"; type = "Transformer"; unit = "K";
    pins.push_back(Pin("Pri+",{-40,-20})); pins.push_back(Pin("Pri-",{-40,20}));
    pins.push_back(Pin("Sec+",{ 40,-20})); pins.push_back(Pin("Sec-",{ 40,20}));
    UpdatePinsWorldPositions();
}
void Transformer::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(RotatePoint({-3,-24}), RotatePoint({-3,24}), 2.5f, th.textMuted);
    DrawSmoothLine(RotatePoint({ 3,-24}), RotatePoint({ 3,24}), 2.5f, th.textMuted);
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-16,-20}), 2.2f, th.compLead);
    DrawSmoothLine(pins[1].worldPosition, RotatePoint({-16, 20}), 2.2f, th.compLead);
    DrawSmoothLine(pins[2].worldPosition, RotatePoint({ 16,-20}), 2.2f, th.compLead);
    DrawSmoothLine(pins[3].worldPosition, RotatePoint({ 16, 20}), 2.2f, th.compLead);
    for (int i=0;i<4;++i) {
        DrawRotatedArc({-16.0f, -15.0f+i*10.0f}, 5.0f, -90.0f,  90.0f, 2.3f, col, 10);
        DrawRotatedArc({ 16.0f, -15.0f+i*10.0f}, 5.0f,  90.0f, 270.0f, 2.3f, col, 10);
    }
    DrawCircleV(RotatePoint({-22,-16}), 2.5f, ORANGE); DrawCircleV(RotatePoint({22,-16}), 2.5f, ORANGE);
    TextRenderer::Draw(id, position.x-14, position.y-42, 12.0f, th.accent);
    TextRenderer::Draw(l1Value + ":" + l2Value, position.x-30, position.y+28, 10.5f, ORANGE);
    for (int i=0;i<4;++i) DrawCircleV(pins[i].worldPosition, 3.8f, th.pinColor);
}
void Transformer::UpdateValueInput(Vector2 mp) { Component::UpdateValueInput(mp); }
std::string Transformer::GetSpiceString() const {
    if (pins.size()<4 || pins[0].netNode<0 || pins[1].netNode<0 || pins[2].netNode<0 || pins[3].netNode<0) return "";
    return "L1_"+id+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" "+CleanSpiceValue(l1Value)
         +"\nL2_"+id+" "+std::to_string(pins[2].netNode)+" "+std::to_string(pins[3].netNode)+" "+CleanSpiceValue(l2Value)
         +"\nK_"+id+" L1_"+id+" L2_"+id+" "+CleanSpiceValue(value);
}