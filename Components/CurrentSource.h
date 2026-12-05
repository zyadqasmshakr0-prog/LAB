#pragma once
#include "Component.h"
class CurrentSource : public Component {
public:
    CurrentSource(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
    std::string GetSpiceString() const override;
};