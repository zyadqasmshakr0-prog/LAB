#include "IC555.h"

IC555::IC555(Vector2 pos, std::string compId, std::string compValue)
{
    position = pos;
    id = compId;
    value = compValue;

    type = "IC555";
    unit = "";

    // ========================================================
    // ترتيب الأرجل الحقيقي لشريحة 555 - DIP-8
    //
    // 1 = GND
    // 2 = TRIG
    // 3 = OUT
    // 4 = RESET
    // 5 = CONTROL
    // 6 = THRESHOLD
    // 7 = DISCHARGE
    // 8 = VCC
    // ========================================================

    pins.push_back(Pin("GND (1)",    {-30, -30}));
    pins.push_back(Pin("TRIG (2)",   {-30, -10}));
    pins.push_back(Pin("OUT (3)",    {-30,  10}));
    pins.push_back(Pin("RESET (4)",  {-30,  30}));

    pins.push_back(Pin("CTRL (5)",   {30,  30}));
    pins.push_back(Pin("THR (6)",    {30,  10}));
    pins.push_back(Pin("DIS (7)",    {30, -10}));
    pins.push_back(Pin("VCC (8)",    {30, -30}));

    UpdatePinsWorldPositions();
}


// ============================================================
// DRAW
// ============================================================

void IC555::Draw()
{
    Color col = isSelected ? RED : DARKGRAY;

    // جسم الشريحة
    DrawRectangleLinesEx(
        {position.x - 25, position.y - 45, 50, 90},
        2.0f,
        col
    );

    // Notch
    DrawCircleSector(
        position,
        8.0f,
        180.0f,
        360.0f,
        16,
        col
    );

    DrawLineEx(
        {position.x - 25, position.y - 45},
        {position.x + 25, position.y - 45},
        2.0f,
        RAYWHITE
    );


    // ========================================================
    // الأرجل اليسرى
    // ========================================================

    DrawLineEx(
        pins[0].worldPosition,
        RotatePoint({-25, -30}),
        2.0f,
        col
    );

    DrawLineEx(
        pins[1].worldPosition,
        RotatePoint({-25, -10}),
        2.0f,
        col
    );

    DrawLineEx(
        pins[2].worldPosition,
        RotatePoint({-25, 10}),
        2.0f,
        col
    );

    DrawLineEx(
        pins[3].worldPosition,
        RotatePoint({-25, 30}),
        2.0f,
        col
    );


    // ========================================================
    // الأرجل اليمنى
    // ========================================================

    DrawLineEx(
        pins[4].worldPosition,
        RotatePoint({25, 30}),
        2.0f,
        col
    );

    DrawLineEx(
        pins[5].worldPosition,
        RotatePoint({25, 10}),
        2.0f,
        col
    );

    DrawLineEx(
        pins[6].worldPosition,
        RotatePoint({25, -10}),
        2.0f,
        col
    );

    DrawLineEx(
        pins[7].worldPosition,
        RotatePoint({25, -30}),
        2.0f,
        col
    );


    // ========================================================
    // أرقام الأرجل
    // ========================================================

    DrawText("1", position.x - 18, position.y - 35, 10, GRAY);
    DrawText("2", position.x - 18, position.y - 15, 10, GRAY);
    DrawText("3", position.x - 18, position.y + 5, 10, GRAY);
    DrawText("4", position.x - 18, position.y + 25, 10, GRAY);

    DrawText("5", position.x + 12, position.y + 25, 10, GRAY);
    DrawText("6", position.x + 12, position.y + 5, 10, GRAY);
    DrawText("7", position.x + 12, position.y - 15, 10, GRAY);
    DrawText("8", position.x + 12, position.y - 35, 10, GRAY);


    // ========================================================
    // نقاط التوصيل
    // ========================================================

    for (int i = 0; i < 8; i++)
    {
        DrawCircleV(
            pins[i].worldPosition,
            3.0f,
            DARKBLUE
        );
    }


    // ========================================================
    // اسم IC
    // ========================================================

    DrawText(
        id.c_str(),
        position.x - 10,
        position.y - 15,
        12,
        DARKBLUE
    );


    // ========================================================
    // خانة القيمة
    // ========================================================

    Vector2 valPos = RotatePoint({-15, 5});

    valueBox =
    {
        valPos.x - 2,
        valPos.y - 2,
        40,
        14
    };


    if (isEditingValue)
    {
        DrawRectangleRec(
            valueBox,
            LIGHTGRAY
        );

        DrawRectangleLinesEx(
            valueBox,
            1.0f,
            RED
        );

        std::string displayText =
            editBuffer + "_";

        DrawText(
            displayText.c_str(),
            valPos.x,
            valPos.y,
            10,
            BLACK
        );
    }
    else
    {
        DrawText(
            value.c_str(),
            valPos.x,
            valPos.y,
            10,
            ORANGE
        );
    }
}


// ============================================================
// VALUE INPUT
// ============================================================

void IC555::UpdateValueInput(Vector2 mouseWorldPos)
{
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(mouseWorldPos, valueBox))
        {
            isEditingValue = true;
            editBuffer = value;
        }
        else
        {
            isEditingValue = false;
        }
    }


    if (isEditingValue)
    {
        int key = GetCharPressed();

        while (key > 0)
        {
            if (key >= 32 && key <= 125)
            {
                editBuffer += static_cast<char>(key);
            }

            key = GetCharPressed();
        }


        if (
            IsKeyPressed(KEY_BACKSPACE) &&
            !editBuffer.empty()
        )
        {
            editBuffer.pop_back();
        }


        if (IsKeyPressed(KEY_ENTER))
        {
            value = editBuffer;
            isEditingValue = false;
        }
    }
}


// ============================================================
// SPICE NETLIST
// ============================================================

std::string IC555::GetSpiceString() const {
    // X[الاسم] [GND] [TRIG] [OUT] [RESET] [CTRL] [THRES] [DISCH] [VCC] 555
    std::string netlist = "X" + id + " ";
    
    // الطرف 1 = GND (pins[0])
    netlist += std::to_string(pins[0].netNode) + " ";
    
    // الطرف 2 = TRIG (pins[1])
    netlist += std::to_string(pins[1].netNode) + " ";
    
    // الطرف 3 = OUT (pins[2])
    netlist += std::to_string(pins[2].netNode) + " ";
    
    // الطرف 4 = RESET (pins[3])
    netlist += std::to_string(pins[3].netNode) + " ";
    
    // الطرف 5 = CTRL (pins[4])
    netlist += std::to_string(pins[4].netNode) + " ";
    
    // الطرف 6 = THRES (pins[5])
    netlist += std::to_string(pins[5].netNode) + " ";
    
    // الطرف 7 = DISCH (pins[6])
    netlist += std::to_string(pins[6].netNode) + " ";
    
    // الطرف 8 = VCC (pins[7])
    netlist += std::to_string(pins[7].netNode) + " ";
    
    // اسم النموذج الفرعي (يجب أن يطابق .subckt 555)
    netlist += "555";
    
    return netlist;
}