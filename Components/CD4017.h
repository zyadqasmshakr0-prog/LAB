#pragma once
#include "Component.h"
#include <string>

class CD4017 : public Component {
public:
    bool isEditingValue = false;
    std::string editBuffer = "";
    Rectangle valueBox;

    CD4017(Vector2 pos, std::string compId, std::string compValue);
    
    void Draw() override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
    std::string GetSpiceString() const override;
};