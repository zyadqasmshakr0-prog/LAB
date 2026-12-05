#pragma once
#include "Component.h"
#include <string>

class Fuse : public Component {
public:
    bool stateChanged = false;

    Fuse(Vector2 pos, std::string compId, std::string compValue);
    void Draw() override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
    std::string GetSpiceString() const override;
};