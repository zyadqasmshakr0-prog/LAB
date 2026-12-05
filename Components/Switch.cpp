#include "Switch.h"
#include "../Graphics/TextRenderer.h"

Switch::Switch(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Switch"; unit = ""; isClosed = false;
    currentEndPoint = {11.0f,-15.0f};
    pins.push_back(Pin("Pin1", {-20,0})); pins.push_back(Pin("Pin2", {20,0}));
    UpdatePinsWorldPositions();
}
void Switch::UpdateValueInput(Vector2 mp) {
    float dx = mp.x - position.x, dy = mp.y - position.y;
    if ((dx*dx + dy*dy) < 225.0f && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) isClosed = !isClosed;
}
void Switch::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-11,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({11,0}), pins[1].worldPosition, 2.2f, th.compLead);
    Vector2 tgt = isClosed ? Vector2{11.0f,0.0f} : Vector2{9.0f,-15.0f};
    currentEndPoint.x += (tgt.x - currentEndPoint.x) * 0.28f;
    currentEndPoint.y += (tgt.y - currentEndPoint.y) * 0.28f;
    DrawSmoothLine(RotatePoint({-11,0}), RotatePoint(currentEndPoint), 3.0f, isClosed ? Color{45,220,120,255} : col);
    DrawCircleV(RotatePoint({-11,0}), 3.5f, th.canvasBg); DrawCircleLinesV(RotatePoint({-11,0}), 3.5f, col);
    DrawCircleV(RotatePoint({ 11,0}), 3.5f, th.canvasBg); DrawCircleLinesV(RotatePoint({ 11,0}), 3.5f, col);
    Vector2 ip = RotatePoint({-12,-30}); TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    TextRenderer::Draw(isClosed ? TextRenderer::Tr("ON") : TextRenderer::Tr("OFF"), position.x-14, position.y+12, 11.0f, isClosed ? Color{45,220,120,255} : th.textMuted);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string Switch::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    return "R_"+id+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+(isClosed?" 0.001":" 100Meg");
}