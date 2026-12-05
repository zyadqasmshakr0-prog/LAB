#include "Fuse.h"
#include "../Graphics/TextRenderer.h"

Fuse::Fuse(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = CleanSpiceValue(val); type = "Fuse"; unit = "A"; isBurned = false;
    pins.push_back(Pin("In", {-20,0})); pins.push_back(Pin("Out", {20,0}));
    UpdatePinsWorldPositions();
}
void Fuse::Draw() {
    const auto& th = TextRenderer::Theme();
    double maxA = ParseSpiceNumber(value); if (maxA <= 0) maxA = 1.0;
    if (showSimulationData && !isBurned && std::abs(current) >= maxA) { isBurned = true; stateChanged = true; }
    Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-15,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({15,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-15,-8}), RotatePoint({15,-8}), 1.8f, col);
    DrawSmoothLine(RotatePoint({15,-8}),  RotatePoint({15,8}),  3.5f, col);
    DrawSmoothLine(RotatePoint({15,8}),   RotatePoint({-15,8}), 1.8f, col);
    DrawSmoothLine(RotatePoint({-15,8}),  RotatePoint({-15,-8}),3.5f, col);
    if (isBurned) {
        DrawSmoothLine(RotatePoint({-14,0}), RotatePoint({-4,-4}), 2.2f, RED);
        DrawSmoothLine(RotatePoint({4,4}), RotatePoint({14,0}), 2.2f, RED);
        Rectangle fb = {position.x-22, position.y+14, 44, 18};
        DrawRectangleRounded(fb, 0.3f, 4, MAROON); TextRenderer::DrawCentered(TextRenderer::Tr("FIX"), fb, 11.0f, WHITE);
    } else {
        DrawRotatedArc({-6.5f,0}, 6.5f, 180, 360, 2.2f, {60,215,130,255}, 10);
        DrawRotatedArc({ 6.5f,0}, 6.5f,   0, 180, 2.2f, {60,215,130,255}, 10);
        TextRenderer::Draw(id, position.x-8, position.y-26, 12.0f, th.accent);
    }
    Vector2 vp = RotatePoint({-12, isBurned ? 34.0f : 12.0f}); valueBox = {vp.x-3, vp.y-2, 46, 16};
    if (isEditingValue) { DrawRectangleRounded(valueBox,0.2f,4,th.buttonHover); TextRenderer::Draw(editBuffer+"_",vp.x,vp.y,11.0f,th.textMain); }
    else TextRenderer::Draw(value+"A", vp.x, vp.y, 11.0f, {245,145,80,255});
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
void Fuse::UpdateValueInput(Vector2 mp) {
    stateChanged = false;
    if (isBurned && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mp, {position.x-22,position.y+14,44,18})) {
        isBurned = false; stateChanged = true; return;
    }
    Component::UpdateValueInput(mp);
    if (!isEditingValue && !value.empty()) value = CleanSpiceValue(value);
}
std::string Fuse::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    return "R_"+id+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+(isBurned?" 100Meg":" 0.001");
}