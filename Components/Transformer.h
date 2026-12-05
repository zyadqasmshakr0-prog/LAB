#pragma once
#include "Component.h"
class Transformer : public Component {
public:
    std::string l1Value = "10mH", l2Value = "10mH";
    Transformer(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};