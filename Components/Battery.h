#pragma once
#include "Component.h"

class Battery : public Component {
public:
    std::string voltageValue = "12";
    std::string amperageValue = "2";
    std::string internalResistanceValue = "0.1";

    bool isEditingAmperage = false;
    bool isEditingResistance = false;
    std::string editAmperageBuffer = "";
    std::string editResistanceBuffer = "";

    Rectangle amperageBox{};
    Rectangle resistanceBox{};

    Battery(Vector2 pos, std::string compId, std::string compValue);

    void Draw() override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
    std::string GetSpiceString() const override;
};