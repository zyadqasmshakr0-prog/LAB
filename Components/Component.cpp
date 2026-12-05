#include "Component.h"
#include "../Graphics/TextRenderer.h"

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
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (CheckCollisionPointRec(mp, valueBox)) { isEditingValue = true; editBuffer = value; }
        else isEditingValue = false;
    }
    if (isEditingValue) {
        int k = GetCharPressed();
        while (k > 0) { if (k>=32 && k<=125 && editBuffer.size()<12) editBuffer += (char)k; k = GetCharPressed(); }
        if (IsKeyPressed(KEY_BACKSPACE) && !editBuffer.empty()) editBuffer.pop_back();
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) { if (!editBuffer.empty()) value = editBuffer; isEditingValue = false; }
        if (IsKeyPressed(KEY_ESCAPE)) isEditingValue = false;
    }
}