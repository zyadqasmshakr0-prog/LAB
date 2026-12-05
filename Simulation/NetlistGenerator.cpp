#include "NetlistGenerator.h"
#include <sstream>
#include <iostream>

std::string NetlistGenerator::Generate(
    const std::vector<std::unique_ptr<Component>>& components)
{
    std::stringstream net;

    net << "* SHST_GBT Professional SPICE Netlist (Discrete Core)\n";
    net << ".options rshunt=1e12 gmin=1e-12 reltol=0.005 abstol=1e-9\n\n";

    net << "* === DISCRETE DEVICE MODELS ===\n";
    net << ".model DMOD D(IS=2.52n RS=0.568 N=1.752 BV=100 IBV=100u)\n";
    net << ".model LEDMOD D(IS=1e-18 N=2.0 RS=10 BV=5 IBV=10u)\n";
    net << ".model QMOD NPN(IS=1e-14 BF=200 VAF=100 CJE=8p CJC=4p)\n";
    net << ".model PMOD PNP(IS=1e-14 BF=150 VAF=80 CJE=10p CJC=5p)\n\n";

    net << "* === CIRCUIT ELEMENTS ===\n";
    for (const auto& comp : components) {
        if (!comp) continue;
        std::string line = comp->GetSpiceString();
        if (!line.empty()) net << line << "\n";
    }

    net << "\n.tran 0.5m 50m uic\n";
    net << ".end\n";

    std::string finalStr = net.str();
    std::cout << "\n===== GENERATED NETLIST =====\n" << finalStr << "=============================\n";
    return finalStr;
}