#pragma once
#include "Component.h"
#include <string>

class Resistor : public Component {
public:
std::string GetSpiceString() const override;
    Resistor(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
    
};