#pragma once
#include "Component.h"
#include <string>

class LM317 : public Component {
public:
    bool isEditingValue = false;
    std::string editBuffer = "";
    Rectangle valueBox;

    LM317(Vector2 pos, std::string compId, std::string compValue);
    
    void Draw() override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
    std::string GetSpiceString() const override;
};