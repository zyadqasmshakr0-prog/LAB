#include "CurrentSource.h"
#include "../Graphics/TextRenderer.h"

CurrentSource::CurrentSource(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = CleanSpiceValue(val);
    type = "CurrentSource"; unit = "A";
    pins.push_back(Pin("Out+", {0,-40}));
    pins.push_back(Pin("In-",  {0, 40}));
    UpdatePinsWorldPositions();
}

void CurrentSource::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({0,-20}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({0,20}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawCircleV(position, 20.0f, Fade(col, isSelected ? 0.16f : 0.06f));
    DrawCircleLinesV(position, 20.0f, col);
    // سهم اتجاه التيار للأعلى (نحو Out+)
    DrawSmoothLine(RotatePoint({0, 11}), RotatePoint({0, -10}), 2.6f, ORANGE);
    DrawTriangle(RotatePoint({0,-13}), RotatePoint({-6,-4}), RotatePoint({6,-4}), ORANGE);

    TextRenderer::Draw(id, position.x - 42, position.y - 10, 12.0f, th.accent);
    TextRenderer::Draw(value + "A", position.x + 25, position.y - 7, 12.0f, ORANGE);
    DrawCircleV(pins[0].worldPosition, 4.0f, {235,80,80,255});
    DrawCircleV(pins[1].worldPosition, 4.0f, {85,155,245,255});
}

std::string CurrentSource::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    // في SPICE التيار يدخل من العقدة الأولى ويخرج من الثانية، لذا نضع Pin1 أولاً ليخرج التيار من Pin0 (Out+)
    return MakeSpiceId('I', id) + " " + std::to_string(pins[1].netNode) + " "
         + std::to_string(pins[0].netNode) + " DC " + CleanSpiceValue(value);
}