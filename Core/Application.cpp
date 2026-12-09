#include "Application.h"
#include "../Graphics/TextRenderer.h"
#include "../UI/TouchKeyboard.h"
#include "../Components/Resistor.h"
#include "../Components/VarResistor.h"
#include "../Components/Battery.h"
#include "../Components/ACSource.h"
#include "../Components/CurrentSource.h"
#include "../Components/LED.h"
#include "../Components/Diode.h"
#include "../Components/Capacitor.h"
#include "../Components/Inductor.h"
#include "../Components/Switch.h"
#include "../Components/Ground.h"
#include "../Components/Fuse.h"
#include "../Components/Transistor.h"
#include "../Components/MOSFET.h"
#include "../Components/Transformer.h"
#include "../Components/ExtraComponents.h"
#include "../Simulation/NetlistGenerator.h"
#include "../Simulation/SpiceEngine.h"
#include "../Simulation/Resultparser.h"
#include <algorithm>
#include <cmath>
#include <map>

static const float LONG_PRESS_SEC    = 0.26f;
static const float GRID_STEP         = 20.0f;
static const float MIN_COMP_DIST     = 60.0f; // 3 grid squares (3 * 20px)
static const float PIN_TOUCH_RADIUS  = 8.0f;  // <1mm direct touch on pin
static const float COMP_TOUCH_RADIUS = 28.0f; // ~4mm circular touch zone (28+28 < 60)

Application::Application(int w, int h, const char* t) : windowWidth(w), windowHeight(h), windowTitle(t) {}
Application::~Application() { if (!workspaceComponents.empty()) ProjectManager::SaveSnapshotToFile("LastSession", CaptureSnapshot()); TextRenderer::Shutdown(); delete circuitManager; delete wsCamera; CloseWindow(); }

void Application::Init() {
#if defined(PLATFORM_ANDROID)
    SetConfigFlags(0);
    InitWindow(0, 0, windowTitle);
    showScopes = false;
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1100, 680, windowTitle);
    MaximizeWindow();
    if (FileExists("image.jpg")) { Image ic = LoadImage("image.jpg"); SetWindowIcon(ic); UnloadImage(ic); }
#endif
    SetExitKey(KEY_NULL); SetTargetFPS(60);
    TextRenderer::Init();
    wsCamera = new WorkspaceCamera(GetScreenWidth(), GetScreenHeight());
    circuitManager = new CircuitManager(workspaceComponents, wires);
}

Vector2 Application::SnapToGrid(Vector2 p, float g) { return {std::round(p.x/g)*g, std::round(p.y/g)*g}; }

bool Application::IsAnyComponentEditing() const {
    if (TouchKeyboard::isOpen || propertiesPanel.IsEditingText()) return true;
    for (const auto& c : workspaceComponents) if (c->isEditingValue) return true;
    return false;
}

bool Application::IsMouseInWorkspace() const {
    if (professionalUI.IsMouseOverDropdown()) return false;
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    int leftW = showSidebar ? 265 : 0, rightW = showInspector ? 350 : 0;
    int scopeH = propertiesPanel.GetScopeHeight(showScopes);
    Vector2 m = GetMousePosition();
    return m.x > leftW && m.x < (sw - rightW) && m.y > 64 && m.y < (sh - 34 - scopeH);
}

bool Application::IsPositionClear(Vector2 pos, const Component* ignore) const {
    for (const auto& c : workspaceComponents) {
        if (c.get() == ignore) continue;
        Vector2 op = c->GetPosition();
        if (std::hypot(pos.x - op.x, pos.y - op.y) < (MIN_COMP_DIST - 0.5f)) return false;
    }
    return true;
}

Vector2 Application::ClampToMinSpacing(Vector2 desired, const Component* ignore) const {
    Vector2 p = desired;
    for (int iter = 0; iter < 5; ++iter) {
        for (const auto& c : workspaceComponents) {
            if (c.get() == ignore) continue;
            Vector2 op = c->GetPosition();
            float dx = p.x - op.x, dy = p.y - op.y;
            float d = std::hypot(dx, dy);
            if (d < MIN_COMP_DIST) {
                if (d < 0.001f) { dx = 1.0f; dy = 0.0f; d = 1.0f; }
                p.x = op.x + (dx / d) * MIN_COMP_DIST;
                p.y = op.y + (dy / d) * MIN_COMP_DIST;
            }
        }
    }
    return p;
}

Vector2 Application::FindNearestFreeGridPos(Vector2 desired, const Component* ignore) const {
    Vector2 base = SnapToGrid(desired, GRID_STEP);
    if (IsPositionClear(base, ignore)) return base;
    Vector2 best = base;
    float bestD = 1e9f;
    for (int r = 1; r <= 18; ++r) {
        bool foundInRing = false;
        for (int gx = -r; gx <= r; ++gx) {
            for (int gy = -r; gy <= r; ++gy) {
                if (std::abs(gx) != r && std::abs(gy) != r) continue;
                Vector2 cand = { base.x + gx * GRID_STEP, base.y + gy * GRID_STEP };
                if (IsPositionClear(cand, ignore)) {
                    float d = std::hypot(cand.x - desired.x, cand.y - desired.y);
                    if (d < bestD) { bestD = d; best = cand; foundInRing = true; }
                }
            }
        }
        if (foundInRing) return best;
    }
    return best;
}

Pin* Application::FindClosestPin(Vector2 mw, float maxDist) const {
    Pin* best = nullptr;
    float bestD2 = maxDist * maxDist;
    for (const auto& c : workspaceComponents) {
        auto& ps = const_cast<Component*>(c.get())->GetPins();
        for (auto& p : ps) {
            float dx = mw.x - p.worldPosition.x, dy = mw.y - p.worldPosition.y;
            float d2 = dx*dx + dy*dy;
            if (d2 < bestD2) { bestD2 = d2; best = &p; }
        }
    }
    return best;
}

CircuitSnapshot Application::CaptureSnapshot() const {
    CircuitSnapshot snap;
    snap.nextNum = nextComponentNumber;
    std::map<const Pin*, std::pair<int,int>> pinMap;
    for (int ci = 0; ci < (int)workspaceComponents.size(); ++ci) {
        const Component* c = workspaceComponents[ci].get();
        CompSnapshot cs;
        cs.type = c->type; cs.id = c->GetId(); cs.value = c->value;
        cs.pos = c->GetPosition(); cs.rot = c->GetRotation();
        if (auto* b = dynamic_cast<const Battery*>(c))        { cs.e1 = b->amperageValue; cs.e2 = b->internalResistanceValue; }
        else if (auto* a = dynamic_cast<const ACSource*>(c))  { cs.e1 = a->frequency; cs.e2 = a->dcOffset; cs.e3 = a->waveType; }
        else if (auto* l = dynamic_cast<const LED*>(c))       { cs.e1 = l->forwardVoltage; cs.e2 = l->maxCurrentMa; cs.e3 = l->seriesResistance; }
        else if (auto* vr = dynamic_cast<const VarResistor*>(c)) { cs.fVal = vr->wiperPercent; }
        else if (auto* sw = dynamic_cast<const Switch*>(c))   { cs.bVal = sw->isClosed; }
        else if (auto* sp = dynamic_cast<const SPDTSwitch*>(c)) { cs.bVal = sp->throwB; }
        else if (auto* t = dynamic_cast<const Transistor*>(c)){ cs.e1 = t->betaValue; cs.e2 = t->typeValue; }
        else if (auto* m = dynamic_cast<const MOSFET*>(c))    { cs.e1 = m->vtoValue; cs.e2 = m->typeValue; }
        else if (auto* tr = dynamic_cast<const Transformer*>(c)) { cs.e1 = tr->l1Value; cs.e2 = tr->l2Value; }
        else if (auto* ec = dynamic_cast<const ElectrolyticCap*>(c)) { cs.e1 = ec->maxVoltage; }
        else if (auto* lp = dynamic_cast<const Lamp*>(c))     { cs.e1 = lp->ratedPower; }
        else if (auto* dm = dynamic_cast<const DCMotor*>(c))  { cs.e1 = dm->inductance; }
        else if (auto* rl = dynamic_cast<const Relay*>(c))    { cs.e1 = rl->coilRes; }
        else if (auto* vp = dynamic_cast<const VoltageProbe*>(c)) { cs.iVal = vp->channel; }
        snap.comps.push_back(cs);
        const auto& ps = c->GetPins();
        for (int pi = 0; pi < (int)ps.size(); ++pi) pinMap[&ps[pi]] = {ci, pi};
    }
    for (const auto& w : wires) {
        auto it1 = pinMap.find(w.connectedStartPin);
        auto it2 = pinMap.find(w.connectedEndPin);
        if (it1 != pinMap.end() && it2 != pinMap.end()) {
            snap.wires.push_back({it1->second.first, it1->second.second, it2->second.first, it2->second.second, w.waypoints});
        }
    }
    return snap;
}

void Application::RestoreSnapshot(const CircuitSnapshot& snap) {
    StopSimulation();
    wires.clear(); workspaceComponents.clear();
    selectedComponent = nullptr; holdingComponent = nullptr;
    isDrawingWire = isDraggingComponent = isPanningEmpty = false;
    wireStartPin = nullptr; currentWireWaypoints.clear();
    propertiesPanel.Clear();
    nextComponentNumber = snap.nextNum;

    for (const auto& cs : snap.comps) {
        std::unique_ptr<Component> c;
        if      (cs.type=="Resistor")        c = std::make_unique<Resistor>(cs.pos, cs.id, cs.value);
        else if (cs.type=="VarResistor")     { auto x=std::make_unique<VarResistor>(cs.pos,cs.id,cs.value); x->wiperPercent=cs.fVal; c=std::move(x); }
        else if (cs.type=="Battery")         { auto x=std::make_unique<Battery>(cs.pos,cs.id,cs.value); x->amperageValue=cs.e1; x->internalResistanceValue=cs.e2; c=std::move(x); }
        else if (cs.type=="ACSource")        { auto x=std::make_unique<ACSource>(cs.pos,cs.id,cs.value); x->frequency=cs.e1; x->dcOffset=cs.e2; x->waveType=cs.e3; c=std::move(x); }
        else if (cs.type=="CurrentSource")   c = std::make_unique<CurrentSource>(cs.pos, cs.id, cs.value);
        else if (cs.type=="LED")             { auto x=std::make_unique<LED>(cs.pos,cs.id,cs.value); x->forwardVoltage=cs.e1; x->maxCurrentMa=cs.e2; x->seriesResistance=cs.e3; c=std::move(x); }
        else if (cs.type=="Diode")           c = std::make_unique<Diode>(cs.pos, cs.id, cs.value);
        else if (cs.type=="ZenerDiode")      c = std::make_unique<ZenerDiode>(cs.pos, cs.id, cs.value);
        else if (cs.type=="Capacitor")       c = std::make_unique<Capacitor>(cs.pos, cs.id, cs.value);
        else if (cs.type=="ElectrolyticCap") { auto x=std::make_unique<ElectrolyticCap>(cs.pos,cs.id,cs.value); x->maxVoltage=cs.e1; c=std::move(x); }
        else if (cs.type=="Inductor")        c = std::make_unique<Inductor>(cs.pos, cs.id, cs.value);
        else if (cs.type=="Switch")          { auto x=std::make_unique<Switch>(cs.pos,cs.id,cs.value); x->isClosed=cs.bVal; c=std::move(x); }
        else if (cs.type=="SPDTSwitch")      { auto x=std::make_unique<SPDTSwitch>(cs.pos,cs.id,cs.value); x->throwB=cs.bVal; c=std::move(x); }
        else if (cs.type=="PushButton")      c = std::make_unique<PushButton>(cs.pos, cs.id, cs.value);
        else if (cs.type=="Ground")          c = std::make_unique<Ground>(cs.pos, cs.id, cs.value);
        else if (cs.type=="Fuse")            c = std::make_unique<Fuse>(cs.pos, cs.id, cs.value);
        else if (cs.type=="Transistor")      { auto x=std::make_unique<Transistor>(cs.pos,cs.id,cs.value); x->betaValue=cs.e1; x->typeValue=cs.e2; c=std::move(x); }
        else if (cs.type=="MOSFET")          { auto x=std::make_unique<MOSFET>(cs.pos,cs.id,cs.value); x->vtoValue=cs.e1; x->typeValue=cs.e2; c=std::move(x); }
        else if (cs.type=="Transformer")     { auto x=std::make_unique<Transformer>(cs.pos,cs.id,cs.value); x->l1Value=cs.e1; x->l2Value=cs.e2; c=std::move(x); }
        else if (cs.type=="Lamp")            { auto x=std::make_unique<Lamp>(cs.pos,cs.id,cs.value); x->ratedPower=cs.e1; c=std::move(x); }
        else if (cs.type=="DCMotor")         { auto x=std::make_unique<DCMotor>(cs.pos,cs.id,cs.value); x->inductance=cs.e1; c=std::move(x); }
        else if (cs.type=="Relay")           { auto x=std::make_unique<Relay>(cs.pos,cs.id,cs.value); x->coilRes=cs.e1; c=std::move(x); }
        else if (cs.type=="Voltmeter")       c = std::make_unique<Voltmeter>(cs.pos, cs.id, cs.value);
        else if (cs.type=="Ammeter")         c = std::make_unique<Ammeter>(cs.pos, cs.id, cs.value);
        else if (cs.type=="VoltageProbe")    c = std::make_unique<VoltageProbe>(cs.pos, cs.id, cs.iVal);
        if (c) { c->SetRotation(cs.rot); workspaceComponents.push_back(std::move(c)); }
    }
    for (const auto& ws : snap.wires) {
        if (ws.c1>=0 && ws.c1<(int)workspaceComponents.size() && ws.c2>=0 && ws.c2<(int)workspaceComponents.size()) {
            auto& ps1 = workspaceComponents[ws.c1]->GetPins();
            auto& ps2 = workspaceComponents[ws.c2]->GetPins();
            if (ws.p1>=0 && ws.p1<(int)ps1.size() && ws.p2>=0 && ws.p2<(int)ps2.size()) {
                Wire w(ps1[ws.p1].worldPosition, ps2[ws.p2].worldPosition);
                w.connectedStartPin = &ps1[ws.p1]; w.connectedEndPin = &ps2[ws.p2];
                w.waypoints = ws.waypoints;
                wires.push_back(w);
            }
        }
    }
}

void Application::PushUndoState() {
    undoStack.push_back(CaptureSnapshot());
    if (undoStack.size() > 40) undoStack.erase(undoStack.begin());
    redoStack.clear();
}
void Application::PerformUndo() {
    if (undoStack.empty()) return;
    redoStack.push_back(CaptureSnapshot());
    CircuitSnapshot prev = std::move(undoStack.back());
    undoStack.pop_back();
    RestoreSnapshot(prev);
}
void Application::PerformRedo() {
    if (redoStack.empty()) return;
    undoStack.push_back(CaptureSnapshot());
    CircuitSnapshot nxt = std::move(redoStack.back());
    redoStack.pop_back();
    RestoreSnapshot(nxt);
}

void Application::RunSimulation() {
    errorMessage.clear(); errorTimer = 0.0f;
    circuitManager->BuildNodes();
    if (!circuitManager->ValidateCircuit(errorMessage, workspaceComponents)) { errorTimer = 4.5f; circuitManager->StopPlayback(); return; }
    SpiceEngine::Run(NetlistGenerator::Generate(workspaceComponents));
    auto frames = ResultParser::ParseTransientData(SpiceEngine::GetOutput());
    if (frames.empty()) { errorMessage = "SPICE Error: Check connections"; errorTimer = 4.5f; circuitManager->StopPlayback(); return; }
    circuitManager->StartPlayback(frames);
}
void Application::StopSimulation() { circuitManager->StopPlayback(); }

void Application::FitCircuitToScreen() {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    int leftW = showSidebar ? 265 : 0, rightW = showInspector ? 350 : 0;
    int scopeH = propertiesPanel.GetScopeHeight(showScopes);
    if (workspaceComponents.empty()) { wsCamera->Reset(sw, sh); return; }
    float mnX=1e9f, mxX=-1e9f, mnY=1e9f, mxY=-1e9f;
    for (const auto& c : workspaceComponents) {
        Vector2 p = c->GetPosition();
        mnX = std::min(mnX, p.x-75); mxX = std::max(mxX, p.x+75);
        mnY = std::min(mnY, p.y-75); mxY = std::max(mxY, p.y+75);
    }
    float vw = std::max(200.0f, (float)(sw - leftW - rightW)), vh = std::max(160.0f, (float)(sh - 64 - 34 - scopeH));
    float z = std::max(0.40f, std::min(1.5f, std::min(vw/std::max(220.0f,mxX-mnX), vh/std::max(220.0f,mxY-mnY))*0.86f));
    wsCamera->camera.target = {(mnX+mxX)*0.5f, (mnY+mxY)*0.5f};
    wsCamera->camera.offset = {(float)leftW + vw*0.5f, 64.0f + vh*0.5f};
    wsCamera->camera.zoom = z;
}

void Application::DuplicateSelected() {
    if (!selectedComponent) return;
    PushUndoState();
    Vector2 pos = FindNearestFreeGridPos({selectedComponent->GetPosition().x+60, selectedComponent->GetPosition().y+60}, nullptr);
    std::string n = std::to_string(nextComponentNumber++), t = selectedComponent->type, v = selectedComponent->value;
    std::unique_ptr<Component> cp;
    if (t=="Resistor") cp=std::make_unique<Resistor>(pos,"R"+n,v);
    else if (t=="VarResistor") cp=std::make_unique<VarResistor>(pos,"VR"+n,v);
    else if (t=="Battery") cp=std::make_unique<Battery>(pos,"V"+n,v);
    else if (t=="ACSource") cp=std::make_unique<ACSource>(pos,"AC"+n,v);
    else if (t=="CurrentSource") cp=std::make_unique<CurrentSource>(pos,"I"+n,v);
    else if (t=="LED") cp=std::make_unique<LED>(pos,"LED"+n,v);
    else if (t=="Diode") cp=std::make_unique<Diode>(pos,"D"+n,v);
    else if (t=="ZenerDiode") cp=std::make_unique<ZenerDiode>(pos,"ZD"+n,v);
    else if (t=="Capacitor") cp=std::make_unique<Capacitor>(pos,"C"+n,v);
    else if (t=="ElectrolyticCap") cp=std::make_unique<ElectrolyticCap>(pos,"EC"+n,v);
    else if (t=="Inductor") cp=std::make_unique<Inductor>(pos,"L"+n,v);
    else if (t=="Switch") cp=std::make_unique<Switch>(pos,"SW"+n,v);
    else if (t=="SPDTSwitch") cp=std::make_unique<SPDTSwitch>(pos,"SP"+n,v);
    else if (t=="PushButton") cp=std::make_unique<PushButton>(pos,"PB"+n,v);
    else if (t=="Ground") cp=std::make_unique<Ground>(pos,"GND"+n,v);
    else if (t=="Fuse") cp=std::make_unique<Fuse>(pos,"F"+n,v);
    else if (t=="Transistor") cp=std::make_unique<Transistor>(pos,"Q"+n,v);
    else if (t=="MOSFET") cp=std::make_unique<MOSFET>(pos,"M"+n,v);
    else if (t=="Transformer") cp=std::make_unique<Transformer>(pos,"TR"+n,v);
    else if (t=="Lamp") cp=std::make_unique<Lamp>(pos,"LP"+n,v);
    else if (t=="DCMotor") cp=std::make_unique<DCMotor>(pos,"MT"+n,v);
    else if (t=="Relay") cp=std::make_unique<Relay>(pos,"RL"+n,v);
    else if (t=="Voltmeter") cp=std::make_unique<Voltmeter>(pos,"VM"+n,v);
    else if (t=="Ammeter") cp=std::make_unique<Ammeter>(pos,"AM"+n,v);
    else if (t=="VoltageProbe") cp=std::make_unique<VoltageProbe>(pos,"P"+n,1);
    if (cp) {
        cp->SetRotation(selectedComponent->GetRotation());
        for (auto& c : workspaceComponents) c->SetIsSelected(false);
        cp->SetIsSelected(true); selectedComponent = cp.get();
        workspaceComponents.push_back(std::move(cp)); StopSimulation();
    }
}

void Application::DeleteSelected() {
    bool anySel = false;
    for (const auto& c : workspaceComponents) if (c->GetIsSelected()) { anySel = true; break; }
    for (const auto& w : wires) if (w.isSelected) { anySel = true; break; }
    if (!anySel) return;
    PushUndoState();
    for (auto it = workspaceComponents.begin(); it != workspaceComponents.end();) {
        if ((*it)->GetIsSelected()) {
            const auto& ps = (*it)->GetPins();
            wires.erase(std::remove_if(wires.begin(), wires.end(), [&](const Wire& w){
                for (const auto& p : ps) if (w.IsConnectedTo(&p)) return true;
                return false;
            }), wires.end());
            if (selectedComponent == it->get()) selectedComponent = nullptr;
            it = workspaceComponents.erase(it);
        } else ++it;
    }
    wires.erase(std::remove_if(wires.begin(), wires.end(), [](const Wire& w){return w.isSelected;}), wires.end());
    propertiesPanel.Clear(); StopSimulation();
}

void Application::ClearWorkspace() {
    if (!workspaceComponents.empty() || !wires.empty()) PushUndoState();
    StopSimulation(); wires.clear(); workspaceComponents.clear();
    selectedComponent = nullptr; holdingComponent = nullptr;
    isDrawingWire = isDraggingComponent = isPanningEmpty = false;
    wireStartPin = nullptr; currentWireWaypoints.clear();
    propertiesPanel.Clear(); nextComponentNumber = 1;
}

void Application::LoadPresetCircuit(int idx) {
    ClearWorkspace();
    auto add = [&](std::unique_ptr<Component> c, float rot = 0.0f) -> Component* {
        if (rot != 0.0f) c->SetRotation(rot);
        Component* r = c.get(); workspaceComponents.push_back(std::move(c)); nextComponentNumber++; return r;
    };
    auto conn = [&](Component* a, int pa, Component* b, int pb, std::vector<Vector2> wps = {}) {
        Pin *p1 = &a->GetPins()[pa], *p2 = &b->GetPins()[pb];
        Wire w(p1->worldPosition, p2->worldPosition);
        w.connectedStartPin = p1; w.connectedEndPin = p2; w.waypoints = std::move(wps);
        wires.push_back(w);
    };
    Component* focus = nullptr;

    if (idx == 1) {
        auto* V1 = add(std::make_unique<Battery>(Vector2{-160,0},"V1","12"));
        auto* F1 = add(std::make_unique<Fuse>(Vector2{-80,-80},"F1","1"));
        auto* SW1 = add(std::make_unique<Switch>(Vector2{20,-80},"SW1","SPST")); dynamic_cast<Switch*>(SW1)->isClosed = true;
        auto* VR1 = add(std::make_unique<VarResistor>(Vector2{120,-80},"VR1","1k"));
        auto* LED1 = add(std::make_unique<LED>(Vector2{180,0},"LED1","Green"),90.0f);
        auto* GND = add(std::make_unique<Ground>(Vector2{-160,100},"GND1","0V"));
        conn(V1,0,F1,0,{{-160,-80}}); conn(F1,1,SW1,0); conn(SW1,1,VR1,0); conn(VR1,1,LED1,0,{{180,-80}}); conn(LED1,1,GND,0,{{180,80}}); conn(V1,1,GND,0);
        focus = VR1;
    } else if (idx == 2) {
        auto* V1 = add(std::make_unique<Battery>(Vector2{-140,0},"V1","12"));
        auto* R1 = add(std::make_unique<Resistor>(Vector2{-20,-80},"R1","1.5k"));
        auto* C1 = add(std::make_unique<Capacitor>(Vector2{100,0},"C1","10uF"),90.0f);
        auto* GND = add(std::make_unique<Ground>(Vector2{-140,100},"GND1","0V"));
        conn(V1,0,R1,0,{{-140,-80}}); conn(R1,1,C1,0,{{100,-80}}); conn(C1,1,GND,0,{{100,80}}); conn(V1,1,GND,0);
        focus = C1;
    } else if (idx == 3) {
        auto* AC1 = add(std::make_unique<ACSource>(Vector2{-200,0},"AC1","12"));
        auto* D1  = add(std::make_unique<Diode>(Vector2{-80,-80},"D1","1N4148"));
        auto* R1  = add(std::make_unique<Resistor>(Vector2{20,-80},"R1","220"));
        auto* EC1 = add(std::make_unique<ElectrolyticCap>(Vector2{120,0},"EC1","22uF"),90.0f);
        auto* ZD1 = add(std::make_unique<ZenerDiode>(Vector2{220,0},"ZD1","5.1"),270.0f);
        auto* P1  = add(std::make_unique<VoltageProbe>(Vector2{-200,-120},"P1",1));
        auto* P2  = add(std::make_unique<VoltageProbe>(Vector2{120,-120},"P2",2));
        auto* GND = add(std::make_unique<Ground>(Vector2{-200,100},"GND1","0V"));
        conn(AC1,0,D1,0,{{-200,-80}}); conn(P1,0,AC1,0); conn(D1,1,R1,0);
        conn(R1,1,EC1,0,{{120,-80}}); conn(R1,1,ZD1,1,{{220,-80}}); conn(P2,0,EC1,0);
        conn(EC1,1,GND,0,{{120,80}}); conn(ZD1,0,GND,0,{{220,80}}); conn(AC1,1,GND,0);
        focus = ZD1;
    } else if (idx == 4) {
        auto* V1 = add(std::make_unique<Battery>(Vector2{-200,0},"V1","12"));
        auto* SW1 = add(std::make_unique<Switch>(Vector2{-100,-20},"SW1","SPST")); dynamic_cast<Switch*>(SW1)->isClosed = true;
        auto* Rb = add(std::make_unique<Resistor>(Vector2{0,-20},"R1","10k"));
        auto* Q1 = add(std::make_unique<Transistor>(Vector2{80,-20},"Q1","2N2222"));
        auto* Rc = add(std::make_unique<Resistor>(Vector2{100,-160},"R2","470"),90.0f);
        auto* LED1 = add(std::make_unique<LED>(Vector2{100,-80},"LED1","Red"),90.0f);
        auto* GND = add(std::make_unique<Ground>(Vector2{-200,100},"GND1","0V"));
        conn(V1,0,Rc,0,{{-200,-220},{100,-220}}); conn(Rc,1,LED1,0); conn(LED1,1,Q1,0);
        conn(V1,0,SW1,0,{{-140,-20}}); conn(SW1,1,Rb,0); conn(Rb,1,Q1,1);
        conn(Q1,2,GND,0,{{100,80}}); conn(V1,1,GND,0);
        focus = Q1;
    } else if (idx == 5) {
        auto* AC1 = add(std::make_unique<ACSource>(Vector2{-200,0},"AC1","10"));
        auto* R1  = add(std::make_unique<Resistor>(Vector2{-100,-40},"R1","10"));
        auto* TR1 = add(std::make_unique<Transformer>(Vector2{20,0},"TR1","0.99"));
        dynamic_cast<Transformer*>(TR1)->l1Value = "10mH"; dynamic_cast<Transformer*>(TR1)->l2Value = "40mH";
        auto* RL  = add(std::make_unique<Resistor>(Vector2{160,0},"R2","1k"),90.0f);
        auto* GND = add(std::make_unique<Ground>(Vector2{-200,100},"GND1","0V"));
        conn(AC1,0,R1,0,{{-200,-40}}); conn(R1,1,TR1,0,{{-20,-40}}); conn(TR1,1,GND,0,{{-20,80}});
        conn(TR1,2,RL,0,{{160,-20}}); conn(TR1,3,GND,0,{{60,80}}); conn(RL,1,GND,0,{{160,80}}); conn(AC1,1,GND,0);
        focus = RL;
    } else {
        auto* V1 = add(std::make_unique<Battery>(Vector2{-440,20},"V1","12"));
        auto* GND1 = add(std::make_unique<Ground>(Vector2{-440,220},"GND1","0V"));
        auto* F1 = add(std::make_unique<Fuse>(Vector2{-360,-180},"F1","2"));
        auto* SW1 = add(std::make_unique<Switch>(Vector2{-280,-180},"SW1","SPST")); dynamic_cast<Switch*>(SW1)->isClosed = true;
        auto* R1 = add(std::make_unique<Resistor>(Vector2{-180,-80},"R1","470"),90.0f);
        auto* LED1 = add(std::make_unique<LED>(Vector2{-180,80},"LED1","Green"),90.0f);
        auto* R2 = add(std::make_unique<Resistor>(Vector2{-60,-80},"R2","2.2k"),90.0f);
        auto* C1 = add(std::make_unique<Capacitor>(Vector2{-60,80},"C1","10uF"),90.0f);
        auto* D1 = add(std::make_unique<Diode>(Vector2{80,-120},"D1","1N4148"),90.0f);
        auto* L1 = add(std::make_unique<Inductor>(Vector2{80,-20},"L1","50mH"),90.0f);
        auto* R3 = add(std::make_unique<Resistor>(Vector2{80,80},"R3","330"),90.0f);
        auto* LED2 = add(std::make_unique<LED>(Vector2{80,160},"LED2","Blue"),90.0f);
        auto* R4 = add(std::make_unique<Resistor>(Vector2{200,100},"R4","10k"));
        auto* R5 = add(std::make_unique<Resistor>(Vector2{300,-100},"R5","470"),90.0f);
        auto* LED3 = add(std::make_unique<LED>(Vector2{300,0},"LED3","Red"),90.0f);
        auto* Q1 = add(std::make_unique<Transistor>(Vector2{280,100},"Q1","2N2222"));
        auto* R6 = add(std::make_unique<Resistor>(Vector2{400,100},"R6","10k"));
        auto* R7 = add(std::make_unique<Resistor>(Vector2{500,-60},"R7","1k"),90.0f);
        auto* M1 = add(std::make_unique<MOSFET>(Vector2{480,100},"M1","IRFZ44N"));
        auto* R8 = add(std::make_unique<Resistor>(Vector2{600,-80},"R8","100"),90.0f);
        auto* TR1 = add(std::make_unique<Transformer>(Vector2{640,60},"TR1","0.99"));
        auto* R9 = add(std::make_unique<Resistor>(Vector2{740,100},"R9","1k"),90.0f);
        conn(V1,0,F1,0,{{-440,-180}}); conn(V1,1,GND1,0); conn(F1,1,SW1,0);
        conn(SW1,1,R1,0,{{-180,-180}}); conn(R1,1,LED1,0); conn(LED1,1,GND1,0,{{-180,200}});
        conn(SW1,1,R2,0,{{-60,-180}}); conn(R2,1,C1,0); conn(C1,1,GND1,0,{{-60,200}});
        conn(SW1,1,D1,0,{{80,-180}}); conn(D1,1,L1,0); conn(L1,1,R3,0); conn(R3,1,LED2,0); conn(LED2,1,GND1,0,{{80,200}});
        conn(SW1,1,R4,0,{{160,-180}}); conn(R4,1,Q1,1); conn(SW1,1,R5,0,{{300,-180}}); conn(R5,1,LED3,0); conn(LED3,1,Q1,0); conn(Q1,2,GND1,0,{{300,200}});
        conn(SW1,1,R6,0,{{360,-180}}); conn(R6,1,M1,1); conn(SW1,1,R7,0,{{500,-180}}); conn(R7,1,M1,0); conn(M1,2,GND1,0,{{500,200}});
        conn(SW1,1,R8,0,{{600,-180}}); conn(R8,1,TR1,0); conn(TR1,1,GND1,0,{{600,200}}); conn(TR1,2,R9,0,{{740,40}}); conn(TR1,3,GND1,0,{{680,200}}); conn(R9,1,GND1,0,{{740,200}});
        focus = C1;
    }
    if (focus) { focus->SetIsSelected(true); selectedComponent = focus; }
    FitCircuitToScreen(); RunSimulation();
}

void Application::HandleSidebarActions() {
    int leftW = showSidebar ? 265 : 0, rightW = showInspector ? 350 : 0, scopeH = propertiesPanel.GetScopeHeight(showScopes);
    Vector2 vc = {leftW + (GetScreenWidth()-leftW-rightW)*0.5f, 64.0f + (GetScreenHeight()-98.0f-scopeH)*0.5f};
    Vector2 sp = FindNearestFreeGridPos(GetScreenToWorld2D(vc, wsCamera->GetCamera()), nullptr);
    auto addC = [&](std::unique_ptr<Component> c){
        PushUndoState();
        for (auto& o : workspaceComponents) o->SetIsSelected(false);
        c->SetIsSelected(true); selectedComponent = c.get();
        workspaceComponents.push_back(std::move(c)); nextComponentNumber++; StopSimulation();
    };
    std::string n = std::to_string(nextComponentNumber);
    if      (sidebar.IsButtonPressed("Resistor"))        addC(std::make_unique<Resistor>(sp,"R"+n,"1k"));
    else if (sidebar.IsButtonPressed("VarResistor"))     addC(std::make_unique<VarResistor>(sp,"VR"+n,"10k"));
    else if (sidebar.IsButtonPressed("Battery"))         addC(std::make_unique<Battery>(sp,"V"+n,"12"));
    else if (sidebar.IsButtonPressed("ACSource"))        addC(std::make_unique<ACSource>(sp,"AC"+n,"12"));
    else if (sidebar.IsButtonPressed("CurrentSource"))   addC(std::make_unique<CurrentSource>(sp,"I"+n,"0.02"));
    else if (sidebar.IsButtonPressed("ElectrolyticCap")) addC(std::make_unique<ElectrolyticCap>(sp,"EC"+n,"100uF"));
    else if (sidebar.IsButtonPressed("ZenerDiode"))      addC(std::make_unique<ZenerDiode>(sp,"ZD"+n,"5.1"));
    else if (sidebar.IsButtonPressed("TransistorPNP"))   { auto c=std::make_unique<Transistor>(sp,"Q"+n,"2N2907"); c->typeValue="PNP"; addC(std::move(c)); }
    else if (sidebar.IsButtonPressed("MOSFETP"))         { auto c=std::make_unique<MOSFET>(sp,"M"+n,"IRF9540"); c->typeValue="PMOS"; addC(std::move(c)); }
    else if (sidebar.IsButtonPressed("SPDTSwitch"))      addC(std::make_unique<SPDTSwitch>(sp,"SP"+n,"SPDT"));
    else if (sidebar.IsButtonPressed("PushButton"))      addC(std::make_unique<PushButton>(sp,"PB"+n,"BTN"));
    else if (sidebar.IsButtonPressed("Lamp"))            addC(std::make_unique<Lamp>(sp,"LP"+n,"12"));
    else if (sidebar.IsButtonPressed("DCMotor"))         addC(std::make_unique<DCMotor>(sp,"MT"+n,"12"));
    else if (sidebar.IsButtonPressed("Relay"))           addC(std::make_unique<Relay>(sp,"RL"+n,"5"));
    else if (sidebar.IsButtonPressed("Voltmeter"))       addC(std::make_unique<Voltmeter>(sp,"VM"+n,"V"));
    else if (sidebar.IsButtonPressed("Ammeter"))         addC(std::make_unique<Ammeter>(sp,"AM"+n,"A"));
    else if (sidebar.IsButtonPressed("VoltageProbe"))    { int ch=1; for (auto& x:workspaceComponents) if (x->type=="VoltageProbe") ch=(ch%4)+1; addC(std::make_unique<VoltageProbe>(sp,"P"+n,ch)); }
    else if (sidebar.IsButtonPressed("LED"))             addC(std::make_unique<LED>(sp,"LED"+n,"Red"));
    else if (sidebar.IsButtonPressed("Diode"))           addC(std::make_unique<Diode>(sp,"D"+n,"1N4148"));
    else if (sidebar.IsButtonPressed("Capacitor"))       addC(std::make_unique<Capacitor>(sp,"C"+n,"10uF"));
    else if (sidebar.IsButtonPressed("Inductor"))        addC(std::make_unique<Inductor>(sp,"L"+n,"10mH"));
    else if (sidebar.IsButtonPressed("Switch"))          addC(std::make_unique<Switch>(sp,"SW"+n,"SPST"));
    else if (sidebar.IsButtonPressed("Ground"))          addC(std::make_unique<Ground>(sp,"GND"+n,"0V"));
    else if (sidebar.IsButtonPressed("Fuse"))            addC(std::make_unique<Fuse>(sp,"F"+n,"1"));
    else if (sidebar.IsButtonPressed("Transistor"))      addC(std::make_unique<Transistor>(sp,"Q"+n,"2N2222"));
    else if (sidebar.IsButtonPressed("MOSFET"))          addC(std::make_unique<MOSFET>(sp,"M"+n,"IRFZ44N"));
    else if (sidebar.IsButtonPressed("Transformer"))     addC(std::make_unique<Transformer>(sp,"TR"+n,"0.99"));
    else if (sidebar.IsButtonPressed("Rotate")) {
        PushUndoState();
        for (auto& c : workspaceComponents) if (c->GetIsSelected()) c->Rotate();
    }
    else if (sidebar.IsButtonPressed("Duplicate")) DuplicateSelected();
    else if (sidebar.IsButtonPressed("Delete"))    DeleteSelected();
    else if (sidebar.IsButtonPressed("Clear All")) ClearWorkspace();
}

void Application::Update() {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    if (TouchKeyboard::justCommitted) { TouchKeyboard::justCommitted = false; if (circuitManager->IsPlaying()) RunSimulation(); }
        if (TouchKeyboard::Update(sw, sh)) { circuitManager->Update(GetFrameTime()); return; }
    if (projectManager.Update(sw, sh)) {
        if (projectManager.requestSave) {
            projectManager.requestSave = false;
            if (ProjectManager::SaveSnapshotToFile(projectManager.saveNameInput, CaptureSnapshot())) {
                projectManager.statusBanner = TextRenderer::Tr("SavedOK");
                projectManager.statusTimer = 2.5f;
                projectManager.RefreshList();
            }
        }
        if (!projectManager.requestLoadName.empty()) {
            CircuitSnapshot loaded;
            if (ProjectManager::LoadSnapshotFromFile(projectManager.requestLoadName, loaded)) {
                PushUndoState();
                RestoreSnapshot(loaded);
                FitCircuitToScreen();
            }
            projectManager.requestLoadName.clear();
        }
        circuitManager->Update(GetFrameTime());
        return;
    }
    if (professionalUI.IsProjectsBtnClicked() || (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_S))) {
        professionalUI.presetsOpen = false;
        projectManager.Open();
        return;
    }
    if (professionalUI.IsUndoClicked() || (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_Z))) { PerformUndo(); return; }
    if (professionalUI.IsRedoClicked() || (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_Y))) { PerformRedo(); return; }

    if (professionalUI.IsSideToggleClicked())  showSidebar   = !showSidebar;
    if (professionalUI.IsPropToggleClicked())  showInspector = !showInspector;
    if (professionalUI.IsScopeToggleClicked()) showScopes    = !showScopes;
    if (professionalUI.IsPanToggleClicked()) {
        panLockMode = !panLockMode;
        if (panLockMode) { isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear(); holdingComponent = nullptr; isDraggingComponent = false; }
    }

    if (professionalUI.IsPresetsBtnClicked()) professionalUI.presetsOpen = !professionalUI.presetsOpen;
    else if (professionalUI.presetsOpen) {
        int picked = professionalUI.GetClickedPresetIndex();
        if (picked > 0) { professionalUI.presetsOpen = false; LoadPresetCircuit(picked); return; }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !professionalUI.IsMouseOverDropdown()) professionalUI.presetsOpen = false;
    }

    if (professionalUI.IsRunClicked(sw) || IsKeyPressed(KEY_F5)) { if (circuitManager->IsPlaying()) StopSimulation(); else RunSimulation(); }
    if (professionalUI.IsFitClicked(sw) || IsKeyPressed(KEY_HOME)) FitCircuitToScreen();
    if (professionalUI.IsLangClicked(sw))  TextRenderer::isArabic   = !TextRenderer::isArabic;
    if (professionalUI.IsThemeClicked(sw)) TextRenderer::isDarkMode = !TextRenderer::isDarkMode;

    if (isDrawingWire) {
        Rectangle cancelBtn = {(float)(sw - 140) * 0.5f, 74.0f, 140.0f, 34.0f};
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), cancelBtn)) {
            isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear();
            return;
        }
    }

    sidebar.Update(sh, showSidebar);
    HandleSidebarActions();

    bool rerun = false;
    if (propertiesPanel.UpdateInteractive(selectedComponent, sw, sh, showSidebar, showInspector, showScopes) && circuitManager->IsPlaying()) rerun = true;

    bool inW = IsMouseInWorkspace();
    wsCamera->Update(inW, panLockMode || isPanningEmpty);

    Vector2 mw = GetScreenToWorld2D(GetMousePosition(), wsCamera->GetCamera());
    if (inW && !panLockMode && !isDraggingComponent) {
        for (auto& c : workspaceComponents) {
            bool psw = false; if (auto* s = dynamic_cast<Switch*>(c.get())) psw = s->isClosed;
            std::string prevVal = c->value;
            c->UpdateValueInput(mw);
            if (c->value != prevVal && circuitManager->IsPlaying()) rerun = true;
            if (auto* s = dynamic_cast<Switch*>(c.get())) if (s->isClosed != psw && circuitManager->IsPlaying()) rerun = true;
            if (auto* l = dynamic_cast<LED*>(c.get()))    if (l->stateChanged && circuitManager->IsPlaying()) rerun = true;
            if (auto* f = dynamic_cast<Fuse*>(c.get()))   if (f->stateChanged && circuitManager->IsPlaying()) rerun = true;
            if (auto* sp = dynamic_cast<SPDTSwitch*>(c.get())) if (sp->stateChanged && circuitManager->IsPlaying()) rerun = true;
            if (auto* pb = dynamic_cast<PushButton*>(c.get())) if (pb->stateChanged && circuitManager->IsPlaying()) rerun = true;
            if (auto* ec = dynamic_cast<ElectrolyticCap*>(c.get())) if (ec->stateChanged && circuitManager->IsPlaying()) rerun = true;
            if (auto* lp = dynamic_cast<Lamp*>(c.get())) if (lp->stateChanged && circuitManager->IsPlaying()) rerun = true;
        }
    }

    bool ed = IsAnyComponentEditing();
    if (!ed) {
        if (IsKeyPressed(KEY_R)) { PushUndoState(); for (auto& c : workspaceComponents) if (c->GetIsSelected()) c->Rotate(); }
        if (IsKeyPressed(KEY_DELETE)) DeleteSelected();
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_D)) DuplicateSelected();
    }
    if ((IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) && isDrawingWire) {
        isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear();
    }

    bool isDoubleTap = false;
    if (inW && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        double now = GetTime(); Vector2 mp = GetMousePosition();
        if ((now - lastTapTime) < 0.36 && std::hypot(mp.x - lastTapPos.x, mp.y - lastTapPos.y) < 46.0f) {
            isDoubleTap = true; lastTapTime = -10.0;
        } else { lastTapTime = now; lastTapPos = mp; }
    }

    // لمس الدبوس الدقيق مباشرة فوق النقطة (< 1mm = 8px)
    Pin* hp = (inW && !panLockMode) ? FindClosestPin(mw, PIN_TOUCH_RADIUS) : nullptr;

    if (inW && !panLockMode && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !ed && GetTouchPointCount() < 2) {
        if (isDrawingWire) {
            if (isDoubleTap) {
                isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear();
            } else if (hp && hp != wireStartPin) {
                PushUndoState();
                Wire w(wireStartPos, hp->worldPosition);
                w.connectedStartPin = wireStartPin; w.connectedEndPin = hp; w.waypoints = currentWireWaypoints;
                wires.push_back(w); isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear(); StopSimulation();
            } else if (!hp) {
                Wire* hw = nullptr;
                for (auto& w : wires) if (w.HitTest(mw, 14) && w.connectedStartPin && w.connectedStartPin != wireStartPin) { hw = &w; break; }
                if (hw) {
                    PushUndoState();
                    currentWireWaypoints.push_back(SnapToGrid(mw));
                    Wire w(wireStartPos, hw->connectedStartPin->worldPosition);
                    w.connectedStartPin = wireStartPin; w.connectedEndPin = hw->connectedStartPin; w.waypoints = currentWireWaypoints;
                    wires.push_back(w); isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear(); StopSimulation();
                } else {
                    currentWireWaypoints.push_back(SnapToGrid(mw));
                }
            }
        } else if (hp) {
            isDrawingWire = true; wireStartPin = hp; wireStartPos = hp->worldPosition; currentWireWaypoints.clear();
        } else {
            // لمس العنصر داخل دائرة كبيرة (~4mm = 28px) بدون تداخل مع الجيران (60px)
            Component* hitC = nullptr;
            float bestCompD2 = COMP_TOUCH_RADIUS * COMP_TOUCH_RADIUS;
            for (auto it = workspaceComponents.rbegin(); it != workspaceComponents.rend(); ++it) {
                Vector2 p = (*it)->GetPosition();
                float dx = mw.x - p.x, dy = mw.y - p.y;
                float d2 = dx*dx + dy*dy;
                if (d2 < bestCompD2) { bestCompD2 = d2; hitC = it->get(); }
            }
            if (hitC) {
                holdingComponent = hitC;
                holdTimer = 0.0f;
                isDraggingComponent = false;
                pressScreenPos = GetMousePosition();
                dragOffsetWorld = { hitC->GetPosition().x - mw.x, hitC->GetPosition().y - mw.y };
                for (auto& w : wires) w.isSelected = false;
            } else {
                for (auto& c : workspaceComponents) c->SetIsSelected(false);
                selectedComponent = nullptr; propertiesPanel.Clear();
                int hitIdx = -1;
                for (int i = 0; i < (int)wires.size(); ++i) {
                    if (hitIdx < 0 && wires[i].HitTest(mw, 14)) { wires[i].isSelected = true; hitIdx = i; }
                    else wires[i].isSelected = false;
                }
                if (hitIdx >= 0 && isDoubleTap) {
                    PushUndoState();
                    wires.erase(wires.begin() + hitIdx);
                    StopSimulation();
                } else if (hitIdx < 0) {
                    isPanningEmpty = true;
                }
            }
        }
    }

    if (holdingComponent && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !panLockMode && !ed && GetTouchPointCount() < 2) {
        Vector2 curScreen = GetMousePosition();
        if (!isDraggingComponent) {
            if (std::hypot(curScreen.x - pressScreenPos.x, curScreen.y - pressScreenPos.y) > 18.0f) {
                holdingComponent = nullptr; holdTimer = 0.0f; isPanningEmpty = true;
            } else {
                holdTimer += GetFrameTime();
                if (holdTimer >= LONG_PRESS_SEC) {
                    PushUndoState();
                    for (auto& o : workspaceComponents) o->SetIsSelected(false);
                    holdingComponent->SetIsSelected(true);
                    selectedComponent = holdingComponent;
                    isDraggingComponent = true;
                    dragOffsetWorld = { holdingComponent->GetPosition().x - mw.x, holdingComponent->GetPosition().y - mw.y };
                }
            }
        } else {
            holdingComponent->SetPosition(ClampToMinSpacing({ mw.x + dragOffsetWorld.x, mw.y + dragOffsetWorld.y }, holdingComponent));
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || GetTouchPointCount() >= 2) {
        if (isDraggingComponent && holdingComponent) {
            holdingComponent->SetPosition(FindNearestFreeGridPos(holdingComponent->GetPosition(), holdingComponent));
        } else if (holdingComponent && !isDraggingComponent) {
            for (auto& o : workspaceComponents) o->SetIsSelected(false);
            holdingComponent->SetIsSelected(true);
            selectedComponent = holdingComponent;
        }
        holdingComponent = nullptr; holdTimer = 0.0f; isDraggingComponent = false; isPanningEmpty = false;
    }

    if (rerun) RunSimulation(); else circuitManager->Update(GetFrameTime());

    if (circuitManager->HasData()) {
        std::vector<ScopeTrace> compTraces;
        Wire* selWire = nullptr; for (auto& w : wires) if (w.isSelected) { selWire = &w; break; }
        if (selectedComponent && !selectedComponent->GetPins().empty()) {
            std::vector<float> vW = propertiesPanel.useNodeRef
                ? circuitManager->GetNodeVoltageWaveform(selectedComponent->GetPins()[0].netNode)
                : circuitManager->GetComponentVoltageWaveform(selectedComponent);
            compTraces.push_back({selectedComponent->GetId()+"(V)", {60,245,145,255}, vW});
            compTraces.push_back({selectedComponent->GetId()+"(I)", {255,195,65,255}, circuitManager->GetComponentCurrentWaveform(selectedComponent)});
        } else if (selWire && selWire->connectedStartPin) {
            compTraces.push_back({"Wire(V)", {60,245,145,255}, circuitManager->GetNodeVoltageWaveform(selWire->connectedStartPin->netNode)});
        }
        std::vector<ScopeTrace> circTraces; std::vector<int> usedNodes;
        static const Color PAL[6] = {{255,220,50,255},{40,225,255,255},{255,95,220,255},{80,250,125,255},{255,150,55,255},{130,175,255,255}};
        for (int ch=1; ch<=4; ++ch) for (const auto& c : workspaceComponents) {
            auto* vp = dynamic_cast<VoltageProbe*>(c.get());
            if (vp && vp->channel==ch && !vp->GetPins().empty()) {
                int nd = vp->GetPins()[0].netNode;
                circTraces.push_back({vp->value, vp->GetChannelColor(), circuitManager->GetNodeVoltageWaveform(nd)});
                usedNodes.push_back(nd); break;
            }
        }
        for (int nd : circuitManager->GetActiveNodes()) {
            if (circTraces.size() >= 6) break;
            if (std::find(usedNodes.begin(), usedNodes.end(), nd) != usedNodes.end()) continue;
            circTraces.push_back({"N"+std::to_string(nd), PAL[circTraces.size()%6], circuitManager->GetNodeVoltageWaveform(nd)});
        }
        propertiesPanel.SetDualScopes(compTraces, circTraces, circuitManager->GetTimeAxisMs(), circuitManager->GetPlaybackProgress());
    }
    if (errorTimer > 0.0f) { errorTimer -= GetFrameTime(); if (errorTimer <= 0.0f) errorMessage.clear(); }
}

void Application::DrawWorkspaceGrid() const {
    const auto& th = TextRenderer::Theme(); const float g = GRID_STEP;
    Camera2D cam = wsCamera->GetCamera();
    int leftW = showSidebar ? 265 : 0, rightW = showInspector ? 350 : 0, scopeH = propertiesPanel.GetScopeHeight(showScopes);
    Vector2 tl = GetScreenToWorld2D({(float)leftW, 64}, cam);
    Vector2 br = GetScreenToWorld2D({(float)(GetScreenWidth()-rightW), (float)(GetScreenHeight()-34-scopeH)}, cam);
    for (int x=(int)std::floor(tl.x/g)*(int)g; x<=(int)std::ceil(br.x/g)*(int)g; x+=(int)g) DrawLine(x,(int)tl.y,x,(int)br.y,(x%100==0)?th.gridMajor:th.gridMinor);
    for (int y=(int)std::floor(tl.y/g)*(int)g; y<=(int)std::ceil(br.y/g)*(int)g; y+=(int)g) DrawLine((int)tl.x,y,(int)br.x,y,(y%100==0)?th.gridMajor:th.gridMinor);
}

void Application::DrawWireJunctions() const {
    std::map<const Pin*, int> deg;
    for (const auto& w : wires) { if (w.connectedStartPin) deg[w.connectedStartPin]++; if (w.connectedEndPin) deg[w.connectedEndPin]++; }
    for (const auto& kv : deg) if (kv.second >= 2 && kv.first) { DrawCircleV(kv.first->worldPosition, 4.8f, {65,225,135,255}); DrawCircleV(kv.first->worldPosition, 2.2f, WHITE); }
}

void Application::Render() {
    const auto& th = TextRenderer::Theme(); int sw = GetScreenWidth(), sh = GetScreenHeight();
    BeginDrawing(); ClearBackground(th.canvasBg);
    wsCamera->Begin();
        DrawWorkspaceGrid();
        for (auto& w : wires) w.Draw();
        DrawWireJunctions();
        for (auto& c : workspaceComponents) { c->Draw(); c->DrawSimulationData(); }

        if (selectedComponent && !isDraggingComponent) {
            DrawCircleLinesV(selectedComponent->GetPosition(), COMP_TOUCH_RADIUS, Fade(th.accent, 0.35f));
        }
        if (holdingComponent) {
            Vector2 p = holdingComponent->GetPosition();
            if (isDraggingComponent) {
                DrawCircleV(p, COMP_TOUCH_RADIUS, Fade(GOLD, 0.16f));
                DrawRing(p, COMP_TOUCH_RADIUS - 2.0f, COMP_TOUCH_RADIUS + 2.0f, 0.0f, 360.0f, 32, GOLD);
                for (const auto& other : workspaceComponents) {
                    if (other.get() == holdingComponent) continue;
                    Vector2 op = other->GetPosition();
                    if (std::hypot(p.x - op.x, p.y - op.y) < MIN_COMP_DIST + 14.0f) {
                        DrawRing(op, MIN_COMP_DIST - 1.5f, MIN_COMP_DIST + 1.0f, 0.0f, 360.0f, 36, Fade(RED, 0.45f));
                    }
                }
            } else if (holdTimer > 0.04f) {
                float ang = std::min(1.0f, holdTimer / LONG_PRESS_SEC) * 360.0f;
                DrawRing(p, COMP_TOUCH_RADIUS - 3.0f, COMP_TOUCH_RADIUS + 2.0f, -90.0f, -90.0f + ang, 28, SKYBLUE);
            }
        }

        if (!panLockMode) {
            Vector2 mw = GetScreenToWorld2D(GetMousePosition(), wsCamera->GetCamera());
            Pin* hp = IsMouseInWorkspace() ? FindClosestPin(mw, PIN_TOUCH_RADIUS) : nullptr;
            if (isDrawingWire) {
                DrawCircleV(wireStartPos, 6.0f, GREEN);
                Vector2 ep = hp ? hp->worldPosition : SnapToGrid(mw), last = wireStartPos;
                for (const auto& wp : currentWireWaypoints) { Vector2 c={wp.x,last.y}; DrawLineEx(last,c,3.0f,ORANGE); DrawLineEx(c,wp,3.0f,ORANGE); last=wp; }
                Vector2 fc={ep.x,last.y}; DrawLineEx(last,fc,3.0f,ORANGE); DrawLineEx(fc,ep,3.0f,ORANGE);
                if (hp) { DrawCircleV(hp->worldPosition, 8.0f, Fade(LIME, 0.40f)); DrawCircleV(hp->worldPosition, 4.5f, LIME); }
            } else if (hp) {
                DrawCircleV(hp->worldPosition, 7.5f, Fade(LIME, 0.35f));
                DrawCircleV(hp->worldPosition, 4.5f, LIME);
            }
        }
    wsCamera->End();

    sidebar.Draw(sh, showSidebar);
    propertiesPanel.DrawRightPanel(selectedComponent, sw, sh, showInspector);
    propertiesPanel.DrawDualScopeDock(sw, sh, showSidebar, showInspector, showScopes);
    professionalUI.DrawTopBar(sw, circuitManager->IsPlaying(), showSidebar, showInspector, showScopes, panLockMode, !undoStack.empty(), !redoStack.empty());
    professionalUI.DrawBottomBar(sw, sh, (int)workspaceComponents.size(), (int)wires.size(), wsCamera->GetCamera().zoom, panLockMode);
    professionalUI.DrawPresetsDropdown(sw);

    if (isDrawingWire) {
        Rectangle cb = {(float)(sw - 140)*0.5f, 74.0f, 140.0f, 34.0f};
        DrawRectangleRounded(cb, 0.3f, 6, Fade({200,50,58,255}, 0.94f));
        TextRenderer::DrawCentered(TextRenderer::Tr("CancelWire"), cb, 14.5f, WHITE);
    }

    if (errorTimer > 0.0f && !errorMessage.empty()) {
        float bw = TextRenderer::Measure(errorMessage, 15.0f) + 44.0f;
        Rectangle toast = {(sw-bw)*0.5f, isDrawingWire ? 116.0f : 74.0f, bw, 40};
        DrawRectangleRounded(toast, 0.25f, 6, Fade({200,42,50,255}, 0.95f));
        TextRenderer::DrawCentered(errorMessage, toast, 15.0f, WHITE);
    }
    projectManager.Draw(sw, sh);
    TouchKeyboard::Draw(sw, sh);
    EndDrawing();
}

void Application::Run() { Init(); while (!WindowShouldClose()) { Update(); Render(); } }