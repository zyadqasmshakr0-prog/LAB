#pragma once
#include "../Libraries/raylib/raylib.h"
#include "../Graphics/camera.h"
#include "../Components/Component.h"
#include "../Components/wire.h"
#include "../Simulation/CircuitManager.h"
#include "../UI/ProfessionalUI.h"
#include "../UI/PropertiesPanel.h"
#include "../UI/Sidebar.h"
#include <vector>
#include <memory>
#include <string>

class Application {
public:
    Application(int width, int height, const char* title);
    ~Application();
    void Run();
private:
    int windowWidth, windowHeight; const char* windowTitle;
    WorkspaceCamera* wsCamera = nullptr;
    CircuitManager* circuitManager = nullptr;
    std::vector<std::unique_ptr<Component>> workspaceComponents;
    std::vector<Wire> wires;
    int nextComponentNumber = 1;
    Component* selectedComponent = nullptr;

    // أزرار التحكم بالواجهات واللمس
    bool showSidebar = true;
    bool showInspector = true;
    bool showScopes = true;
    bool panLockMode = false; // عند التفعيل: يمنع تحريك العناصر ويجعل اللمس يحرك الشاشة فقط

    bool isPressingComponent = false, isDraggingComponent = false, isPanningEmpty = false, isDrawingWire = false;
    Vector2 dragStartMouse = {0,0}, wireStartPos = {0,0};
    double lastTapTime = -10.0; Vector2 lastTapPos = {0,0};
    Pin* wireStartPin = nullptr;
    std::vector<Vector2> currentWireWaypoints;
    std::string errorMessage; float errorTimer = 0.0f;
    Sidebar sidebar; PropertiesPanel propertiesPanel; ProfessionalUI professionalUI;

    void Init(); void Update(); void Render();
    void RunSimulation(); void StopSimulation();
    void HandleSidebarActions(); void DuplicateSelected(); void DeleteSelected(); void ClearWorkspace();
    void LoadPresetCircuit(int presetIndex);
    void FitCircuitToScreen();
    void DrawWorkspaceGrid() const; void DrawWireJunctions() const;
    bool IsAnyComponentEditing() const; bool IsMouseInWorkspace() const;
    static Vector2 SnapToGrid(Vector2 p, float g = 20.0f);
};