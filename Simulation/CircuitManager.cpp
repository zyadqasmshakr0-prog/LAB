#include "CircuitManager.h"
#include "../Components/Switch.h"
#include "../Components/Fuse.h"
#include "../Components/VarResistor.h"
#include "../Components/ACSource.h"
#include "../Components/CurrentSource.h"
#include "../Components/ExtraComponents.h"
#include <cmath>
#include <algorithm>

void CircuitManager::ClearNodes() {
    for (auto& c : componentsReference)
        for (auto& p : c->GetPins()) { p.netNode = -1; p.isConnected = false; }
}

void CircuitManager::BuildNodes() {
    ClearNodes();
    int curNode = 1;
    for (auto& c : componentsReference) {
        for (auto& p : c->GetPins()) {
            if (p.netNode != -1) continue;
            p.netNode = curNode;
            std::vector<Pin*> group = {&p};
            for (size_t i = 0; i < group.size(); ++i) {
                Pin* cp = group[i];
                for (auto& w : wiresReference) {
                    if (!w.IsConnectedTo(cp)) continue;
                    cp->isConnected = true;
                    Pin* op = (w.connectedStartPin == cp) ? w.connectedEndPin : w.connectedStartPin;
                    if (op) {
                        op->isConnected = true;
                        if (op->netNode == -1) { op->netNode = curNode; group.push_back(op); }
                    }
                }
            }
            bool isGnd = false;
            for (Pin* gp : group)
                for (const auto& cc : componentsReference)
                    if (cc->type == "Ground") for (auto& x : cc->GetPins()) if (&x == gp) isGnd = true;
            if (isGnd) for (Pin* gp : group) gp->netNode = 0;
            else curNode++;
        }
    }
}

bool CircuitManager::ValidateCircuit(std::string& err, const std::vector<std::unique_ptr<Component>>& comps) {
    err.clear();
    if (comps.empty()) { err = "Workspace is empty!"; return false; }
    bool hasGnd = false; std::map<int,int> deg;
    for (const auto& c : comps) if (c->type == "Ground") hasGnd = true;
    if (!hasGnd) { err = "Missing Ground (GND)!"; return false; }
    for (const auto& c : comps) {
        int connCnt = 0;
        for (const auto& p : c->GetPins()) {
            if (p.isConnected) { connCnt++; if (p.netNode > 0) deg[p.netNode]++; }
            else if (c->type != "SPDTSwitch") { err = "Open pin '" + p.name + "' on " + c->GetId(); return false; }
        }
        if (c->type == "SPDTSwitch" && connCnt < 2) { err = "Connect at least 2 pins on " + c->GetId(); return false; }
        if ((c->type=="Battery" || c->type=="ACSource") && c->GetPins().size()>=2 && c->GetPins()[0].netNode == c->GetPins()[1].netNode) {
            err = "Short Circuit on " + c->GetId(); return false;
        }
    }
    for (const auto& c : comps)
        for (const auto& p : c->GetPins())
            if (p.isConnected && p.netNode > 0 && deg[p.netNode] < 2) { err = "Floating node on " + c->GetId(); return false; }
    return true;
}

void CircuitManager::StartPlayback(const std::vector<TransientPoint>& data) {
    transientData = data; currentSimTime = 0.0; currentFrameIndex = 0;
    if (!transientData.empty()) { maxTime = transientData.back().time; isPlaying = true; ApplyFrameToCircuit(transientData.front()); }
    else { maxTime = 0.0; isPlaying = false; }
}

void CircuitManager::StopPlayback() {
    isPlaying = false;
    for (auto& c : componentsReference) { c->showSimulationData = false; c->voltage = c->current = c->power = 0.0; }
    for (auto& w : wiresReference) { w.showSimulationData = false; w.voltage = w.current = 0.0; }
}

double CircuitManager::ComputeComponentCurrent(const Component* comp, const TransientPoint& frame, double dv) const {
    if (comp->type=="Ground" || comp->type=="VoltageProbe") return 0.0;
    if (comp->type=="Battery" || comp->type=="ACSource")
        return -ResultParser::GetFrameBranchCurrent(frame, Component::MakeSpiceId('V', comp->GetId()));
    if (comp->type=="CurrentSource") return Component::ParseSpiceNumber(comp->value);
    if (comp->type=="VarResistor") { auto* vr=dynamic_cast<const VarResistor*>(comp); return vr?(dv/vr->GetEffectiveResistance()):0.0; }
    if (comp->type=="Resistor") { double r=Component::ParseSpiceNumber(comp->value); return (r>1e-9)?(dv/r):0.0; }
    if (comp->type=="Lamp") { auto* lp=dynamic_cast<const Lamp*>(comp); return lp?(dv/(lp->isBurned?1e8:lp->GetResistance())):0.0; }
    if (comp->type=="Switch") { auto* s=dynamic_cast<const Switch*>(comp); return dv/((s&&s->isClosed)?0.001:1e8); }
    if (comp->type=="PushButton") { auto* b=dynamic_cast<const PushButton*>(comp); return dv/((b&&b->isPressed)?0.001:1e8); }
    if (comp->type=="Fuse") return dv/(comp->isBurned?1e8:0.001);
    if (comp->type=="Voltmeter") return dv / 1e8;
    if (comp->type=="Relay") { auto* rl=dynamic_cast<const Relay*>(comp); double r=rl?std::max(1.0,Component::ParseSpiceNumber(rl->coilRes)):100.0; return dv/r; }
    if (comp->type=="LED" || comp->type=="Diode" || comp->type=="ZenerDiode" || comp->type=="Capacitor" ||
        comp->type=="ElectrolyticCap" || comp->type=="Inductor" || comp->type=="DCMotor" || comp->type=="Ammeter")
        return ResultParser::GetFrameBranchCurrent(frame, "v_am_" + comp->GetId());
    return ResultParser::GetFrameBranchCurrent(frame, comp->GetId());
}

double CircuitManager::GetPinOutCurrent(const Pin* pin) const {
    if (!pin) return 0.0;
    for (const auto& c : componentsReference) {
        const auto& ps = c->GetPins();
        for (size_t i = 0; i < ps.size(); ++i) {
            if (&ps[i] != pin) continue;
            if (c->type=="Ground" || c->type=="VoltageProbe" || c->type=="Voltmeter") return 0.0;
            if (c->type=="Battery" || c->type=="ACSource" || c->type=="CurrentSource") return (i==0)?c->current:-c->current;
            return (i==0) ? -c->current : c->current;
        }
    }
    return 0.0;
}

void CircuitManager::ApplyFrameToCircuit(const TransientPoint& frame) {
    for (auto& c : componentsReference) {
        c->showSimulationData = true;
        const auto& ps = c->GetPins();
        int n0 = (ps.size()>0) ? ps[0].netNode : 0;
        int n1 = (ps.size()>1) ? ps[1].netNode : 0;
        double v0 = ResultParser::GetFrameNodeVoltage(frame, n0);
        double v1 = ResultParser::GetFrameNodeVoltage(frame, n1);
        double dv = (c->type == "VoltageProbe") ? v0 : (v0 - v1);
        c->voltage = (c->type == "Ground") ? 0.0 : dv;
        c->current = ComputeComponentCurrent(c.get(), frame, dv);
        c->power   = std::abs(c->voltage * c->current);
    }
    for (auto& w : wiresReference) {
        w.showSimulationData = true;
        int node = w.connectedStartPin ? w.connectedStartPin->netNode : (w.connectedEndPin ? w.connectedEndPin->netNode : -1);
        w.voltage = (node >= 0) ? ResultParser::GetFrameNodeVoltage(frame, node) : 0.0;
        double sOut = GetPinOutCurrent(w.connectedStartPin), eOut = GetPinOutCurrent(w.connectedEndPin);
        double as = std::abs(sOut), ae = std::abs(eOut);
        w.current = (as > 1e-7 && ae > 1e-7) ? std::min(as, ae) : std::max(as, ae);
        w.isFlowingForward = ((sOut - eOut) >= 0.0);
    }
}

void CircuitManager::Update(float dt) {
    if (!isPlaying || transientData.empty()) return;
    double speed = (maxTime > 0.0) ? (maxTime / 3.0) : 0.01;
    currentSimTime += dt * speed;
    if (currentSimTime > maxTime) currentSimTime = 0.0;
    size_t idx = 0;
    for (size_t i = 0; i + 1 < transientData.size(); ++i) {
        if (currentSimTime >= transientData[i].time && currentSimTime <= transientData[i+1].time) { idx = i; break; }
        idx = i + 1;
    }
    currentFrameIndex = idx;
    ApplyFrameToCircuit(transientData[idx]);
}

double CircuitManager::GetCurrentVoltage() { return transientData.empty() ? 0.0 : transientData[currentFrameIndex].voltage; }

std::vector<float> CircuitManager::GetNodeVoltageWaveform(int node) const {
    std::vector<float> w; if (transientData.empty()) return w;
    w.reserve(transientData.size());
    for (const auto& f : transientData) w.push_back((float)ResultParser::GetFrameNodeVoltage(f, node));
    return w;
}
std::vector<float> CircuitManager::GetComponentVoltageWaveform(const Component* c) const {
    std::vector<float> w; if (!c || transientData.empty()) return w;
    const auto& ps = c->GetPins();
    int n0 = (ps.size()>0)?ps[0].netNode:0, n1 = (ps.size()>1)?ps[1].netNode:0;
    w.reserve(transientData.size());
    for (const auto& f : transientData) w.push_back((float)(ResultParser::GetFrameNodeVoltage(f,n0) - ResultParser::GetFrameNodeVoltage(f,n1)));
    return w;
}
std::vector<float> CircuitManager::GetComponentCurrentWaveform(const Component* c) const {
    std::vector<float> w; if (!c || transientData.empty()) return w;
    const auto& ps = c->GetPins();
    int n0 = (ps.size()>0)?ps[0].netNode:0, n1 = (ps.size()>1)?ps[1].netNode:0;
    w.reserve(transientData.size());
    for (const auto& f : transientData) {
        double dv = ResultParser::GetFrameNodeVoltage(f,n0) - ResultParser::GetFrameNodeVoltage(f,n1);
        w.push_back((float)ComputeComponentCurrent(c, f, dv));
    }
    return w;
}
std::vector<float> CircuitManager::GetTimeAxisMs() const {
    std::vector<float> t; t.reserve(transientData.size());
    for (const auto& f : transientData) t.push_back((float)(f.time * 1000.0));
    return t;
}
std::vector<int> CircuitManager::GetActiveNodes() const {
    std::vector<int> nodes;
    if (transientData.empty()) return nodes;
    for (const auto& kv : transientData.front().nodeVoltages)
        if (kv.first > 0) nodes.push_back(kv.first);
    return nodes;
}