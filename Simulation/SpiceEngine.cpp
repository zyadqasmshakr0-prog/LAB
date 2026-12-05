#include "SpiceEngine.h"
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
    ngSpice_nospinit();
    ngSpice_nospiceinit();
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

    // تمرير الدائرة مباشرة عبر الذاكرة (يعمل على Android و Windows بدون كتابة ملفات)
    std::vector<std::string> lines;
    std::istringstream iss(netlist);
    std::string line;
    while (std::getline(iss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
    }
    while (!lines.empty() && lines.back().empty()) lines.pop_back();
    if (lines.empty() || lines.back() != ".end") lines.push_back(".end");

    std::vector<char*> circ;
    circ.reserve(lines.size() + 1);
    for (auto& l : lines) circ.push_back(const_cast<char*>(l.c_str()));
    circ.push_back(nullptr);

    if (ngSpice_Circ(circ.data()) != 0) { AppendOutput("SHST ERROR: ngSpice_Circ failed.\n"); return; }
    if (ngSpice_Command(const_cast<char*>("run")) != 0) { AppendOutput("SHST ERROR: run failed.\n"); return; }
}

std::string SpiceEngine::GetOutput() {
    std::lock_guard<std::mutex> lock(simOutputMutex);
    return lastSimulationOutput;
}