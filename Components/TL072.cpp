#include "TL072.h"

TL072::TL072(Vector2 pos, std::string compId, std::string compValue) {
    position = pos;
    id = compId;
    value = compValue; 
    type = "TL072";
    unit = "";

    // 8 أرجل
    pins.push_back(Pin("OUT1", {-30, -30})); 
    pins.push_back(Pin("IN1-", {-30, -10}));
    pins.push_back(Pin("IN1+", {-30, 10})); 
    pins.push_back(Pin("VCC-", {-30, 30})); 
    pins.push_back(Pin("IN2+", {30, 30}));  
    pins.push_back(Pin("IN2-", {30, 10}));  
    pins.push_back(Pin("OUT2", {30, -10})); 
    pins.push_back(Pin("VCC+", {30, -30})); 

    UpdatePinsWorldPositions();
}

void TL072::Draw() {
    Color col = isSelected ? RED : DARKGRAY;
    
    DrawRectangleLinesEx({position.x - 25, position.y - 45, 50, 90}, 2.0f, col);
    DrawCircleSector(position, 8.0f, 180.0f, 360.0f, 16, col);
    DrawLineEx({position.x - 25, position.y - 45}, {position.x + 25, position.y - 45}, 2.0f, RAYWHITE); 

    for (int i = 0; i < 4; i++) {
        DrawLineEx(pins[i].worldPosition, RotatePoint({-25, -30.0f + (i*20)}), 2.0f, col);
        DrawText(std::to_string(i + 1).c_str(), position.x - 18, position.y - 35 + (i*20), 10, GRAY);
    }
    for (int i = 4; i < 8; i++) {
        DrawLineEx(pins[i].worldPosition, RotatePoint({25, 30.0f - ((i-4)*20)}), 2.0f, col);
        DrawText(std::to_string(9 - (i-3)).c_str(), position.x + 12, position.y + 25 - ((i-4)*20), 10, GRAY);
    }
    for (int i = 0; i < 8; i++) DrawCircleV(pins[i].worldPosition, 3.0f, DARKBLUE);

    DrawText(id.c_str(), position.x - 10, position.y - 15, 12, DARKBLUE);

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

void TL072::UpdateValueInput(Vector2 mouseWorldPos) {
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

std::string TL072::GetSpiceString() const {
    if (pins.size() == 8) {
        std::string netlist = "X" + id;
        for (int i = 0; i < 8; i++) netlist += " " + std::to_string(pins[i].netNode);
        return netlist + " " + value;
    }
    return "";
}