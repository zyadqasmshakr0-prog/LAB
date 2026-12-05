#pragma once
#include "Component.h"
#include <string>

class LED : public Component {
public:
    bool isEmitting = false;
    bool stateChanged = false;
    // المتغيرات الكهربائية الحقيقية للمصباح
    std::string forwardVoltage = "2.0";   // Vf (Volts)
    std::string maxCurrentMa   = "30";    // Imax (mA)
    std::string seriesResistance = "10";  // Rs (Ohm)

    LED(Vector2 pos, std::string compId, std::string compValue);
    void CycleColor();
    void Draw() override;
    void UpdateValueInput(Vector2 mouseWorldPos) override;
    std::string GetSpiceString() const override;
};