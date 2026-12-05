#include "DrawCircuit.h"
#include "DrawCircuit.h"
#include "../Components/Component.h"
#include "../Simulation/ResultParser.h"
#include "../Components/Battery.h"
#include "../Components/Resistor.h"
#include "../Components/Capacitor.h"
#include "../Components/Inductor.h"
#include "../Components/Diode.h"
#include "../Components/LED.h"
#include "../Components/Switch.h"
#include "../Components/Ground.h"
#include "../Components/Fuse.h"
#include "../Components/CD4017.h"
#include "../Components/IC555.h"
#include "../Components/IC74HC00.h"
#include "../Components/LM317.h"
#include "../Components/LM741.h"
#include "../Components/MOSFET.h"
#include "../Components/TL072.h"
#include "../Components/Transformer.h"
#include "../Components/Transistor.h"
void DrawCircuit::DrawComponentProperties(Component* selectedComp, const SimulationResults& results) {
    if (!selectedComp) return;

    std::string name = selectedComp->GetId();
    std::string valueStr = selectedComp->GetValue();

    // إحداثيات ومقاس لوحة الخصائص على الشاشة
    int x = 1000;
    int y = 200;
    int width = 440;
    int height = 450;
    DrawRectangle(x, y, width, height, Fade(DARKGRAY, 0.85f));
    DrawRectangleLines(x, y, width, height, WHITE);


   int textY = y + 50; // متغير للتحكم بمكان الكتابة عمودياً داخل اللوحة
    std::string valStr = selectedComp->GetValue(); // جلب القيمة الأصلية للعنصر

    // --- 1. جلب بيانات المحاكاة (التيار والقدرة) مسبقاً لتوفير الأسطر ---
    // جلب التيار والقدرة مباشرة من العنصر (تم حسابها مسبقاً في Update)
    double current = selectedComp->current;
    double power = selectedComp->power;
    // --- 2. فحص نوع العنصر المختار وطباعة خصائصه بذكاء ---
    
    if (dynamic_cast<Battery*>(selectedComp)) {
        DrawText("Type: Battery (DC)", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Set Voltage: %s V", valStr.c_str()), x + 15, textY, 16, GREEN);
        textY += 30;
        DrawText(TextFormat("Current: %.4f A", current), x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Power: %.4f W", power), x + 15, textY, 16, LIGHTGRAY);
    }
    else if (dynamic_cast<Resistor*>(selectedComp)) {
        DrawText("Type: Resistor", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Resistance: %s Ohm", valStr.c_str()), x + 15, textY, 16, GREEN);
        textY += 30;
        DrawText(TextFormat("Current: %.4f A", current), x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Power: %.4f W", power), x + 15, textY, 16, LIGHTGRAY);
    }
    else if (dynamic_cast<Capacitor*>(selectedComp)) {
        DrawText("Type: Capacitor", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Capacitance: %s F", valStr.c_str()), x + 15, textY, 16, GREEN);
        textY += 30;
        DrawText(TextFormat("Current: %.4f A", current), x + 15, textY, 16, LIGHTGRAY);
    }
    else if (dynamic_cast<Inductor*>(selectedComp)) {
        DrawText("Type: Inductor", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Inductance: %s H", valStr.c_str()), x + 15, textY, 16, GREEN);
        textY += 30;
        DrawText(TextFormat("Current: %.4f A", current), x + 15, textY, 16, LIGHTGRAY);
    }
    else if (dynamic_cast<Diode*>(selectedComp) || dynamic_cast<LED*>(selectedComp)) {
        DrawText("Type: Diode / LED", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Model: %s", valStr.c_str()), x + 15, textY, 16, GREEN);
        textY += 30;
        DrawText(TextFormat("Current: %.4f A", current), x + 15, textY, 16, LIGHTGRAY);
    }
    else if (dynamic_cast<Switch*>(selectedComp)) {
        DrawText("Type: Switch", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("State: %s", valStr.c_str()), x + 15, textY, 16, GREEN);
        textY += 30;
        DrawText(TextFormat("Current: %.4f A", current), x + 15, textY, 16, LIGHTGRAY);
    }
    else if (dynamic_cast<Ground*>(selectedComp)) {
        DrawText("Type: Ground", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText("Voltage: 0.0 V (Ref)", x + 15, textY, 16, GREEN);
    }
    else {
        DrawText("Type: Standard Component", x + 15, textY, 16, LIGHTGRAY);
        textY += 30;
        DrawText(TextFormat("Value: %s", valStr.c_str()), x + 15, textY, 16, GREEN);
    }
} // نهاية الدالة