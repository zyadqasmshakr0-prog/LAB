#pragma once
#include "Component.h"
class MOSFET : public Component {
public:
    std::string typeValue = "NMOS", vtoValue = "2.0", editTypeBuffer;
    bool isEditingType = false; Rectangle typeBox = {0,0,0,0};
    MOSFET(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};