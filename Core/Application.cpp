#include "Application.h"
#include "../Graphics/TextRenderer.h"
#include "../Components/Resistor.h"
#include "../Components/VarResistor.h"
#include "../Components/Battery.h"
#include "../Components/ACSource.h"
#include "../Components/CurrentSource.h"
#include "../Components/ExtraComponents.h"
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
#include "../Simulation/NetlistGenerator.h"
#include "../Simulation/SpiceEngine.h"
#include "../Simulation/Resultparser.h"
#include <algorithm>
#include <cmath>
#include <map>

Application::Application(int w, int h, const char* t) : windowWidth(w), windowHeight(h), windowTitle(t) {}
Application::~Application() { TextRenderer::Shutdown(); delete circuitManager; delete wsCamera; CloseWindow(); }

void Application::Init() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    #if defined(PLATFORM_ANDROID)
    InitWindow(0, 0, windowTitle);
#else
    InitWindow(1100, 680, windowTitle);
    MaximizeWindow();
#endif
    SetExitKey(KEY_NULL); SetTargetFPS(60);
    TextRenderer::Init();
    wsCamera = new WorkspaceCamera(GetScreenWidth(), GetScreenHeight());
    circuitManager = new CircuitManager(workspaceComponents, wires);
}

Vector2 Application::SnapToGrid(Vector2 p, float g) { return {std::round(p.x/g)*g, std::round(p.y/g)*g}; }
bool Application::IsAnyComponentEditing() const {
    if (propertiesPanel.IsEditingText()) return true;
    for (const auto& c : workspaceComponents) if (c->isEditingValue) return true;
    return false;
}
bool Application::IsMouseInWorkspace() const {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    if (professionalUI.IsMouseOverDropdown(sw)) return false;
    Vector2 m = GetMousePosition();
    return m.x > 270 && m.x < sw-360 && m.y > 68 && m.y < (sh - 34 - propertiesPanel.GetScopeHeight());
}

void Application::RunSimulation() {
    errorMessage.clear(); errorTimer = 0.0f;
    circuitManager->BuildNodes();
    if (!circuitManager->ValidateCircuit(errorMessage, workspaceComponents)) { errorTimer = 4.5f; circuitManager->StopPlayback(); return; }
    SpiceEngine::Run(NetlistGenerator::Generate(workspaceComponents));
    auto frames = ResultParser::ParseTransientData(SpiceEngine::GetOutput());
    if (frames.empty()) { errorMessage = "SPICE Error: Check circuit connections"; errorTimer = 4.5f; circuitManager->StopPlayback(); return; }
    circuitManager->StartPlayback(frames);
}
void Application::StopSimulation() { circuitManager->StopPlayback(); }

void Application::FitCircuitToScreen() {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    if (workspaceComponents.empty()) { wsCamera->Reset(sw, sh); return; }
    float mnX=1e9f, mxX=-1e9f, mnY=1e9f, mxY=-1e9f;
    for (const auto& c : workspaceComponents) {
        Vector2 p = c->GetPosition();
        mnX = std::min(mnX, p.x-75); mxX = std::max(mxX, p.x+75);
        mnY = std::min(mnY, p.y-75); mxY = std::max(mxY, p.y+75);
    }
    float vw = (float)(sw-630), vh = (float)(sh - 68 - 34 - propertiesPanel.GetScopeHeight());
    float z = std::max(0.45f, std::min(1.5f, std::min(vw/std::max(220.0f,mxX-mnX), vh/std::max(220.0f,mxY-mnY))*0.86f));
    wsCamera->camera.target = {(mnX+mxX)*0.5f, (mnY+mxY)*0.5f};
    wsCamera->camera.offset = {270.0f+vw*0.5f, 68.0f+vh*0.5f};
    wsCamera->camera.zoom = z;
}

void Application::DuplicateSelected() {
    if (!selectedComponent) return;
    Vector2 pos = SnapToGrid({selectedComponent->GetPosition().x+40, selectedComponent->GetPosition().y+40});
    std::string n = std::to_string(nextComponentNumber++), t = selectedComponent->type, v = selectedComponent->value;
    std::unique_ptr<Component> cp;
    if (t=="Resistor") cp=std::make_unique<Resistor>(pos,"R"+n,v);
    else if (t=="VarResistor") cp=std::make_unique<VarResistor>(pos,"VR"+n,v);
    else if (t=="Battery") cp=std::make_unique<Battery>(pos,"V"+n,v);
    else if (t=="ACSource") cp=std::make_unique<ACSource>(pos,"AC"+n,v); else if (t=="CurrentSource") cp=std::make_unique<CurrentSource>(pos,"I"+n,v);
    else if (t=="LED") cp=std::make_unique<LED>(pos,"LED"+n,v);
    else if (t=="Diode") cp=std::make_unique<Diode>(pos,"D"+n,v);
    else if (t=="Capacitor") cp=std::make_unique<Capacitor>(pos,"C"+n,v);
    else if (t=="Inductor") cp=std::make_unique<Inductor>(pos,"L"+n,v);
    else if (t=="Switch") cp=std::make_unique<Switch>(pos,"SW"+n,v);
    else if (t=="Ground") cp=std::make_unique<Ground>(pos,"GND"+n,v);
    else if (t=="Fuse") cp=std::make_unique<Fuse>(pos,"F"+n,v);
    else if (t=="Transistor") cp=std::make_unique<Transistor>(pos,"Q"+n,v);
    else if (t=="MOSFET") cp=std::make_unique<MOSFET>(pos,"M"+n,v);
    else if (t=="Transformer") cp=std::make_unique<Transformer>(pos,"TR"+n,v);
    if (cp) {
        cp->SetRotation(selectedComponent->GetRotation());
        for (auto& c : workspaceComponents) c->SetIsSelected(false);
        cp->SetIsSelected(true); selectedComponent = cp.get();
        workspaceComponents.push_back(std::move(cp)); StopSimulation();
    }
}

void Application::DeleteSelected() {
    bool ch = false;
    for (auto it = workspaceComponents.begin(); it != workspaceComponents.end();) {
        if ((*it)->GetIsSelected()) {
            const auto& ps = (*it)->GetPins();
            wires.erase(std::remove_if(wires.begin(), wires.end(), [&](const Wire& w){
                for (const auto& p : ps) if (w.IsConnectedTo(&p)) return true;
                return false;
            }), wires.end());
            if (selectedComponent == it->get()) selectedComponent = nullptr;
            it = workspaceComponents.erase(it); ch = true;
        } else ++it;
    }
    size_t pw = wires.size();
    wires.erase(std::remove_if(wires.begin(), wires.end(), [](const Wire& w){return w.isSelected;}), wires.end());
    if (wires.size() != pw) ch = true;
    if (ch) { propertiesPanel.Clear(); StopSimulation(); }
}

void Application::ClearWorkspace() {
    StopSimulation(); wires.clear(); workspaceComponents.clear();
    selectedComponent = nullptr; isDrawingWire = false; wireStartPin = nullptr;
    currentWireWaypoints.clear(); propertiesPanel.Clear(); nextComponentNumber = 1;
}

// ==============================================================================
// 6 ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ± ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¬ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ·ط¥â€™ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ²ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€  ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¨ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ³ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¨ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© 100% ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ®ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ³ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ®ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾
// ==============================================================================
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

    if (idx == 1) { // 1. LED + ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¹أ¢â‚¬ع©ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ·ط£آ¢أ¢â€ڑآ¬ط·â€؛ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ±ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© + ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ + ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ²
        auto* V1   = add(std::make_unique<Battery>    (Vector2{-160,  0}, "V1",  "12"));
        auto* F1   = add(std::make_unique<Fuse>       (Vector2{ -80,-80}, "F1",  "1"));
        auto* SW1  = add(std::make_unique<Switch>     (Vector2{  20,-80}, "SW1", "SPST"));
        dynamic_cast<Switch*>(SW1)->isClosed = true;
        auto* VR1  = add(std::make_unique<VarResistor>(Vector2{ 120,-80}, "VR1", "1k"));
        auto* LED1 = add(std::make_unique<LED>        (Vector2{ 180,  0}, "LED1","Green"), 90.0f);
        auto* GND  = add(std::make_unique<Ground>     (Vector2{-160,100}, "GND1","0V"));
        conn(V1,0,F1,0,{{-160,-80}}); conn(F1,1,SW1,0); conn(SW1,1,VR1,0);
        conn(VR1,1,LED1,0,{{180,-80}}); conn(LED1,1,GND,0,{{180,80}}); conn(V1,1,GND,0);
        focus = VR1;
    }
    else if (idx == 2) { // 2. ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ±ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ´ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ  ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¦ط£آ¢أ¢â€ڑآ¬أ¢â€‍آ¢ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ«ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ RC
        auto* V1  = add(std::make_unique<Battery>  (Vector2{-140, 0}, "V1",  "12"));
        auto* R1  = add(std::make_unique<Resistor> (Vector2{ -20,-80},"R1",  "1.5k"));
        auto* C1  = add(std::make_unique<Capacitor>(Vector2{ 100, 0}, "C1",  "10uF"), 90.0f);
        auto* GND = add(std::make_unique<Ground>   (Vector2{-140,100},"GND1","0V"));
        conn(V1,0,R1,0,{{-140,-80}}); conn(R1,1,C1,0,{{100,-80}}); conn(C1,1,GND,0,{{100,80}}); conn(V1,1,GND,0);
        focus = C1;
    }
        else if (idx == 3) { // 3. ط¸â€¦ط¸â€ڑط¸ث†ط¸â€¦ AC + ط·آ²ط¸ظ¹ط¸â€ ط·آ± + ط¸â€¦ط·آ³ط·آ¨ط·آ§ط·آ±ط¸ظ¹ CH1 ط¸ث† CH2 ط¸â€‍ط¸â€‍ط·آ£ط¸ث†ط·آ³ط¸ظ¹ط¸â€‍ط¸ث†ط·آ³ط¸ئ’ط¸ث†ط·آ¨
        auto* AC1 = add(std::make_unique<ACSource>       (Vector2{-200,  0}, "AC1", "12"));
        auto* D1  = add(std::make_unique<Diode>          (Vector2{ -80,-80}, "D1",  "1N4148"));
        auto* R1  = add(std::make_unique<Resistor>       (Vector2{  20,-80}, "R1",  "220"));
        auto* EC1 = add(std::make_unique<ElectrolyticCap>(Vector2{ 120,  0}, "EC1", "22uF"), 90.0f);
        auto* ZD1 = add(std::make_unique<ZenerDiode>     (Vector2{ 220,  0}, "ZD1", "5.1"),  270.0f);
        auto* P1  = add(std::make_unique<VoltageProbe>   (Vector2{-200,-120},"P1",  1));
        auto* P2  = add(std::make_unique<VoltageProbe>   (Vector2{ 120,-120},"P2",  2));
        auto* GND = add(std::make_unique<Ground>         (Vector2{-200,100}, "GND1","0V"));
        conn(AC1,0,D1,0,{{-200,-80}}); conn(P1,0,AC1,0); conn(D1,1,R1,0);
        conn(R1,1,EC1,0,{{120,-80}}); conn(R1,1,ZD1,1,{{220,-80}}); conn(P2,0,EC1,0);
        conn(EC1,1,GND,0,{{120,80}}); conn(ZD1,0,GND,0,{{220,80}}); conn(AC1,1,GND,0);
        focus = ZD1;
    }
    else if (idx == 4) { // 4. ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ±ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ²ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ³ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ± NPN
        auto* V1   = add(std::make_unique<Battery>   (Vector2{-200,  0}, "V1",  "12"));
        auto* SW1  = add(std::make_unique<Switch>    (Vector2{-100,-20}, "SW1", "SPST"));
        dynamic_cast<Switch*>(SW1)->isClosed = true;
        auto* Rb   = add(std::make_unique<Resistor>  (Vector2{   0,-20}, "R1",  "10k"));
        auto* Q1   = add(std::make_unique<Transistor>(Vector2{  80,-20}, "Q1",  "2N2222"));
        auto* Rc   = add(std::make_unique<Resistor>  (Vector2{ 100,-160},"R2",  "470"), 90.0f);
        auto* LED1 = add(std::make_unique<LED>       (Vector2{ 100, -80},"LED1","Red"), 90.0f);
        auto* GND  = add(std::make_unique<Ground>    (Vector2{-200,100}, "GND1","0V"));
        conn(V1,0,Rc,0,{{-200,-220},{100,-220}}); conn(Rc,1,LED1,0); conn(LED1,1,Q1,0);
        conn(V1,0,SW1,0,{{-140,-20}}); conn(SW1,1,Rb,0); conn(Rb,1,Q1,1);
        conn(Q1,2,GND,0,{{100,80}}); conn(V1,1,GND,0);
        focus = Q1;
    }
    else if (idx == 5) { // 5. ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€  ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ±ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¹ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¬ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ·ط¥â€™ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ AC (1:2)
        auto* AC1 = add(std::make_unique<ACSource>   (Vector2{-200, 0}, "AC1", "10"));
        auto* R1  = add(std::make_unique<Resistor>   (Vector2{-100,-40},"R1",  "10"));
        auto* TR1 = add(std::make_unique<Transformer>(Vector2{  20, 0}, "TR1", "0.99"));
        dynamic_cast<Transformer*>(TR1)->l1Value = "10mH";
        dynamic_cast<Transformer*>(TR1)->l2Value = "40mH";
        auto* RL  = add(std::make_unique<Resistor>   (Vector2{ 160, 0}, "R2",  "1k"), 90.0f);
        auto* GND = add(std::make_unique<Ground>     (Vector2{-200,100},"GND1","0V"));
        conn(AC1,0,R1,0,{{-200,-40}}); conn(R1,1,TR1,0,{{-20,-40}}); conn(TR1,1,GND,0,{{-20,80}});
        conn(TR1,2,RL,0,{{160,-20}}); conn(TR1,3,GND,0,{{60,80}}); conn(RL,1,GND,0,{{160,80}});
        conn(AC1,1,GND,0);
        focus = RL;
    }
    else { // 6. ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ±ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ´ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© (ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¦ط£آ¢أ¢â€ڑآ¬أ¢â€‍آ¢ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€  ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آµط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ± ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â€ڑآ¬ط¹â€کط·آ¢ط¢آ¬ 12)
        auto* V1   = add(std::make_unique<Battery>(Vector2{-440,  20}, "V1",   "12"));
        auto* GND1 = add(std::make_unique<Ground> (Vector2{-440, 220}, "GND1", "0V"));
        auto* F1   = add(std::make_unique<Fuse>   (Vector2{-360,-180}, "F1",   "2"));
        auto* SW1  = add(std::make_unique<Switch> (Vector2{-280,-180}, "SW1",  "SPST"));
        dynamic_cast<Switch*>(SW1)->isClosed = true;
        auto* R1   = add(std::make_unique<Resistor>(Vector2{-180, -80}, "R1",   "470"), 90.0f);
        auto* LED1 = add(std::make_unique<LED>     (Vector2{-180,  80}, "LED1", "Green"), 90.0f);
        auto* R2   = add(std::make_unique<Resistor> (Vector2{-60, -80}, "R2",   "2.2k"), 90.0f);
        auto* C1   = add(std::make_unique<Capacitor>(Vector2{-60,  80}, "C1",   "10uF"), 90.0f);
        auto* D1   = add(std::make_unique<Diode>   (Vector2{ 80, -120}, "D1",   "1N4148"), 90.0f);
        auto* L1   = add(std::make_unique<Inductor>(Vector2{ 80,  -20}, "L1",   "50mH"),   90.0f);
        auto* R3   = add(std::make_unique<Resistor>(Vector2{ 80,   80}, "R3",   "330"),    90.0f);
        auto* LED2 = add(std::make_unique<LED>     (Vector2{ 80,  160}, "LED2", "Blue"),   90.0f);
        auto* R4   = add(std::make_unique<Resistor>  (Vector2{200,  100}, "R4",   "10k"));
        auto* R5   = add(std::make_unique<Resistor>  (Vector2{300, -100}, "R5",   "470"), 90.0f);
        auto* LED3 = add(std::make_unique<LED>       (Vector2{300,    0}, "LED3", "Red"), 90.0f);
        auto* Q1   = add(std::make_unique<Transistor>(Vector2{280,  100}, "Q1",   "2N2222"));
        auto* R6   = add(std::make_unique<Resistor>(Vector2{400, 100}, "R6", "10k"));
        auto* R7   = add(std::make_unique<Resistor>(Vector2{500, -60}, "R7", "1k"), 90.0f);
        auto* M1   = add(std::make_unique<MOSFET>  (Vector2{480, 100}, "M1", "IRFZ44N"));
        auto* R8   = add(std::make_unique<Resistor>   (Vector2{600, -80}, "R8",  "100"), 90.0f);
        auto* TR1  = add(std::make_unique<Transformer>(Vector2{640,  60}, "TR1", "0.99"));
        auto* R9   = add(std::make_unique<Resistor>   (Vector2{740, 100}, "R9",  "1k"),  90.0f);

        conn(V1,0,F1,0,{{-440,-180}}); conn(V1,1,GND1,0); conn(F1,1,SW1,0);
        conn(SW1,1,R1,0,{{-180,-180}}); conn(R1,1,LED1,0); conn(LED1,1,GND1,0,{{-180,200}});
        conn(SW1,1,R2,0,{{-60,-180}});  conn(R2,1,C1,0);   conn(C1,1,GND1,0,{{-60,200}});
        conn(SW1,1,D1,0,{{80,-180}}); conn(D1,1,L1,0); conn(L1,1,R3,0); conn(R3,1,LED2,0); conn(LED2,1,GND1,0,{{80,200}});
        conn(SW1,1,R4,0,{{160,-180}}); conn(R4,1,Q1,1); conn(SW1,1,R5,0,{{300,-180}}); conn(R5,1,LED3,0); conn(LED3,1,Q1,0); conn(Q1,2,GND1,0,{{300,200}});
        conn(SW1,1,R6,0,{{360,-180}}); conn(R6,1,M1,1); conn(SW1,1,R7,0,{{500,-180}}); conn(R7,1,M1,0); conn(M1,2,GND1,0,{{500,200}});
        conn(SW1,1,R8,0,{{600,-180}}); conn(R8,1,TR1,0); conn(TR1,1,GND1,0,{{600,200}}); conn(TR1,2,R9,0,{{740,40}}); conn(TR1,3,GND1,0,{{680,200}}); conn(R9,1,GND1,0,{{740,200}});
        focus = C1;
    }

    if (focus) { focus->SetIsSelected(true); selectedComponent = focus; }
    FitCircuitToScreen();
    RunSimulation();
}

void Application::HandleSidebarActions() {
    Vector2 vc = {270.0f+(GetScreenWidth()-630.0f)*0.5f, 68.0f+(GetScreenHeight()-102.0f-propertiesPanel.GetScopeHeight())*0.5f};
    Vector2 sp = SnapToGrid(GetScreenToWorld2D(vc, wsCamera->GetCamera()));
    sp.x += (nextComponentNumber%5)*20.0f; sp.y += (nextComponentNumber%5)*20.0f;
    auto addC = [&](std::unique_ptr<Component> c){
        for (auto& o : workspaceComponents) o->SetIsSelected(false);
        c->SetIsSelected(true); selectedComponent = c.get();
        workspaceComponents.push_back(std::move(c)); nextComponentNumber++; StopSimulation();
    };
    std::string n = std::to_string(nextComponentNumber);
    if      (sidebar.IsButtonPressed("Resistor"))    addC(std::make_unique<Resistor>(sp,"R"+n,"1k"));
    else if (sidebar.IsButtonPressed("VarResistor")) addC(std::make_unique<VarResistor>(sp,"VR"+n,"10k"));
    else if (sidebar.IsButtonPressed("Battery"))     addC(std::make_unique<Battery>(sp,"V"+n,"12"));
    else if (sidebar.IsButtonPressed("ACSource")) addC(std::make_unique<ACSource>(sp,"AC"+n,"12"));     else if (sidebar.IsButtonPressed("CurrentSource"))   addC(std::make_unique<CurrentSource>(sp,"I"+n,"0.02"));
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
    else if (sidebar.IsButtonPressed("VoltageProbe"))    { int ch = 1; for (auto& x:workspaceComponents) if (x->type=="VoltageProbe") ch=(ch%4)+1; addC(std::make_unique<VoltageProbe>(sp,"P"+n,ch)); }
    else if (sidebar.IsButtonPressed("LED"))         addC(std::make_unique<LED>(sp,"LED"+n,"Red"));
    else if (sidebar.IsButtonPressed("Diode"))       addC(std::make_unique<Diode>(sp,"D"+n,"1N4148"));
    else if (sidebar.IsButtonPressed("Capacitor"))   addC(std::make_unique<Capacitor>(sp,"C"+n,"10uF"));
    else if (sidebar.IsButtonPressed("Inductor"))    addC(std::make_unique<Inductor>(sp,"L"+n,"10mH"));
    else if (sidebar.IsButtonPressed("Switch"))      addC(std::make_unique<Switch>(sp,"SW"+n,"SPST"));
    else if (sidebar.IsButtonPressed("Ground"))      addC(std::make_unique<Ground>(sp,"GND"+n,"0V"));
    else if (sidebar.IsButtonPressed("Fuse"))        addC(std::make_unique<Fuse>(sp,"F"+n,"1"));
    else if (sidebar.IsButtonPressed("Transistor"))  addC(std::make_unique<Transistor>(sp,"Q"+n,"2N2222"));
    else if (sidebar.IsButtonPressed("MOSFET"))      addC(std::make_unique<MOSFET>(sp,"M"+n,"IRFZ44N"));
    else if (sidebar.IsButtonPressed("Transformer")) addC(std::make_unique<Transformer>(sp,"TR"+n,"0.99"));
    else if (sidebar.IsButtonPressed("Rotate")) { for (auto& c : workspaceComponents) if (c->GetIsSelected()) c->Rotate(); }
    else if (sidebar.IsButtonPressed("Duplicate")) DuplicateSelected();
    else if (sidebar.IsButtonPressed("Delete"))    DeleteSelected();
    else if (sidebar.IsButtonPressed("Clear All")) ClearWorkspace();
}

void Application::Update() {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    bool inW = IsMouseInWorkspace();
    wsCamera->Update(inW);

    // ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¹أ¢â‚¬ع©ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ± ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¬ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ·ط¥â€™ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ²ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ© (6 ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ«ط£آ¢أ¢â€ڑآ¬ط¢آ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ±)
    if (professionalUI.IsPresetsBtnClicked(sw)) {
        professionalUI.presetsOpen = !professionalUI.presetsOpen;
    } else if (professionalUI.presetsOpen) {
        int picked = professionalUI.GetClickedPresetIndex(sw);
        if (picked > 0) {
            professionalUI.presetsOpen = false;
            LoadPresetCircuit(picked);
            return;
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !professionalUI.IsMouseOverDropdown(sw)) {
            professionalUI.presetsOpen = false;
        }
    }

    if (professionalUI.IsRunClicked(sw) || IsKeyPressed(KEY_F5)) { if (circuitManager->IsPlaying()) StopSimulation(); else RunSimulation(); }
    if (professionalUI.IsFitClicked(sw) || IsKeyPressed(KEY_HOME)) FitCircuitToScreen();
    if (professionalUI.IsLangClicked(sw))  TextRenderer::isArabic   = !TextRenderer::isArabic;
    if (professionalUI.IsThemeClicked(sw)) TextRenderer::isDarkMode = !TextRenderer::isDarkMode;
    HandleSidebarActions();

    // ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ« ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¹ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ¯ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€  ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¾ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ­ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آµ (ط·آ·ط¢آ·ط·آ¢ط¢آ·ط·آ·ط¢آ¢ط·آ¢ط¢آ§ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط£آ¢أ¢â€ڑآ¬ط¹â€ ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ¦ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ·ط¢آ¸ط·آ¢ط¢آ¹ط·آ·ط¢آ·ط·آ¢ط¢آ¸ط·آ£ط¢آ¢ط£آ¢أ¢â‚¬ع‘ط¢آ¬ط·آ¢ط¢آ )
    bool rerun = false;
    if (propertiesPanel.UpdateInteractive(selectedComponent, sw, sh) && circuitManager->IsPlaying()) {
        rerun = true;
    }

    Vector2 mw = GetScreenToWorld2D(GetMousePosition(), wsCamera->GetCamera());
    if (inW) {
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
        if (IsKeyPressed(KEY_R)) for (auto& c : workspaceComponents) if (c->GetIsSelected()) c->Rotate();
        if (IsKeyPressed(KEY_DELETE)) DeleteSelected();
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_D)) DuplicateSelected();
    }
    if ((IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) && isDrawingWire) {
        isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear();
    }

    Pin* hp = nullptr;
    if (inW) {
        for (auto& c : workspaceComponents) {
            for (auto& p : c->GetPins()) {
                float dx = mw.x-p.worldPosition.x, dy = mw.y-p.worldPosition.y;
                if (dx*dx+dy*dy < 169.0f) { hp = &p; break; }
            }
            if (hp) break;
        }
    }

    if (inW && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !ed) {
        if (isDrawingWire) {
            if (hp && hp != wireStartPin) {
                Wire w(wireStartPos, hp->worldPosition);
                w.connectedStartPin = wireStartPin; w.connectedEndPin = hp; w.waypoints = currentWireWaypoints;
                wires.push_back(w); isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear(); StopSimulation();
            } else if (!hp) {
                Wire* hw = nullptr;
                for (auto& w : wires) if (w.HitTest(mw, 8) && w.connectedStartPin && w.connectedStartPin != wireStartPin) { hw = &w; break; }
                if (hw) {
                    currentWireWaypoints.push_back(SnapToGrid(mw));
                    Wire w(wireStartPos, hw->connectedStartPin->worldPosition);
                    w.connectedStartPin = wireStartPin; w.connectedEndPin = hw->connectedStartPin; w.waypoints = currentWireWaypoints;
                    wires.push_back(w); isDrawingWire = false; wireStartPin = nullptr; currentWireWaypoints.clear(); StopSimulation();
                } else currentWireWaypoints.push_back(SnapToGrid(mw));
            }
        } else if (hp) {
            isDrawingWire = true; wireStartPin = hp; wireStartPos = hp->worldPosition; currentWireWaypoints.clear();
        } else {
            bool hc = false;
            for (auto it = workspaceComponents.rbegin(); it != workspaceComponents.rend(); ++it) {
                Vector2 p = (*it)->GetPosition(); float dx = mw.x-p.x, dy = mw.y-p.y;
                if (dx*dx+dy*dy < 1200.0f) {
                    if (!IsKeyDown(KEY_LEFT_CONTROL)) for (auto& o : workspaceComponents) o->SetIsSelected(false);
                    (*it)->SetIsSelected(true); selectedComponent = it->get();
                    isPressingComponent = true; isDraggingComponent = false; dragStartMouse = GetMousePosition(); hc = true; break;
                }
            }
            if (hc) { for (auto& w : wires) w.isSelected = false; }
            else {
                for (auto& c : workspaceComponents) c->SetIsSelected(false);
                selectedComponent = nullptr; propertiesPanel.Clear();
                bool hw = false;
                for (auto& w : wires) { if (!hw && w.HitTest(mw, 8)) { w.isSelected = true; hw = true; } else w.isSelected = false; }
            }
        }
    }

    if (isPressingComponent && IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !ed && !isDrawingWire) {
        Vector2 cm = GetMousePosition();
        if (std::hypot(cm.x-dragStartMouse.x, cm.y-dragStartMouse.y) > 5.0f) isDraggingComponent = true;
        if (isDraggingComponent) {
            Vector2 md = GetMouseDelta();
            Vector2 dw = {md.x/wsCamera->GetCamera().zoom, md.y/wsCamera->GetCamera().zoom};
            for (auto& c : workspaceComponents) if (c->GetIsSelected()) c->SetPosition({c->GetPosition().x+dw.x, c->GetPosition().y+dw.y});
        }
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        if (isDraggingComponent) for (auto& c : workspaceComponents) if (c->GetIsSelected()) c->SetPosition(SnapToGrid(c->GetPosition()));
        isPressingComponent = isDraggingComponent = false;
    }

    if (rerun) RunSimulation(); else circuitManager->Update(GetFrameTime());

            if (circuitManager->HasData()) {
        // 1. ط´ط§ط´ط© ط§ظ„ط¹ظ†طµط± ط§ظ„ظ…ط­ط¯ط¯ ط¹ظ„ظ‰ ط­ط¯ط© (ط¬ظ‡ط¯ + طھظٹط§ط±)
        std::vector<ScopeTrace> compTraces;
        Wire* selWire = nullptr;
        for (auto& w : wires) if (w.isSelected) { selWire = &w; break; }
        if (selectedComponent && !selectedComponent->GetPins().empty()) {
            std::vector<float> vW = propertiesPanel.useNodeRef
                ? circuitManager->GetNodeVoltageWaveform(selectedComponent->GetPins()[0].netNode)
                : circuitManager->GetComponentVoltageWaveform(selectedComponent);
            compTraces.push_back({selectedComponent->GetId()+"(V)", {60,245,145,255}, vW});
            compTraces.push_back({selectedComponent->GetId()+"(I)", {255,195,65,255}, circuitManager->GetComponentCurrentWaveform(selectedComponent)});
        } else if (selWire && selWire->connectedStartPin) {
            compTraces.push_back({"Wire(V)", {60,245,145,255}, circuitManager->GetNodeVoltageWaveform(selWire->connectedStartPin->netNode)});
        }

        // 2. ط´ط§ط´ط© طھط°ط¨ط°ط¨ ط§ظ„ط¯ط§ط¦ط±ط© ط¨ط§ظ„ظƒط§ظ…ظ„ (ط¬ظ…ظٹط¹ ط§ظ„ظ…ط³ط§ط¨ظٹط± + ط¬ظ…ظٹط¹ ط§ظ„ط¹ظ‚ط¯ ط§ظ„ظ†ط´ط·ط© ط­طھظ‰ 6 ظ‚ظ†ظˆط§طھ)
        std::vector<ScopeTrace> circTraces;
        std::vector<int> usedNodes;
        static const Color PAL[6] = {{255,220,50,255},{40,225,255,255},{255,95,220,255},{80,250,125,255},{255,150,55,255},{130,175,255,255}};
        for (int ch = 1; ch <= 4; ++ch) {
            for (const auto& c : workspaceComponents) {
                auto* vp = dynamic_cast<VoltageProbe*>(c.get());
                if (vp && vp->channel == ch && !vp->GetPins().empty()) {
                    int nd = vp->GetPins()[0].netNode;
                    circTraces.push_back({vp->value, vp->GetChannelColor(), circuitManager->GetNodeVoltageWaveform(nd)});
                    usedNodes.push_back(nd); break;
                }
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
    const auto& th = TextRenderer::Theme(); const float g = 20.0f;
    Camera2D cam = wsCamera->GetCamera();
    Vector2 tl = GetScreenToWorld2D({270,68}, cam), br = GetScreenToWorld2D({(float)(GetScreenWidth()-360),(float)(GetScreenHeight()-34-propertiesPanel.GetScopeHeight())}, cam);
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

        Vector2 mw = GetScreenToWorld2D(GetMousePosition(), wsCamera->GetCamera()); Pin* hp = nullptr;
        if (IsMouseInWorkspace()) for (auto& c : workspaceComponents) { for (auto& p : c->GetPins()) { float dx=mw.x-p.worldPosition.x, dy=mw.y-p.worldPosition.y; if (dx*dx+dy*dy<169.0f){ hp=&p; break; } } if (hp) break; }
        if (isDrawingWire) {
            DrawCircleV(wireStartPos, 5.5f, GREEN);
            Vector2 ep = hp ? hp->worldPosition : SnapToGrid(mw), last = wireStartPos;
            for (const auto& wp : currentWireWaypoints) { Vector2 c={wp.x,last.y}; DrawLineEx(last,c,2.6f,ORANGE); DrawLineEx(c,wp,2.6f,ORANGE); last=wp; }
            Vector2 fc={ep.x,last.y}; DrawLineEx(last,fc,2.6f,ORANGE); DrawLineEx(fc,ep,2.6f,ORANGE);
            if (hp) DrawCircleV(hp->worldPosition, 6.5f, LIME);
        } else if (hp) DrawCircleV(hp->worldPosition, 6.5f, Fade(LIME, 0.85f));
    wsCamera->End();

    sidebar.Draw(sh);
    propertiesPanel.DrawRightPanel(selectedComponent, sw, sh);
    propertiesPanel.DrawDualScopeDock(sw, sh);
    professionalUI.DrawTopBar(sw, circuitManager->IsPlaying(), circuitManager->GetCurrentSimTime()*1000.0);
    professionalUI.DrawBottomBar(sw, sh, (int)workspaceComponents.size(), (int)wires.size(), wsCamera->GetCamera().zoom);
    professionalUI.DrawPresetsDropdown(sw);

    if (errorTimer > 0.0f && !errorMessage.empty()) {
        float bw = TextRenderer::Measure(errorMessage, 15.0f) + 44.0f;
        Rectangle toast = {(sw-bw)*0.5f, 68, bw, 40};
        DrawRectangleRounded(toast, 0.25f, 6, Fade({200,42,50,255}, 0.95f));
        TextRenderer::DrawCentered(errorMessage, toast, 15.0f, WHITE);
    }
    EndDrawing();
}

void Application::Run() { Init(); while (!WindowShouldClose()) { Update(); Render(); } }