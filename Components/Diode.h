#pragma once
#include "Component.h"
#include <string>

class Diode : public Component {
public:
std::string GetSpiceString() const override;
    Diode(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
};