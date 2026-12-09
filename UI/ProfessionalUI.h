#pragma once
#include "../Libraries/raylib/raylib.h"
class ProfessionalUI {
public:
    bool presetsOpen = false;
    void DrawTopBar(int sw, bool running, bool showSide, bool showProp, bool showScope, bool panLock, bool canUndo, bool canRedo);
    void DrawPresetsDropdown(int sw);
    void DrawBottomBar(int sw, int sh, int comps, int wires, float zoom, bool panLock);

    bool IsUndoClicked() const;
    bool IsRedoClicked() const;
    bool IsSideToggleClicked() const;
    bool IsPropToggleClicked() const;
    bool IsScopeToggleClicked() const;
    bool IsPanToggleClicked() const;
    bool IsPresetsBtnClicked() const;
    bool IsProjectsBtnClicked() const;
    int  GetClickedPresetIndex() const;
    bool IsMouseOverDropdown() const;
    bool IsRunClicked(int sw) const;
    bool IsFitClicked(int sw) const;
    bool IsLangClicked(int sw) const;
    bool IsThemeClicked(int sw) const;
private:
    Rectangle RUndo()  const { return { 58, 11,  38, 42}; }
    Rectangle RRedo()  const { return {100, 11,  38, 42}; }
    Rectangle RSide()  const { return {144, 11,  72, 42}; }
    Rectangle RProp()  const { return {220, 11,  72, 42}; }
    Rectangle RScope() const { return {296, 11,  72, 42}; }
    Rectangle RPan()   const { return {372, 11, 102, 42}; }
    Rectangle RPres()  const { return {478, 11, 104, 42}; }
    Rectangle RProj()  const { return {586, 11,  86, 42}; }
    Rectangle RDrop()  const { return {478, 58, 280, 266}; }
    Rectangle RRun(int sw)   const { return {(float)sw-102, 11, 92, 42}; }
    Rectangle RFit(int sw)   const { return {(float)sw-172, 11, 64, 42}; }
    Rectangle RLang(int sw)  const { return {(float)sw-226, 11, 48, 42}; }
    Rectangle RTheme(int sw) const { return {(float)sw-290, 11, 58, 42}; }
};