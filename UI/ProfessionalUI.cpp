#include "ProfessionalUI.h"
#include "../Graphics/TextRenderer.h"

static void TBtn(Rectangle r, const std::string& s, Color bg, Color hv, Color tc, Color bd) {
    bool h = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRounded(r, 0.24f, 8, h ? hv : bg);
    DrawRectangleRoundedLines(r, 0.24f, 8, 1.2f, bd);
    TextRenderer::DrawCentered(s, r, 16.0f, tc);
}
void ProfessionalUI::DrawTopBar(int sw, bool running, double simMs) {
    const auto& th = TextRenderer::Theme();
    DrawRectangle(0, 0, sw, 68, th.panelBg);
    DrawLine(0, 68, sw, 68, th.panelBorder);
    TextRenderer::Draw("SHST GBT", 18, 9, 26.0f, th.accent);
    TextRenderer::Draw(TextRenderer::Tr("HD Simulator"), 18, 39, 14.0f, th.textMuted);

    TBtn(RPresets(sw), TextRenderer::Tr("Ready Circuits"), {42,88,168,255}, {58,116,212,255}, WHITE, {88,150,240,255});
    if (running) {
        Rectangle sp = {472, 16, 134, 36};
        DrawRectangleRounded(sp, 0.3f, 6, Fade({30,180,95,255}, 0.22f));
        DrawRectangleRoundedLines(sp, 0.3f, 6, 1.0f, {55,215,120,255});
        TextRenderer::DrawCentered(TextFormat("T = %.1f ms", simMs), sp, 15.0f, {75,240,145,255});
    }
    TBtn(RTheme(sw), TextRenderer::Tr(TextRenderer::isDarkMode ? "Light" : "Dark"), th.buttonBg, th.buttonHover, th.textMain, th.panelBorder);
    TBtn(RLang(sw),  TextRenderer::isArabic ? "EN" : "\u0639\u0631\u0628\u064A", th.buttonBg, th.buttonHover, th.accent, th.panelBorder);
    TBtn(RFit(sw),   TextRenderer::Tr("Fit"), th.buttonBg, th.buttonHover, th.textMain, th.panelBorder);
    TBtn(RRun(sw),   TextRenderer::Tr(running ? "STOP" : "RUN"), running?Color{205,50,58,255}:Color{32,160,82,255}, running?Color{230,68,76,255}:Color{44,188,98,255}, WHITE, Fade(WHITE,0.25f));
}
void ProfessionalUI::DrawPresetsDropdown(int sw) {
    if (!presetsOpen) return;
    const auto& th = TextRenderer::Theme(); Rectangle box = RDrop(sw);
    DrawRectangleRounded(box, 0.06f, 8, th.panelBg);
    DrawRectangleRoundedLines(box, 0.06f, 8, 1.8f, th.accent);
    const char* keys[6] = {"Demo1","Demo2","Demo3","Demo4","Demo5","Demo6"};
    Vector2 m = GetMousePosition();
    for (int i = 0; i < 6; ++i) {
        Rectangle it = {box.x + 10, box.y + 10 + i*42.0f, box.width - 20, 36.0f};
        bool hv = CheckCollisionPointRec(m, it);
        DrawRectangleRounded(it, 0.2f, 6, hv ? th.buttonHover : th.buttonBg);
        std::string txt = TextRenderer::Tr(keys[i]);
        float tx = TextRenderer::isArabic ? (it.x + it.width - TextRenderer::Measure(txt, 15.5f) - 12.0f) : (it.x + 12.0f);
        TextRenderer::Draw(txt, tx, it.y + 9.0f, 15.5f, hv ? th.accent : th.textMain);
    }
}
void ProfessionalUI::DrawBottomBar(int sw, int sh, int comps, int wires, float zoom) {
    const auto& th = TextRenderer::Theme(); int y = sh - 34;
    DrawRectangle(0, y, sw, 34, th.panelBg); DrawLine(0, y, sw, y, th.panelBorder);
    DrawCircle(18, y+17, 6, {45,205,115,255});
    TextRenderer::Draw(TextRenderer::Tr("NGSPICE Ready"), 32, (float)(y+8), 15.0f, th.textMain);
    TextRenderer::Draw(TextFormat("C: %d   |   W: %d   |   Zoom: %d%%", comps, wires, (int)(zoom*100)), 255, (float)(y+8), 15.0f, th.textMuted);
    TextRenderer::Draw(TextFormat("%d FPS", GetFPS()), (float)(sw-80), (float)(y+8), 15.0f, th.textMuted);
}
bool ProfessionalUI::IsRunClicked(int sw)        const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RRun(sw)); }
bool ProfessionalUI::IsPresetsBtnClicked(int sw) const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RPresets(sw)); }
bool ProfessionalUI::IsMouseOverDropdown(int sw) const { return presetsOpen && CheckCollisionPointRec(GetMousePosition(), RDrop(sw)); }
bool ProfessionalUI::IsFitClicked(int sw)        const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RFit(sw)); }
bool ProfessionalUI::IsLangClicked(int sw)       const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RLang(sw)); }
bool ProfessionalUI::IsThemeClicked(int sw)      const { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), RTheme(sw)); }
int  ProfessionalUI::GetClickedPresetIndex(int sw) const {
    if (!presetsOpen || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return 0;
    Rectangle box = RDrop(sw); Vector2 m = GetMousePosition();
    for (int i=0;i<6;++i) if (CheckCollisionPointRec(m, {box.x+10, box.y+10+i*42.0f, box.width-20, 36.0f})) return i+1;
    return 0;
}