#pragma once
#include "../Libraries/raylib/raylib.h"
#include "../Components/Component.h"
#include "../Simulation/Resultparser.h" // تأكد من مطابقة اسم الملف لديك

class DrawCircuit {
public:
    // رسم الشبكة النقطية لمساحة العمل
    static void DrawGrid(int spacing, int gridSize);
    static void DrawComponentProperties(Component* selectedComp, double voltage);
    static void DrawComponentProperties(Component* selectedComp, const SimulationResults& results);
};
