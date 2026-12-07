#include "SpiceEngine.h"
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <iomanip>
#include <vector>
#include "../Libraries/ngspice/sharedspice.h"

static std::string lastSimulationOutput;
static std::mutex simOutputMutex;
static std::mutex ngspiceMutex;
static bool ngspiceInitialized = false;

static void AppendOutput(const std::string& text) {
    std::lock_guard<std::mutex> lock(simOutputMutex);
    lastSimulationOutput += text;
}
static int MySendChar(char* text, int, void*) { if (text) AppendOutput(std::string(text) + "\n"); return 0; }
static int MySendStat(char*, int, void*) { return 0; }
static int MyControlledExit(int, bool, bool, int, void*) { return 0; }
static int MySendInitData(pvecinfoall, int, void*) { return 0; }
static int MyBGThreadRunning(bool, int, void*) { return 0; }

static int MySendData(pvecvaluesall vdata, int, int, void*) {
    if (!vdata || !vdata->vecsa) return 0;
    std::ostringstream out;
    out << std::setprecision(10) << "TRAN_POINT ";
    bool hasAny = false;
    for (int i = 0; i < vdata->veccount; ++i) {
        pvecvalues v = vdata->vecsa[i];
        if (!v || !v->name) continue;
        out << v->name << "=" << v->creal << " ";
        hasAny = true;
    }
    if (hasAny) { out << "\n"; AppendOutput(out.str()); }
    return 0;
}

static bool InitializeNgspice() {
    if (ngspiceInitialized) return true;
    if (ngSpice_Init(MySendChar, MySendStat, MyControlledExit, MySendData, MySendInitData, MyBGThreadRunning, nullptr) != 0) {
        AppendOutput("SHST ERROR: ngSpice_Init failed.\n");
        return false;
    }
    ngspiceInitialized = true;
    return true;
}

void SpiceEngine::Run(const std::string& netlist) {
    std::lock_guard<std::mutex> engineLock(ngspiceMutex);
    { std::lock_guard<std::mutex> lock(simOutputMutex); lastSimulationOutput.clear(); }
    if (!InitializeNgspice()) return;

    ngSpice_Command(const_cast<char*>("destroy all"));
    ngSpice_Command(const_cast<char*>("remcirc"));

#if defined(PLATFORM_ANDROID)
    std::vector<std::vector<char>> buffers;
    std::istringstream iss(netlist);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        buffers.emplace_back(line.begin(), line.end());
        buffers.back().push_back('\0');
    }
    if (buffers.empty()) return;
    std::vector<char*> circ;
    circ.reserve(buffers.size() + 1);
    for (auto& b : buffers) circ.push_back(b.data());
    circ.push_back(nullptr);
    if (ngSpice_Circ(circ.data()) != 0) { AppendOutput("SHST ERROR: ngSpice_Circ failed.\n"); return; }
#else
    {
        std::ofstream f("circuit.cir", std::ios::out | std::ios::trunc);
        if (!f.is_open()) { AppendOutput("SHST ERROR: Could not write circuit.cir\n"); return; }
        f << netlist;
    }
    if (ngSpice_Command(const_cast<char*>("source circuit.cir")) != 0) { AppendOutput("SHST ERROR: source failed.\n"); return; }
#endif

    if (ngSpice_Command(const_cast<char*>("run")) != 0) { AppendOutput("SHST ERROR: run failed.\n"); return; }
}

std::string SpiceEngine::GetOutput() {
    std::lock_guard<std::mutex> lock(simOutputMutex);
    return lastSimulationOutput;
}