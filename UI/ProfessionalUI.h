#pragma once
#include "../Libraries/raylib/raylib.h"
class ProfessionalUI {
public:
    bool presetsOpen = false;
    void DrawTopBar(int sw, bool running, double simMs);
    void DrawPresetsDropdown(int sw);
    void DrawBottomBar(int sw, int sh, int comps, int wires, float zoom);
    bool IsRunClicked(int sw) const;
    bool IsPresetsBtnClicked(int sw) const;
    int  GetClickedPresetIndex(int sw) const;
    bool IsMouseOverDropdown(int sw) const;
    bool IsFitClicked(int sw) const;
    bool IsLangClicked(int sw) const;
    bool IsThemeClicked(int sw) const;
private:
    Rectangle RRun(int sw)     const { return {(float)sw-128, 12, 114, 44}; }
    Rectangle RFit(int sw)     const { return {(float)sw-224, 12,  88, 44}; }
    Rectangle RLang(int sw)    const { return {(float)sw-306, 12,  74, 44}; }
    Rectangle RTheme(int sw)   const { return {(float)sw-396, 12,  82, 44}; }
    Rectangle RPresets(int sw) const { return {282.0f, 12.0f, 176.0f, 44.0f}; }
    Rectangle RDrop(int sw)    const { return {282.0f, 60.0f, 290.0f, 266.0f}; }
};