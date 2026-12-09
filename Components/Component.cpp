#include "Component.h"
#include "../Graphics/TextRenderer.h"
#include "../UI/TouchKeyboard.h"

void Component::DrawSimulationData() {
    if (!showSimulationData || type == "Ground") return;
    power = std::abs(voltage * current);
    std::string vS = FormatUnit(voltage, "V"), iS = FormatUnit(current, "A");
    float x = position.x + 26.0f, y = position.y - 42.0f;
    float w = std::max(TextRenderer::Measure(vS, 11.0f), TextRenderer::Measure(iS, 11.0f)) + 12.0f;
    Rectangle pill = {x - 5.0f, y - 3.0f, w, 30.0f};
    DrawRectangleRounded(pill, 0.25f, 6, Fade({14,20,32,255}, 0.88f));
    DrawRectangleRoundedLines(pill, 0.25f, 6, 1.0f, {70,145,235,220});
    TextRenderer::Draw(vS, x, y, 11.0f, {105,240,155,255});
    TextRenderer::Draw(iS, x, y + 13.0f, 11.0f, {255,210,95,255});
}

void Component::UpdateValueInput(Vector2 mp) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mp, valueBox)) {
        TouchKeyboard::Open(id + " (" + type + ")", &value, [this]() {
            if (type == "Battery" || type == "Fuse") value = CleanSpiceValue(value);
            isBurned = false;
        });
    }
}