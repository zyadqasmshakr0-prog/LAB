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

struct CompSnapshot {
    std::string type, id, value, e1, e2, e3;
    Vector2 pos; float rot = 0.0f, fVal = 50.0f;
    bool bVal = false; int iVal = 1;
};
struct WireSnapshot {
    int c1 = -1, p1 = -1, c2 = -1, p2 = -1;
    std::vector<Vector2> waypoints;
};
struct CircuitSnapshot {
    std::vector<CompSnapshot> comps;
    std::vector<WireSnapshot> wires;
    int nextNum = 1;
};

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

    // سجل التراجع والإعادة (Undo / Redo حتى 40 خطوة)
    std::vector<CircuitSnapshot> undoStack;
    std::vector<CircuitSnapshot> redoStack;

    // التحكم في اللوحات واللمس
    bool showSidebar = true, showInspector = true, showScopes = true, panLockMode = false;

    // نظام الضغطة المطوّلة للتحريك والضغطة القصيرة للتحديد
    Component* holdingComponent = nullptr;
    float holdTimer = 0.0f;
    bool isDraggingComponent = false, isPanningEmpty = false, isDrawingWire = false;
    Vector2 pressScreenPos = {0,0}, dragOffsetWorld = {0,0}, wireStartPos = {0,0};
    double lastTapTime = -10.0; Vector2 lastTapPos = {0,0};
    Pin* wireStartPin = nullptr;
    std::vector<Vector2> currentWireWaypoints;
    std::string errorMessage; float errorTimer = 0.0f;
    Sidebar sidebar; PropertiesPanel propertiesPanel; ProfessionalUI professionalUI;

    void Init(); void Update(); void Render();
    CircuitSnapshot CaptureSnapshot() const;
    void RestoreSnapshot(const CircuitSnapshot& snap);
    void PushUndoState();
    void PerformUndo();
    void PerformRedo();

    void RunSimulation(); void StopSimulation();
    void HandleSidebarActions(); void DuplicateSelected(); void DeleteSelected(); void ClearWorkspace();
    void LoadPresetCircuit(int presetIndex);
    void FitCircuitToScreen();
    void DrawWorkspaceGrid() const; void DrawWireJunctions() const;
    Pin* FindClosestPin(Vector2 mw, float maxDist) const;
    bool IsPositionClear(Vector2 pos, const Component* ignore) const;
    Vector2 ClampToMinSpacing(Vector2 desired, const Component* ignore) const;
    Vector2 FindNearestFreeGridPos(Vector2 desired, const Component* ignore) const;
    bool IsAnyComponentEditing() const; bool IsMouseInWorkspace() const;
    static Vector2 SnapToGrid(Vector2 p, float g = 20.0f);
};