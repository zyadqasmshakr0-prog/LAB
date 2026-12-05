#pragma once
#include "Component.h"
#include <string>

class Switch : public Component {
public:
    bool isClosed; // متغير لحفظ حالة المفتاح
Vector2 currentEndPoint = {8.0f, -15.0f}; // نقطة نهاية العمود المتحرك
    Switch(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
    std::string GetSpiceString() const override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
};