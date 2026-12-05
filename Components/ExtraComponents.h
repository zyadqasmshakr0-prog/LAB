#pragma once
#include "Component.h"
#include <string>

class ElectrolyticCap : public Component {
public:
    std::string maxVoltage = "25";
    bool stateChanged = false;
    ElectrolyticCap(Vector2 pos, std::string cid, std::string val);
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};

class ZenerDiode : public Component {
public:
    ZenerDiode(Vector2 pos, std::string cid, std::string vzVal);
    void Draw() override; std::string GetSpiceString() const override;
};

class SPDTSwitch : public Component {
public:
    bool throwB = false, stateChanged = false;
    float anim = 0.0f;
    SPDTSwitch(Vector2 pos, std::string cid, std::string val);
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};

class PushButton : public Component {
public:
    bool isPressed = false, stateChanged = false;
    PushButton(Vector2 pos, std::string cid, std::string val);
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};

class Lamp : public Component {
public:
    std::string ratedPower = "6";
    bool stateChanged = false;
    Lamp(Vector2 pos, std::string cid, std::string ratedV);
    double GetResistance() const;
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};

class DCMotor : public Component {
public:
    std::string inductance = "5mH";
    float rotorAngle = 0.0f;
    DCMotor(Vector2 pos, std::string cid, std::string resVal);
    void Draw() override; std::string GetSpiceString() const override;
};

class Relay : public Component {
public:
    std::string coilRes = "100";
    bool energized = false;
    Relay(Vector2 pos, std::string cid, std::string coilV);
    void Draw() override; std::string GetSpiceString() const override;
};

class Voltmeter : public Component {
public:
    Voltmeter(Vector2 pos, std::string cid, std::string val);
    void Draw() override; std::string GetSpiceString() const override;
};

class Ammeter : public Component {
public:
    Ammeter(Vector2 pos, std::string cid, std::string val);
    void Draw() override; std::string GetSpiceString() const override;
};

class VoltageProbe : public Component {
public:
    int channel = 1; // 1..4
    bool stateChanged = false;
    VoltageProbe(Vector2 pos, std::string cid, int ch = 1);
    void CycleChannel();
    Color GetChannelColor() const;
    void Draw() override; void UpdateValueInput(Vector2 mp) override; std::string GetSpiceString() const override;
};