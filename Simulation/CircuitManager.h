#pragma once
#include <vector>
#include <memory>
#include <string>
#include <map>
#include "../Components/Component.h"
#include "../Components/wire.h"
#include "Resultparser.h"

class CircuitManager {
private:
    std::vector<std::unique_ptr<Component>>& componentsReference;
    std::vector<Wire>& wiresReference;
    std::vector<TransientPoint> transientData;
    double currentSimTime = 0.0, maxTime = 0.0;
    size_t currentFrameIndex = 0;
    bool isPlaying = false;

    void ApplyFrameToCircuit(const TransientPoint& frame);
    double ComputeComponentCurrent(const Component* comp, const TransientPoint& frame, double dv) const;
    double GetPinOutCurrent(const Pin* pin) const;

public:
    CircuitManager(std::vector<std::unique_ptr<Component>>& comps, std::vector<Wire>& wrs)
        : componentsReference(comps), wiresReference(wrs) {}

    void ClearNodes();
    void BuildNodes();
    bool ValidateCircuit(std::string& outError, const std::vector<std::unique_ptr<Component>>& components);
    void StartPlayback(const std::vector<TransientPoint>& data);
    void StopPlayback();
    void Update(float deltaTime);

    double GetCurrentVoltage();
    double GetCurrentSimTime() const { return currentSimTime; }
    double GetMaxSimTime() const { return maxTime; }
    bool IsPlaying() const { return isPlaying; }
    bool HasData() const { return !transientData.empty(); }

    std::vector<float> GetNodeVoltageWaveform(int node) const;
    std::vector<float> GetComponentVoltageWaveform(const Component* comp) const;
    std::vector<float> GetComponentCurrentWaveform(const Component* comp) const;
    std::vector<float> GetTimeAxisMs() const;
    std::vector<int> GetActiveNodes() const;
    float GetPlaybackProgress() const { return (maxTime > 0.0) ? (float)(currentSimTime / maxTime) : 0.0f; }
};