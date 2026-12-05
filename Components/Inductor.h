#pragma once
#include "Component.h"
#include <string>

class Inductor : public Component {
public:
std::string GetSpiceString() const override;
    Inductor(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
};