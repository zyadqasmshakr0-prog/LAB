#include "IC74HC00.h"

IC74HC00::IC74HC00(Vector2 pos, std::string compId, std::string compValue) {
    position = pos;
    id = compId;
    value = compValue;
    type = "IC74HC00";
    unit = "";

    // 14 رجلاً (7 يمين، 7 يسار)
    for(int i=1; i<=7; i++) pins.push_back(Pin("P"+std::to_string(i), {-30, -70.0f + ((i-1)*20)}));
    for(int i=8; i<=14; i++) pins.push_back(Pin("P"+std::to_string(i), {30, 50.0f - ((i-8)*20)}));

    UpdatePinsWorldPositions();
}

void IC74HC00::Draw() {
    Color col = isSelected ? RED : DARKGRAY;
    
    // شريحة طويلة (DIP-14)
    DrawRectangleLinesEx({position.x - 25, position.y - 85, 50, 150}, 2.0f, col);
    DrawCircleSector(position, 8.0f, 180.0f, 360.0f, 16, col);
    DrawLineEx({position.x - 25, position.y - 85}, {position.x + 25, position.y - 85}, 2.0f, RAYWHITE); 

    for (int i = 0; i < 7; i++) {
        DrawLineEx(pins[i].worldPosition, RotatePoint({-25, -70.0f + (i*20)}), 2.0f, col);
        DrawText(std::to_string(i + 1).c_str(), position.x - 18, position.y - 75 + (i*20), 10, GRAY);
    }
    for (int i = 7; i < 14; i++) {
        DrawLineEx(pins[i].worldPosition, RotatePoint({25, 50.0f - ((i-7)*20)}), 2.0f, col);
        DrawText(std::to_string(14 - (i-7)).c_str(), position.x + 8, position.y + 45 - ((i-7)*20), 10, GRAY);
    }
    for (int i = 0; i < 14; i++) DrawCircleV(pins[i].worldPosition, 3.0f, DARKBLUE);

    DrawText(id.c_str(), position.x - 12, position.y - 15, 12, DARKBLUE);

    Vector2 valPos = RotatePoint({-15, 5});
    valueBox = { valPos.x - 2, valPos.y - 2, 40, 14 };
    if (isEditingValue) {
        DrawRectangleRec(valueBox, LIGHTGRAY);
        DrawRectangleLinesEx(valueBox, 1.0f, RED);
        DrawText((editBuffer + "_").c_str(), valPos.x, valPos.y, 10, BLACK);
    } else {
        DrawText(value.c_str(), valPos.x, valPos.y, 10, ORANGE);
    }
}

void IC74HC00::UpdateValueInput(Vector2 mouseWorldPos) {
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

std::string IC74HC00::GetSpiceString() const {
    if (pins.size() == 14) {
        std::string netlist = "X" + id;
        for (int i = 0; i < 14; i++) netlist += " " + std::to_string(pins[i].netNode);
        return netlist + " " + value;
    }
    return "";
}