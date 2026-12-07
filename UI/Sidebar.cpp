#include "Sidebar.h"
#include "../Graphics/TextRenderer.h"
#include <algorithm>
#include <cmath>

Sidebar::Sidebar() : panel({0,64,265,600}), scrollOffset(0), maxScroll(0) {
    items = {
        {"POWER & CONTROL",true},{"Battery",false},{"ACSource",false},{"CurrentSource",false},{"Ground",false},
        {"Switch",false},{"SPDTSwitch",false},{"PushButton",false},{"Fuse",false},{"Relay",false},
        {"PASSIVE",true},{"Resistor",false},{"VarResistor",false},{"Capacitor",false},{"ElectrolyticCap",false},{"Inductor",false},{"Transformer",false},
        {"SEMICONDUCTORS",true},{"Diode",false},{"ZenerDiode",false},{"LED",false},{"Transistor",false},{"TransistorPNP",false},{"MOSFET",false},{"MOSFETP",false},
        {"LOADS & METERS",true},{"Lamp",false},{"DCMotor",false},{"Voltmeter",false},{"Ammeter",false},{"VoltageProbe",false},
        {"TOOLS",true},{"Rotate",false},{"Duplicate",false},{"Delete",false},{"Clear All",false}
    };
}
Rectangle Sidebar::GetListArea() const { return {panel.x, panel.y+32.0f, panel.width-20.0f, std::max(60.0f, panel.height-64.0f)}; }
Rectangle Sidebar::GetItemRect(int idx) const {
    float y = panel.y + 36.0f - scrollOffset;
    for (int i=0; i<idx; ++i) y += items[i].isHeader ? 28.0f : 42.0f;
    return {10.0f, y, 228.0f, items[idx].isHeader ? 22.0f : 36.0f};
}
bool Sidebar::IsMouseOver(bool visible) const { return visible && CheckCollisionPointRec(GetMousePosition(), panel); }

void Sidebar::Update(int sh, bool visible) {
    hasTapClick = false;
    panel.height = (float)(sh - 64 - 34);
    if (!visible) { touchSwiping = draggingBar = false; return; }

    Rectangle la = GetListArea();
    Rectangle bUp = {10, panel.y+3, panel.width-20, 26}, bDn = {10, panel.y+panel.height-29, panel.width-20, 26};
    Rectangle trk = {panel.width-16, la.y, 12, la.height};
    float tot = 20.0f; for (const auto& it : items) tot += it.isHeader ? 28.0f : 42.0f;
    maxScroll = std::max(0.0f, tot - la.height);

    Vector2 m = GetMousePosition(); float dt = GetFrameTime();
    if (IsMouseOver(true)) {
        scrollOffset -= GetMouseWheelMove() * 54.0f;
        if (IsKeyDown(KEY_UP))   scrollOffset -= 400.0f * dt;
        if (IsKeyDown(KEY_DOWN)) scrollOffset += 400.0f * dt;
    }
    if (CheckCollisionPointRec(m, bUp) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) scrollOffset -= 400.0f * dt;
    if (CheckCollisionPointRec(m, bDn) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) scrollOffset += 400.0f * dt;

    // شريط التمرير
    if (maxScroll > 0.0f) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, trk)) draggingBar = true;
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) draggingBar = false;
        if (draggingBar && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) scrollOffset = ((m.y - trk.y) / std::max(1.0f, trk.height)) * maxScroll;
    } else draggingBar = false;

    // سحب اللمس السلس للأعلى والأسفل فوق القائمة مباشرة
    if (!draggingBar) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, la)) {
            touchSwiping = true; didSwipe = false; touchDownPos = m; lastTouchY = m.y;
        }
        if (touchSwiping && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            float dy = m.y - lastTouchY; lastTouchY = m.y;
            if (std::hypot(m.x - touchDownPos.x, m.y - touchDownPos.y) > 10.0f) {
                didSwipe = true;
                scrollOffset -= dy;
            }
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && touchSwiping) {
            if (!didSwipe && CheckCollisionPointRec(m, la)) { hasTapClick = true; tapReleasePos = m; }
            touchSwiping = false;
        }
    }
    scrollOffset = std::max(0.0f, std::min(scrollOffset, maxScroll));
}

void Sidebar::Draw(int sh, bool visible) {
    if (!visible) return;
    const auto& th = TextRenderer::Theme();
    panel.height = (float)(sh - 64 - 34);
    DrawRectangleRec(panel, th.panelBg);
    DrawLine((int)panel.width, (int)panel.y, (int)panel.width, (int)(panel.y+panel.height), th.panelBorder);
    Rectangle la = GetListArea();
    Rectangle bUp = {10, panel.y+3, panel.width-20, 26}, bDn = {10, panel.y+panel.height-29, panel.width-20, 26};
    Rectangle trk = {panel.width-16, la.y, 12, la.height};
    float tot = 20.0f; for (const auto& it : items) tot += it.isHeader ? 28.0f : 42.0f;
    Vector2 m = GetMousePosition();

    DrawRectangleRounded(bUp, 0.25f, 4, CheckCollisionPointRec(m,bUp) ? th.buttonHover : th.buttonBg);
    DrawTriangle({bUp.x+bUp.width*0.5f, bUp.y+6},{bUp.x+bUp.width*0.5f-8, bUp.y+19},{bUp.x+bUp.width*0.5f+8, bUp.y+19},(scrollOffset>0.5f)?th.accent:th.textMuted);

    BeginScissorMode((int)la.x, (int)la.y, (int)la.width, (int)la.height);
    for (int i=0; i<(int)items.size(); ++i) {
        Rectangle r = GetItemRect(i); std::string txt = TextRenderer::Tr(items[i].id.c_str());
        if (items[i].isHeader) {
            float tx = TextRenderer::isArabic ? (r.x+r.width-TextRenderer::Measure(txt,13.5f)-6) : (r.x+6);
            TextRenderer::Draw(txt, tx, r.y+4, 13.5f, th.accent);
        } else {
            bool hv = CheckCollisionPointRec(m, la) && CheckCollisionPointRec(m, r);
            bool dg = (items[i].id=="Delete" || items[i].id=="Clear All");
            DrawRectangleRounded(r, 0.22f, 6, hv ? (dg?Color{150,42,50,255}:th.buttonHover) : th.buttonBg);
            DrawRectangleRoundedLines(r, 0.22f, 6, 1.2f, hv ? th.accent : th.panelBorder);
            float tx = TextRenderer::isArabic ? (r.x+r.width-TextRenderer::Measure(txt,15.5f)-12) : (r.x+12);
            TextRenderer::Draw(txt, tx, r.y+9, 15.5f, dg ? (hv?WHITE:Color{240,95,95,255}) : th.textMain);
        }
    }
    EndScissorMode();

    DrawRectangleRounded(bDn, 0.25f, 4, CheckCollisionPointRec(m,bDn) ? th.buttonHover : th.buttonBg);
    DrawTriangle({bDn.x+bDn.width*0.5f-8, bDn.y+7},{bDn.x+bDn.width*0.5f, bDn.y+20},{bDn.x+bDn.width*0.5f+8, bDn.y+7},(scrollOffset<maxScroll-0.5f)?th.accent:th.textMuted);
    if (maxScroll > 0.0f) {
        DrawRectangleRounded(trk, 0.5f, 4, th.buttonBg);
        float bh = std::max(40.0f, trk.height * (la.height / tot));
        float by = trk.y + (scrollOffset / maxScroll) * (trk.height - bh);
        DrawRectangleRounded({trk.x+1, by, trk.width-2, bh}, 0.5f, 4, draggingBar ? SKYBLUE : th.accent);
    }
}
bool Sidebar::IsButtonPressed(const std::string& id) const {
    if (!hasTapClick) return false;
    for (int i=0; i<(int)items.size(); ++i)
        if (!items[i].isHeader && items[i].id == id) return CheckCollisionPointRec(tapReleasePos, GetItemRect(i));
    return false;
}