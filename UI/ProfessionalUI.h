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
    int  GetClickedPresetIndex() const;
    bool IsMouseOverDropdown() const;
    bool IsRunClicked(int sw) const;
    bool IsFitClicked(int sw) const;
    bool IsLangClicked(int sw) const;
    bool IsThemeClicked(int sw) const;
private:
    Rectangle RUndo()  const { return { 66, 11,  42, 42}; }
    Rectangle RRedo()  const { return {112, 11,  42, 42}; }
    Rectangle RSide()  const { return {160, 11,  78, 42}; }
    Rectangle RProp()  const { return {242, 11,  78, 42}; }
    Rectangle RScope() const { return {324, 11,  78, 42}; }
    Rectangle RPan()   const { return {406, 11, 112, 42}; }
    Rectangle RPres()  const { return {522, 11, 116, 42}; }
    Rectangle RDrop()  const { return {522, 58, 280, 266}; }
    Rectangle RRun(int sw)   const { return {(float)sw-104, 11, 94, 42}; }
    Rectangle RFit(int sw)   const { return {(float)sw-178, 11, 68, 42}; }
    Rectangle RLang(int sw)  const { return {(float)sw-236, 11, 52, 42}; }
    Rectangle RTheme(int sw) const { return {(float)sw-304, 11, 62, 42}; }
};