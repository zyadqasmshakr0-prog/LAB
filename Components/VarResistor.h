#pragma once
#include "Component.h"
class VarResistor : public Component {
public:
    float wiperPercent = 50.0f;
    VarResistor(Vector2 pos, std::string compId, std::string compValue);
    double GetEffectiveResistance() const;
    void Draw() override;
    std::string GetSpiceString() const override;
};