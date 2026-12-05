#pragma once
#include "Component.h"
#include <string>

class Capacitor : public Component {
public:
std::string GetSpiceString() const override;
    Capacitor(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
};