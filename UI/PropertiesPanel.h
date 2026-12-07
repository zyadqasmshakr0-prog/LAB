#pragma once
#include "../Libraries/raylib/raylib.h"
#include "../Components/Component.h"
#include <string>
#include <vector>

struct ScopeTrace { std::string label; Color color; std::vector<float> samples; };

class PropertiesPanel {
public:
    bool useNodeRef = true, triggerOn = true, autoScale = true;
    int  vDivIdx = 4, tDivIdx = 4;
    int  scopeSizeMode = 1; // 1 = Big (225px), 2 = Extra Large (350px)

    PropertiesPanel() = default;
    int  GetScopeHeight(bool showScopes) const { return !showScopes ? 0 : ((scopeSizeMode==2)?350:225); }
    bool UpdateInteractive(Component* comp, int sw, int sh, bool showSide, bool showProp, bool showScopes);
    void SetDualScopes(const std::vector<ScopeTrace>& compT, const std::vector<ScopeTrace>& circT, const std::vector<float>& tMs, float p);
    void Clear();
    void DrawRightPanel(Component* comp, int sw, int sh, bool showProp);
    void DrawDualScopeDock(int sw, int sh, bool showSide, bool showProp, bool showScopes);
    bool IsEditingText() const { return activeField >= 0; }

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