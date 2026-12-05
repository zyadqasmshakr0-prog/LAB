#include "LM741.h"

LM741::LM741(Vector2 pos, std::string compId, std::string compValue) {
    position = pos;
    id = compId;
    value = compValue; // الافتراضي "LM741"
    type = "OpAmp";
    unit = "";

    // مكبر العمليات يحتاج 5 أطراف في المحاكاة
    pins.push_back(Pin("In+ (Non-Inv)", {-40, 15})); // 0
    pins.push_back(Pin("In- (Inv)", {-40, -15}));    // 1
    pins.push_back(Pin("V+", {0, -45}));             // 2
    pins.push_back(Pin("V-", {0, 45}));              // 3
    pins.push_back(Pin("Out", {40, 0}));             // 4

    UpdatePinsWorldPositions();
}

void LM741::Draw() {
    Color col = isSelected ? RED : DARKGRAY;
    
    // رسم المثلث الخاص بمكبر العمليات
    Vector2 p1 = RotatePoint({-20, -30});
    Vector2 p2 = RotatePoint({-20, 30});
    Vector2 p3 = RotatePoint({30, 0});
    
    DrawLineEx(p1, p2, 2.0f, col);
    DrawLineEx(p2, p3, 2.0f, col);
    DrawLineEx(p3, p1, 2.0f, col);

    // الأطراف
    DrawLineEx(pins[0].worldPosition, RotatePoint({-20, 15}), 2.0f, col); // In+
    DrawLineEx(pins[1].worldPosition, RotatePoint({-20, -15}), 2.0f, col); // In-
    DrawLineEx(pins[2].worldPosition, RotatePoint({0, -18}), 2.0f, col);  // V+
    DrawLineEx(pins[3].worldPosition, RotatePoint({0, 18}), 2.0f, col);   // V-
    DrawLineEx(pins[4].worldPosition, RotatePoint({30, 0}), 2.0f, col);   // Out

    // علامات الجمع والطرح
    DrawText("+", position.x - 15, position.y + 10, 10, col);
    DrawText("-", position.x - 15, position.y - 20, 15, col);

    for (int i = 0; i < 5; i++) DrawCircleV(pins[i].worldPosition, 3.0f, DARKBLUE);

    DrawText(id.c_str(), position.x - 5, position.y - 10, 12, DARKBLUE);

    Vector2 valPos = RotatePoint({-15, 35});
    valueBox = { valPos.x - 2, valPos.y - 2, 40, 14 };

    if (isEditingValue) {
        DrawRectangleRec(valueBox, LIGHTGRAY);
        DrawRectangleLinesEx(valueBox, 1.0f, RED);
        DrawText((editBuffer + "_").c_str(), valPos.x, valPos.y, 10, BLACK);
    } else {
        DrawText(value.c_str(), valPos.x, valPos.y, 10, ORANGE);
    }
}

void LM741::UpdateValueInput(Vector2 mouseWorldPos) {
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

std::string LM741::GetSpiceString() const {
    if (pins.size() == 5) {
        // ترتيب SPICE لمكبر العمليات غالباً: NonInv Inv V+ V- Out
        return "X" + id + " " + 
               std::to_string(pins[0].netNode) + " " + 
               std::to_string(pins[1].netNode) + " " + 
               std::to_string(pins[2].netNode) + " " + 
               std::to_string(pins[3].netNode) + " " + 
               std::to_string(pins[4].netNode) + " " + value;
    }
    return "";
}