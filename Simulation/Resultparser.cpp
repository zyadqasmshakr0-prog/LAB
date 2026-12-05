#include "Resultparser.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>

static std::string Trim(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && std::isspace((unsigned char)s[a])) ++a;
    size_t b = s.size();
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

static std::string ToLower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

static bool ParseKeyValue(const std::string& tok, std::string& key, double& val) {
    size_t eq = tok.find('=');
    if (eq == std::string::npos) return false;
    key = ToLower(Trim(tok.substr(0, eq)));
    std::string vStr = Trim(tok.substr(eq + 1));
    if (key.empty() || vStr.empty()) return false;
    char* end = nullptr;
    val = std::strtod(vStr.c_str(), &end);
    return (end != vStr.c_str() && *end == '\0');
}

static bool ExtractNumericNode(const std::string& key, int& nodeOut) {
    // ظٹط¯ط¹ظ… v(1) ط£ظˆ 1
    std::string num;
    if (key.size() >= 4 && key[0] == 'v' && key[1] == '(' && key.back() == ')') {
        num = key.substr(2, key.size() - 3);
    } else if (!key.empty() && std::isdigit((unsigned char)key[0])) {
        num = key;
    } else {
        return false;
    }
    for (char c : num) if (!std::isdigit((unsigned char)c)) return false;
    try {
        nodeOut = std::stoi(num);
        return true;
    } catch (...) {
        return false;
    }
}

std::vector<TransientPoint> ResultParser::ParseTransientData(const std::string& rawOutput) {
    std::vector<TransientPoint> frames;
    std::istringstream stream(rawOutput);
    std::string line;

    while (std::getline(stream, line)) {
        line = Trim(line);
        if (line.rfind("TRAN_POINT", 0) != 0) continue;

        std::istringstream ss(line);
        std::string tag, tok;
        ss >> tag;

        TransientPoint frame;
        frame.nodeVoltages[0] = 0.0;
        bool hasTime = false;

        while (ss >> tok) {
            std::string key;
            double val = 0.0;
            if (!ParseKeyValue(tok, key, val)) continue;

            if (key == "time") {
                frame.time = val;
                hasTime = true;
            } else if (key.find("#branch") != std::string::npos) {
                frame.branchCurrents[key] = val;
            } else {
                int node = -1;
                if (ExtractNumericNode(key, node)) {
                    frame.nodeVoltages[node] = val;
                    if (node == 1) frame.voltage = val;
                }
            }
        }

        if (hasTime) {
            frames.push_back(std::move(frame));
        }
    }

    std::cout << "[ResultParser] Parsed transient frames: " << frames.size() << "\n";
    return frames;
}

SimulationResults ResultParser::ParseRawOutput(const std::string& rawData) {
    SimulationResults res;
    res.nodeVoltages[0] = 0.0;
    auto frames = ParseTransientData(rawData);
    if (!frames.empty()) {
        res.nodeVoltages = frames.back().nodeVoltages;
        res.elementCurrents = frames.back().branchCurrents;
    }
    res.nodeVoltages[0] = 0.0;
    return res;
}

double ResultParser::GetNodeVoltage(const SimulationResults& results, int nodeIndex) {
    if (nodeIndex <= 0) return 0.0;
    auto it = results.nodeVoltages.find(nodeIndex);
    return (it != results.nodeVoltages.end()) ? it->second : 0.0;
}

double ResultParser::GetFrameNodeVoltage(const TransientPoint& frame, int nodeIndex) {
    if (nodeIndex <= 0) return 0.0;
    auto it = frame.nodeVoltages.find(nodeIndex);
    return (it != frame.nodeVoltages.end()) ? it->second : 0.0;
}

double ResultParser::GetFrameBranchCurrent(const TransientPoint& frame, const std::string& branchKey) {
    std::string k = ToLower(Trim(branchKey));
    auto it = frame.branchCurrents.find(k);
    if (it != frame.branchCurrents.end()) return it->second;
    it = frame.branchCurrents.find(k + "#branch");
    if (it != frame.branchCurrents.end()) return it->second;
    return 0.0;
}

double ResultParser::GetElementCurrent(const SimulationResults& results, const std::string& elementId) {
    std::string k = ToLower(Trim(elementId));
    auto it = results.elementCurrents.find(k + "#branch");
    if (it != results.elementCurrents.end()) return it->second;
    it = results.elementCurrents.find("v_am_" + k + "#branch");
    if (it != results.elementCurrents.end()) return it->second;
    return 0.0;
}