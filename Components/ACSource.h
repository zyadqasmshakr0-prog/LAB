#pragma once
#include "Component.h"
class ACSource : public Component {
public:
    std::string frequency = "60";
    std::string dcOffset  = "0";
    std::string waveType  = "SINE"; // SINE, SQUARE, TRIANGLE, SAWTOOTH
    ACSource(Vector2 pos, std::string compId, std::string compValue);
    void CycleWaveType();
    void Draw() override;
    std::string GetSpiceString() const override;
};