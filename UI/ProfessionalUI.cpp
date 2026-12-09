#include "ProfessionalUI.h"
#include "../Graphics/TextRenderer.h"

static void TBtn(Rectangle r, const std::string& s, Color bg, Color hv, Color tc, Color bd, float fs = 13.5f) {
    bool h = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRounded(r, 0.24f, 8, h ? hv : bg);
    DrawRectangleRoundedLines(r, 0.24f, 8, 1.2f, bd);
    TextRenderer::DrawCentered(s, r, fs, tc);
}

static void DrawCurvedArrowBtn(Rectangle r, bool isUndo, bool enabled) {
    const auto& th = TextRenderer::Theme();
    bool h = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRounded(r, 0.24f, 8, h ? th.buttonHover : th.buttonBg);
    DrawRectangleRoundedLines(r, 0.24f, 8, 1.2f, enabled ? th.accent : th.panelBorder);
    Color col = enabled ? th.textMain : Fade(th.textMuted, 0.35f);
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.5f;
    if (isUndo) {
        DrawLineEx({cx - 7, cy - 3}, {cx + 4, cy - 3}, 2.4f, col);
        DrawLineEx({cx + 4, cy - 3}, {cx + 8, cy + 1}, 2.4f, col);
        DrawLineEx({cx + 8, cy + 1}, {cx + 8, cy + 7}, 2.4f, col);
        DrawLineEx({cx + 8, cy + 7}, {cx - 2, cy + 7}, 2.4f, col);
        DrawTriangle({cx - 11, cy - 3}, {cx - 3, cy + 3}, {cx - 3, cy - 9}, col);
    } else {
        DrawLineEx({cx + 7, cy - 3}, {cx - 4, cy - 3}, 2.4f, col);
        DrawLineEx({cx - 4, cy - 3}, {cx - 8, cy + 1}, 2.4f, col);
        DrawLineEx({cx - 8, cy + 1}, {cx - 8, cy + 7}, 2.4f, col);
        DrawLineEx({cx - 8, cy + 7}, {cx + 2, cy + 7}, 2.4f, col);
        DrawTriangle({cx + 11, cy - 3}, {cx + 3, cy - 9}, {cx + 3, cy + 3}, col);
    }
}

void ProfessionalUI::DrawTopBar(int sw, bool running, bool showSide, bool showProp, bool showScope, bool panLock, bool canUndo, bool canRedo) {
    const auto& th = TextRenderer::Theme();
    DrawRectangle(0, 0, sw, 64, th.panelBg);
    DrawLine(0, 64, sw, 64, th.panelBorder);
    TextRenderer::Draw("SHST", 8, 19, 18.0f, th.accent);

    DrawCurvedArrowBtn(RUndo(), true,  canUndo);
    DrawCurvedArrowBtn(RRedo(), false, canRedo);

    Color onBg = {36, 86, 165, 255}, onHv = {50, 110, 200, 255};
    TBtn(RSide(),  TextRenderer::Tr("ElementsBtn"), showSide?onBg:th.buttonBg, showSide?onHv:th.buttonHover, showSide?WHITE:th.textMain, showSide?th.accent:th.panelBorder, 13.0f);
    TBtn(RProp(),  TextRenderer::Tr("PropsBtn"),    showProp?onBg:th.buttonBg, showProp?onHv:th.buttonHover, showProp?WHITE:th.textMain, showProp?th.accent:th.panelBorder, 13.0f);
    TBtn(RScope(), TextRenderer::Tr("ScopesBtn"),   showScope?Color{110,55,175,255}:th.buttonBg, showScope?Color{135,72,205,255}:th.buttonHover, showScope?WHITE:th.textMain, showScope?PURPLE:th.panelBorder, 13.0f);

    Color pBg = panLock ? Color{210,110,20,255} : th.buttonBg;
    Color pHv = panLock ? Color{235,135,35,255} : th.buttonHover;
    TBtn(RPan(), TextRenderer::Tr(panLock ? "PanLock" : "EditMode"), pBg, pHv, panLock?WHITE:th.textMain, panLock?ORANGE:th.panelBorder, 12.5f);

    TBtn(RPres(), TextRenderer::Tr("Ready Circuits"), {32,102,155,255}, {46,125,185,255}, WHITE, SKYBLUE, 13.0f);
    TBtn(RProj(), TextRenderer::Tr("ProjectsBtn"),    {24,132,126,255}, {36,162,154,255}, WHITE, {80,215,205,255}, 13.5f);

    TBtn(RTheme(sw), TextRenderer::Tr(TextRenderer::isDarkMode ? "Light" : "Dark"), th.buttonBg, th.buttonHover, th.textMain, th.panelBorder, 13.0f);
    TBtn(RLang(sw),  TextRenderer::isArabic ? "EN" : "\u0639\u0631\u0628\u064A", th.buttonBg, th.buttonHover, th.accent, th.panelBorder, 13.0f);
    TBtn(RFit(sw),   TextRenderer::Tr("Fit"), th.buttonBg, th.buttonHover, th.textMain, th.panelBorder, 13.0f);
    TBtn(RRun(sw),   TextRenderer::Tr(running ? "STOP" : "RUN"), running?Color{205,50,58,255}:Color{32,160,82,255}, running?Color{230,68,76,255}:Color{44,188,98,255}, WHITE, Fade(WHITE,0.25f), 14.5f);
}

void ProfessionalUI::DrawPresetsDropdown(int sw) {
    (void)sw; if (!presetsOpen) return;
    const auto& th = TextRenderer::Theme(); Rectangle box = RDrop();
    DrawRectangleRounded(box, 0.06f, 8, th.panelBg);
    DrawRectangleRoundedLines(box, 0.06f, 8, 1.8f, th.accent);
    const char* keys[6] = {"Demo1","Demo2","Demo3","Demo4","Demo5","Demo6"};
    Vector2 m = GetMousePosition();
    for (int i = 0; i < 6; ++i) {
        Rectangle it = {box.x + 10, box.y + 10 + i*42.0f, box.width - 20, 36.0f};
        bool hv = CheckCollisionPointRec(m, it);
        DrawRectangleRounded(it, 0.2f, 6, hv ? th.buttonHover : th.buttonBg);
        std::string txt = TextRenderer::Tr(keys[i]);
        float tx = TextRenderer::isArabic ? (it.x + it.width - TextRenderer::Measure(txt, 15.0f) - 12.0f) : (it.x + 12.0f);
        TextRenderer::Draw(txt, tx, it.y + 9.0f, 15.0f, hv ? th.accent : th.textMain);
    }
}

void ProfessionalUI::DrawBottomBar(int sw, int sh, int comps, int wires, float zoom, bool panLock) {
    const auto& th = TextRenderer::Theme(); int y = sh - 34;
    DrawRectangle(0, y, sw, 34, th.panelBg); DrawLine(0, y, sw, y, th.panelBorder);
    DrawCircle(18, y+17, 6, panLock ? ORANGE : Color{45,205,115,255});
    TextRenderer::Draw(TextRenderer::Tr(panLock ? "PanLock" : "NGSPICE Ready"), 32, (float)(y+8), 14.0f, panLock ? ORANGE : th.textMain);
    TextRenderer::Draw(TextFormat("C:%d  W:%d  Zoom:%d%%", comps, wires, (int)(zoom*100)), 240, (float)(y+8), 14.0f, th.textMuted);
    TextRenderer::Draw(TextFormat("%d FPS", GetFPS()), (float)(sw-76), (float)(y+8), 14.0f, th.textMuted);
}

bool ProfessionalUI::IsUndoClicked()        const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RUndo()); }
bool ProfessionalUI::IsRedoClicked()        const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RRedo()); }
bool ProfessionalUI::IsSideToggleClicked()  const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RSide()); }
bool ProfessionalUI::IsPropToggleClicked()  const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RProp()); }
bool ProfessionalUI::IsScopeToggleClicked() const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RScope()); }
bool ProfessionalUI::IsPanToggleClicked()   const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RPan()); }
bool ProfessionalUI::IsPresetsBtnClicked()  const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RPres()); }
bool ProfessionalUI::IsProjectsBtnClicked() const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RProj()); }
bool ProfessionalUI::IsMouseOverDropdown()  const { return presetsOpen && CheckCollisionPointRec(GetMousePosition(), RDrop()); }
bool ProfessionalUI::IsRunClicked(int sw)   const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RRun(sw)); }
bool ProfessionalUI::IsFitClicked(int sw)   const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RFit(sw)); }
bool ProfessionalUI::IsLangClicked(int sw)  const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RLang(sw)); }
bool ProfessionalUI::IsThemeClicked(int sw) const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RTheme(sw)); }
int  ProfessionalUI::GetClickedPresetIndex() const {
    if (!presetsOpen || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return 0;
    Rectangle box = RDrop(); Vector2 m = GetMousePosition();
    for (int i=0;i<6;++i) if (CheckCollisionPointRec(m, {box.x+10, box.y+10+i*42.0f, box.width-20, 36.0f})) return i+1;
    return 0;
}