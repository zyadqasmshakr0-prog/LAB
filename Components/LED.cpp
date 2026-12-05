#include "LED.h"
#include "../Graphics/TextRenderer.h"
#include <cmath>
#include <algorithm>
#include <sstream>

static const char* ALL_LED_COLORS[14] = {
    "Red","Green","Blue","Yellow","Orange","White","Cyan",
    "Purple","Pink","Magenta","Lime","Gold","SkyBlue","Violet"
};

LED::LED(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "LED"; unit = "";
    forwardVoltage = "2.0"; maxCurrentMa = "30"; seriesResistance = "10";
    std::string low = val; for (char& c : low) c = (char)std::tolower((unsigned char)c);
    if (low == "blue" || low == "white" || low == "cyan" || low == "skyblue") forwardVoltage = "3.2";
    else if (low == "green" || low == "yellow" || low == "lime") forwardVoltage = "2.2";
    pins.push_back(Pin("Anode", {-40,0})); pins.push_back(Pin("Cathode", {40,0}));
    UpdatePinsWorldPositions();
}

void LED::CycleColor() {
    int idx = 0;
    for (int i = 0; i < 14; ++i) {
        if (value == ALL_LED_COLORS[i]) { idx = (i + 1) % 14; break; }
    }
    value = ALL_LED_COLORS[idx];
    isBurned = false;
}

static Color ParseLedCol(const std::string& n) {
    std::string l = n; for (char& c : l) c = (char)std::tolower((unsigned char)c);
    if (l=="blue")    return {40,145,255,255};
    if (l=="green")   return {35,235,110,255};
    if (l=="yellow")  return {255,230,40,255};
    if (l=="orange")  return ORANGE;
    if (l=="white")   return WHITE;
    if (l=="cyan")    return {0,235,245,255};
    if (l=="purple")  return {180,80,255,255};
    if (l=="pink")    return PINK;
    if (l=="magenta") return MAGENTA;
    if (l=="lime")    return LIME;
    if (l=="gold")    return GOLD;
    if (l=="skyblue") return SKYBLUE;
    if (l=="violet")  return VIOLET;
    return {255,55,65,255};
}

void LED::Draw() {
    const auto& th = TextRenderer::Theme();
    Color lc = ParseLedCol(value), bc = th.compStroke;
    double maxA = std::max(0.002, ParseSpiceNumber(maxCurrentMa) * 0.001);
    float br = 0.0f;

    if (showSimulationData && !isBurned) {
        if (current > maxA * 1.15 || voltage < -5.0) { isBurned = true; isEmitting = false; }
        else if (current > 0.0004) { isEmitting = true; br = (float)std::min(1.0, current / (maxA * 0.75)); bc = lc; }
        else isEmitting = false;
    } else if (!showSimulationData) isEmitting = false;

    if (isBurned) bc = ColorFromHSV((float)((int)(GetTime()*180)%360), 0.85f, 0.95f);
    if (isSelected) bc = th.accent;

    if (isEmitting && !isBurned) {
        DrawCircleV(position, 38.0f + br*14.0f, Fade(lc, 0.09f + br*0.13f));
        DrawCircleV(position, 24.0f + br*8.0f,  Fade(lc, 0.18f + br*0.26f));
    }
    DrawCircleV(position, 17.5f, Fade(isEmitting ? lc : th.compStroke, isEmitting ? 0.22f : 0.06f));
    DrawCircleLinesV(position, 17.5f, Fade(bc, 0.85f));
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-11,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({11,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawTriangle(RotatePoint({-10,-10}), RotatePoint({-10,10}), RotatePoint({10,0}), bc);
    DrawSmoothLine(RotatePoint({10,-10}), RotatePoint({10,10}), 3.0f, bc);
    DrawSmoothLine(RotatePoint({4,-18}),  RotatePoint({14,-28}), 1.8f, isEmitting ? lc : th.textMuted);
    DrawSmoothLine(RotatePoint({11,-13}), RotatePoint({21,-23}), 1.8f, isEmitting ? lc : th.textMuted);

    if (isBurned) {
        TextRenderer::Draw(TextRenderer::Tr("BURNED"), position.x-20, position.y-36, 12.0f, RED);
        Rectangle fb = {position.x-22, position.y+20, 44, 18};
        DrawRectangleRounded(fb, 0.3f, 4, MAROON);
        TextRenderer::DrawCentered(TextRenderer::Tr("FIX"), fb, 11.0f, WHITE);
    } else {
        Vector2 ip = RotatePoint({-14,-34}); TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    }
    Vector2 vp = isBurned ? RotatePoint({26,20}) : RotatePoint({-20,20});
    valueBox = {vp.x-3, vp.y-2, 58, 16};
    TextRenderer::Draw(forwardVoltage + "V " + maxCurrentMa + "mA", vp.x, vp.y, 10.5f, lc);
    DrawCircleV(pins[0].worldPosition, 3.8f, {235,80,80,255}); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}

void LED::UpdateValueInput(Vector2 mp) {
    stateChanged = false;
    if (isBurned && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mp, {position.x-22,position.y+20,44,18})) {
        isBurned = false; voltage = current = 0.0; stateChanged = true; return;
    }
}

std::string LED::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    if (isBurned) return "R_"+id+"_OPEN "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" 100Meg";
    double vf = ParseSpiceNumber(forwardVoltage); if (vf < 0.4) vf = 2.0;
    double nF = vf / 0.7322;
    double rs = ParseSpiceNumber(seriesResistance); if (rs < 0.1) rs = 10.0;
    std::string m = "int_"+id, mod = "LMOD_"+id;
    std::ostringstream ss;
    ss << "V_AM_" << id << " " << pins[0].netNode << " " << m << " DC 0\n"
       << "D_" << id << " " << m << " " << pins[1].netNode << " " << mod << "\n"
       << ".model " << mod << " D(IS=1e-14 N=" << nF << " RS=" << rs << " BV=5 IBV=10u)";
    return ss.str();
}