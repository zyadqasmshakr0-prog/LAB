#pragma once
#include "Component.h"
#include <string>

class Ground : public Component {
public:
std::string GetSpiceString() const override;
    Ground(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
};