#pragma once
#include "../Libraries/raylib/raylib.h"
class ProfessionalUI {
public:
    bool presetsOpen = false;
    void DrawTopBar(int sw, bool running, bool showSide, bool showProp, bool showScope, bool panLock);
    void DrawPresetsDropdown(int sw);
    void DrawBottomBar(int sw, int sh, int comps, int wires, float zoom, bool panLock);

    bool IsSideToggleClicked() const;
    bool IsPropToggleClicked() const;
    bool IsScopeToggleClicked() const;
    bool IsPanToggleClicked() const;
    bool IsPresetsBtnClicked() const;
    int  GetClickedPresetIndex() const;
    bool IsMouseOverDropdown() const;
    bool IsRunClicked(int sw) const;
    bool IsFitClicked(int sw) const;
    bool IsLangClicked(int sw) const;
    bool IsThemeClicked(int sw) const;
private:
    Rectangle RSide()  const { return { 84, 11,  86, 42}; }
    Rectangle RProp()  const { return {176, 11,  86, 42}; }
    Rectangle RScope() const { return {268, 11,  86, 42}; }
    Rectangle RPan()   const { return {360, 11, 120, 42}; }
    Rectangle RPres()  const { return {486, 11, 126, 42}; }
    Rectangle RDrop()  const { return {486, 58, 280, 266}; }
    Rectangle RRun(int sw)   const { return {(float)sw-106, 11, 96, 42}; }
    Rectangle RFit(int sw)   const { return {(float)sw-184, 11, 72, 42}; }
    Rectangle RLang(int sw)  const { return {(float)sw-246, 11, 56, 42}; }
    Rectangle RTheme(int sw) const { return {(float)sw-318, 11, 66, 42}; }
};