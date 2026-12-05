#pragma once
#include "Component.h"
class Transistor : public Component {
public:
    std::string betaValue = "150", typeValue = "NPN", editBetaBuffer, editTypeBuffer;
    bool isEditingBeta = false, isEditingType = false;
    Rectangle betaBox = {0,0,0,0}, typeBox = {0,0,0,0};
    Transistor(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};