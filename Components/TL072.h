#pragma once
#include "Component.h"
#include <string>

class TL072 : public Component {
public:
    bool isEditingValue = false;
    std::string editBuffer = "";
    Rectangle valueBox;

    TL072(Vector2 pos, std::string compId, std::string compValue);
    
    void Draw() override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
    std::string GetSpiceString() const override;
};