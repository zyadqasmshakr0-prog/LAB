#include "LM317.h"

LM317::LM317(Vector2 pos, std::string compId, std::string compValue) {
    position = pos;
    id = compId;
    value = compValue;
    type = "LM317";
    unit = "";

    // 3 أطراف أساسية للمنظم
    pins.push_back(Pin("IN", {-30, -10}));   // 0
    pins.push_back(Pin("OUT", {30, -10}));   // 1
    pins.push_back(Pin("ADJ", {0, 30}));     // 2

    UpdatePinsWorldPositions();
}

void LM317::Draw() {
    Color col = isSelected ? RED : DARKGRAY;
    
    // رسم جسم المنظم
    DrawRectangleLinesEx({position.x - 20, position.y - 25, 40, 40}, 2.0f, col);
    
    // الأطراف
    DrawLineEx(pins[0].worldPosition, RotatePoint({-20, -10}), 2.0f, col);
    DrawLineEx(pins[1].worldPosition, RotatePoint({20, -10}), 2.0f, col);
    DrawLineEx(pins[2].worldPosition, RotatePoint({0, 15}), 2.0f, col);

    // كتابة أسماء الأطراف
    DrawText("IN", position.x - 16, position.y - 15, 10, GRAY);
    DrawText("OUT", position.x + 2, position.y - 15, 10, GRAY);
    DrawText("ADJ", position.x - 8, position.y + 3, 10, GRAY);

    for (int i = 0; i < 3; i++) DrawCircleV(pins[i].worldPosition, 3.0f, DARKBLUE);

    DrawText(id.c_str(), position.x - 10, position.y - 40, 12, DARKBLUE);

    Vector2 valPos = RotatePoint({-15, 20});
    valueBox = { valPos.x - 2, valPos.y - 2, 40, 14 };
    if (isEditingValue) {
        DrawRectangleRec(valueBox, LIGHTGRAY);
        DrawRectangleLinesEx(valueBox, 1.0f, RED);
        DrawText((editBuffer + "_").c_str(), valPos.x, valPos.y, 10, BLACK);
    } else {
        DrawText(value.c_str(), valPos.x, valPos.y, 10, ORANGE);
    }
}

void LM317::UpdateValueInput(Vector2 mouseWorldPos) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        isEditingValue = CheckCollisionPointRec(mouseWorldPos, valueBox);
        if(isEditingValue) editBuffer = value;
    }
    if (isEditingValue) {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= 32 && key <= 125) editBuffer += (char)key;
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && editBuffer.length() > 0) editBuffer.pop_back();
        if (IsKeyPressed(KEY_ENTER)) { value = editBuffer; isEditingValue = false; }
    }
}

std::string LM317::GetSpiceString() const {
    if (pins.size() == 3) {
        return "X" + id + " " + std::to_string(pins[0].netNode) + " " + 
               std::to_string(pins[2].netNode) + " " + std::to_string(pins[1].netNode) + " " + value;
    }
    return "";
}