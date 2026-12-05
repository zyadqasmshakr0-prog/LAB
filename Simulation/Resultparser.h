#pragma once
#include <string>
#include <vector>
#include <map>

struct SimulationResults {
    std::map<int, double> nodeVoltages;
    std::map<std::string, double> elementCurrents;
};

struct TransientPoint {
    double time = 0.0;
    double voltage = 0.0;
    std::map<int, double> nodeVoltages;
    std::map<std::string, double> branchCurrents;
};

class ResultParser {
public:
    static SimulationResults ParseRawOutput(const std::string& rawData);
    static double GetNodeVoltage(const SimulationResults& results, int nodeIndex);
    static double GetElementCurrent(const SimulationResults& results, const std::string& elementId);

    static std::vector<TransientPoint> ParseTransientData(const std::string& rawOutput);
    static double GetFrameNodeVoltage(const TransientPoint& frame, int nodeIndex);
    static double GetFrameBranchCurrent(const TransientPoint& frame, const std::string& branchKey);
};