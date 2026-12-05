#include "CD4017.h"

CD4017::CD4017(Vector2 pos, std::string compId, std::string compValue) {
    position = pos;
    id = compId;
    value = compValue;
    type = "CD4017";
    unit = "";

    // 8 أرجل على اليسار (من 1 إلى 8) نزولاً
    pins.push_back(Pin("Q5 (1)", {-30, -70}));
    pins.push_back(Pin("Q1 (2)", {-30, -50}));
    pins.push_back(Pin("Q0 (3)", {-30, -30}));
    pins.push_back(Pin("Q2 (4)", {-30, -10}));
    pins.push_back(Pin("Q6 (5)", {-30, 10}));
    pins.push_back(Pin("Q7 (6)", {-30, 30}));
    pins.push_back(Pin("Q3 (7)", {-30, 50}));
    pins.push_back(Pin("GND (8)", {-30, 70}));

    // 8 أرجل على اليمين (من 9 إلى 16) صعوداً
    pins.push_back(Pin("Q8 (9)", {30, 70}));
    pins.push_back(Pin("Q4 (10)", {30, 50}));
    pins.push_back(Pin("CO (11)", {30, 30}));
    pins.push_back(Pin("RST (12)", {30, 10}));
    pins.push_back(Pin("EN (13)", {30, -10}));
    pins.push_back(Pin("CLK (14)", {30, -30}));
    pins.push_back(Pin("RST (15)", {30, -50}));
    pins.push_back(Pin("VDD (16)", {30, -70}));

    UpdatePinsWorldPositions();
}

void CD4017::Draw() {
    Color col = isSelected ? RED : DARKGRAY;
    
    // رسم جسم الشريحة الطويل
    DrawRectangleLinesEx({position.x - 25, position.y - 85, 50, 170}, 2.0f, col);
    DrawCircleSector(position, 8.0f, 180.0f, 360.0f, 16, col);
    DrawLineEx({position.x - 25, position.y - 85}, {position.x + 25, position.y - 85}, 2.0f, RAYWHITE); 

    // رسم الأرجل
    for (int i = 0; i < 8; i++) {
        // اليسار
        DrawLineEx(pins[i].worldPosition, RotatePoint({-25, -70.0f + (i * 20.0f)}), 2.0f, col);
        DrawText(std::to_string(i + 1).c_str(), position.x - 18, position.y - 75 + (i * 20), 10, GRAY);
        // اليمين
        DrawLineEx(pins[i + 8].worldPosition, RotatePoint({25, 70.0f - (i * 20.0f)}), 2.0f, col);
        DrawText(std::to_string(i + 9).c_str(), position.x + 8, position.y + 65 - (i * 20), 10, GRAY);
    }

    for (int i = 0; i < 16; i++) {
        DrawCircleV(pins[i].worldPosition, 3.0f, DARKBLUE);
    }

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

void CD4017::UpdateValueInput(Vector2 mouseWorldPos) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        isEditingValue = CheckCollisionPointRec(mouseWorldPos, valueBox);
        if(isEditingValue) editBuffer = value;
    }
    if (isEditingValue) {
        int key = GetCharPressed();
        while (key > 0) {
            if ((key >= 32) && (key <= 125)) editBuffer += (char)key;
            key = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && editBuffer.length() > 0) editBuffer.pop_back();
        if (IsKeyPressed(KEY_ENTER)) { value = editBuffer; isEditingValue = false; }
    }
}

std::string CD4017::GetSpiceString() const {
    if (pins.size() == 16) {
        std::string netlist = "X" + id;
        for (int i = 0; i < 16; i++) netlist += " " + std::to_string(pins[i].netNode);
        return netlist + " " + value;
    }
    return "";
}