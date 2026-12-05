#pragma once
#include "../Libraries/raylib/raylib.h"
#include "../Components/Component.h"
#include <string>
#include <vector>

struct ScopeTrace {
    std::string label;
    Color color;
    std::vector<float> samples;
};

class PropertiesPanel {
public:
    bool useNodeRef = true;
    bool triggerOn  = true;
    bool autoScale  = true;
    int  vDivIdx    = 4;
    int  tDivIdx    = 4;
    int  scopeSizeMode = 1; // 0 = Hide (38px), 1 = Big (240px), 2 = Extra Large (380px)

    PropertiesPanel() = default;
    int  GetScopeHeight() const { return (scopeSizeMode==0)?38 : ((scopeSizeMode==2)?380:240); }
    bool UpdateInteractive(Component* comp, int sw, int sh);
    void SetDualScopes(const std::vector<ScopeTrace>& compTraces, const std::vector<ScopeTrace>& circTraces,
                       const std::vector<float>& tMs, float progress);
    void Clear();
    void DrawRightPanel(Component* comp, int sw, int sh);
    void DrawDualScopeDock(int sw, int sh);
    bool IsEditingText() const { return activeField >= 0; }
    bool IsMouseOver(int sw, int sh) const;

private:
    int activeField = -1;
    std::string editBuf;
    Component* lastComp = nullptr;
    std::vector<ScopeTrace> componentTraces, circuitTraces;
    std::vector<float> timeMs;
    float playbackProgress = 0.0f;

    struct FieldDef { std::string label; std::string* target; };
    std::vector<FieldDef> GetFieldsFor(Component* comp) const;
    void DrawSingleScope(Rectangle sc, const std::string& title, const std::vector<ScopeTrace>& traces, bool dualAxis);
};