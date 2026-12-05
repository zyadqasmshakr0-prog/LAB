#include "PropertiesPanel.h"
#include "../Graphics/TextRenderer.h"
#include "../Components/Battery.h"
#include "../Components/ACSource.h"
#include "../Components/VarResistor.h"
#include "../Components/Transistor.h"
#include "../Components/MOSFET.h"
#include "../Components/Transformer.h"
#include "../Components/Switch.h"
#include "../Components/LED.h"
#include "../Components/ExtraComponents.h"
#include <algorithm>
#include <cmath>

static const float VDIV_STEPS[8] = {0.1f, 0.2f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f};
static const float TDIV_STEPS[6] = {0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f};
static const int LEFT_W = 270, RIGHT_W = 360, TOP_H = 68, BOT_H = 34;

void PropertiesPanel::SetDualScopes(const std::vector<ScopeTrace>& compT, const std::vector<ScopeTrace>& circT,
                                    const std::vector<float>& tm, float p) {
    componentTraces = compT; circuitTraces = circT; timeMs = tm; playbackProgress = p;
}
void PropertiesPanel::Clear() { activeField = -1; lastComp = nullptr; componentTraces.clear(); }

bool PropertiesPanel::IsMouseOver(int sw, int sh) const {
    Vector2 m = GetMousePosition();
    Rectangle rPanel = {(float)(sw - RIGHT_W), (float)TOP_H, (float)RIGHT_W, (float)(sh - TOP_H - BOT_H)};
    int shDock = GetScopeHeight();
    Rectangle bDock  = {(float)LEFT_W, (float)(sh - BOT_H - shDock), (float)(sw - LEFT_W - RIGHT_W), (float)shDock};
    return CheckCollisionPointRec(m, rPanel) || CheckCollisionPointRec(m, bDock);
}

std::vector<PropertiesPanel::FieldDef> PropertiesPanel::GetFieldsFor(Component* comp) const {
    std::vector<FieldDef> fs;
    if (!comp || comp->type=="Ground" || comp->type=="Voltmeter" || comp->type=="Ammeter" || comp->type=="PushButton") return fs;
    if (comp->type=="Battery") {
        auto* b = dynamic_cast<Battery*>(comp);
        fs.push_back({TextRenderer::Tr("Voltage (V)"), &b->value});
        fs.push_back({TextRenderer::Tr("Max Current (A)"), &b->amperageValue});
        fs.push_back({TextRenderer::Tr("Internal R (Ohm)"), &b->internalResistanceValue});
    } else if (comp->type=="ACSource") {
        auto* a = dynamic_cast<ACSource*>(comp);
        fs.push_back({TextRenderer::Tr("Amplitude (V)"), &a->value});
        fs.push_back({TextRenderer::Tr("Frequency (Hz)"), &a->frequency});
        fs.push_back({TextRenderer::Tr("DC Offset (V)"), &a->dcOffset});
    } else if (comp->type=="CurrentSource") { fs.push_back({TextRenderer::Tr("Current (A)"), &comp->value}); }
    else if (comp->type=="LED") {
        auto* l = dynamic_cast<LED*>(comp);
        fs.push_back({TextRenderer::Tr("Forward Vf (V)"), &l->forwardVoltage});
        fs.push_back({TextRenderer::Tr("Max Current (mA)"), &l->maxCurrentMa});
        fs.push_back({TextRenderer::Tr("Internal Rs (Ohm)"), &l->seriesResistance});
    } else if (comp->type=="ElectrolyticCap") {
        auto* ec = dynamic_cast<ElectrolyticCap*>(comp);
        fs.push_back({TextRenderer::Tr("Capacitance"), &ec->value});
        fs.push_back({TextRenderer::Tr("Max Voltage (V)"), &ec->maxVoltage});
    } else if (comp->type=="ZenerDiode") { fs.push_back({TextRenderer::Tr("Zener Vz (V)"), &comp->value}); }
    else if (comp->type=="Lamp") {
        auto* lp = dynamic_cast<Lamp*>(comp);
        fs.push_back({TextRenderer::Tr("Rated V (V)"), &lp->value});
        fs.push_back({TextRenderer::Tr("Rated P (W)"), &lp->ratedPower});
    } else if (comp->type=="DCMotor") {
        auto* dm = dynamic_cast<DCMotor*>(comp);
        fs.push_back({TextRenderer::Tr("Resistance (Ohm)"), &dm->value});
        fs.push_back({TextRenderer::Tr("Inductance"), &dm->inductance});
    } else if (comp->type=="Relay") {
        auto* rl = dynamic_cast<Relay*>(comp);
        fs.push_back({TextRenderer::Tr("Coil Voltage (V)"), &rl->value});
        fs.push_back({TextRenderer::Tr("Coil R (Ohm)"), &rl->coilRes});
    } else if (comp->type=="Transistor") {
        auto* t = dynamic_cast<Transistor*>(comp);
        fs.push_back({TextRenderer::Tr("Model"), &t->value});
        fs.push_back({TextRenderer::Tr("Beta (hFE)"), &t->betaValue});
    } else if (comp->type=="MOSFET") {
        auto* m = dynamic_cast<MOSFET*>(comp);
        fs.push_back({TextRenderer::Tr("Model"), &m->value});
        fs.push_back({TextRenderer::Tr("Threshold Vto (V)"), &m->vtoValue});
    } else if (comp->type=="Transformer") {
        auto* tr = dynamic_cast<Transformer*>(comp);
        fs.push_back({TextRenderer::Tr("Coupling K"), &tr->value});
        fs.push_back({TextRenderer::Tr("Primary L1"), &tr->l1Value});
        fs.push_back({TextRenderer::Tr("Secondary L2"), &tr->l2Value});
    } else if (comp->type!="Switch" && comp->type!="SPDTSwitch" && comp->type!="VoltageProbe") {
        fs.push_back({TextRenderer::Tr("Value"), &comp->value});
    }
    return fs;
}

bool PropertiesPanel::UpdateInteractive(Component* comp, int sw, int sh) {
    if (comp != lastComp) { activeField = -1; lastComp = comp; }
    bool mod = false;
    Vector2 m = GetMousePosition();

    // 1. أزرار شريط التحكم في شاشتي الأوسيلوسكوب السفليتين
    int dockH = GetScopeHeight();
    float dx = (float)LEFT_W, dy = (float)(sh - BOT_H - dockH), dw = (float)(sw - LEFT_W - RIGHT_W);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        float by = dy + 5.0f;
        if (CheckCollisionPointRec(m, {dx+10,  by, 96, 26})) useNodeRef = !useNodeRef;
        if (CheckCollisionPointRec(m, {dx+112, by, 96, 26})) triggerOn  = !triggerOn;
        if (CheckCollisionPointRec(m, {dx+214, by, 72, 26})) { autoScale = true; tDivIdx = 4; }
        if (CheckCollisionPointRec(m, {dx+296, by, 28, 26})) { autoScale = false; vDivIdx = std::max(0, vDivIdx-1); }
        if (CheckCollisionPointRec(m, {dx+402, by, 28, 26})) { autoScale = false; vDivIdx = std::min(7, vDivIdx+1); }
        if (CheckCollisionPointRec(m, {dx+442, by, 28, 26})) tDivIdx = std::max(0, tDivIdx-1);
        if (CheckCollisionPointRec(m, {dx+554, by, 28, 26})) tDivIdx = std::min(5, tDivIdx+1);
        if (CheckCollisionPointRec(m, {dx + dw - 104, by, 94, 26})) scopeSizeMode = (scopeSizeMode + 1) % 3;
    }

    if (!comp) return false;
    float x = (float)(sw - RIGHT_W) + 18.0f, iw = RIGHT_W - 36.0f, y = 148.0f;
    auto fields = GetFieldsFor(comp);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && m.x >= (float)(sw - RIGHT_W)) {
        int clicked = -1;
        for (int i = 0; i < (int)fields.size(); ++i)
            if (CheckCollisionPointRec(m, {x, y + i*56.0f + 20.0f, iw, 30.0f})) { clicked = i; break; }
        if (clicked != -1) { activeField = clicked; editBuf = *fields[clicked].target; }
        else if (activeField >= 0 && activeField < (int)fields.size()) {
            if (!editBuf.empty()) { *fields[activeField].target = editBuf; mod = true; }
            activeField = -1;
        }
    }
    if (activeField >= 0 && activeField < (int)fields.size()) {
        int k = GetCharPressed();
        while (k > 0) { if (k>=32 && k<=125 && editBuf.size()<14) editBuf += (char)k; k = GetCharPressed(); }
        if (IsKeyPressed(KEY_BACKSPACE) && !editBuf.empty()) editBuf.pop_back();
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
            if (!editBuf.empty()) {
                *fields[activeField].target = editBuf;
                if (auto* b = dynamic_cast<Battery*>(comp)) { b->value = Component::CleanSpiceValue(b->value); b->voltageValue = b->value; }
                mod = true;
            }
            activeField = -1;
        }
        if (IsKeyPressed(KEY_ESCAPE)) activeField = -1;
    }

    float cy = y + fields.size() * 56.0f + 6.0f;
    if (auto* vr = dynamic_cast<VarResistor*>(comp)) {
        Rectangle bar = {x, cy + 22.0f, iw, 20.0f};
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m,{bar.x-8,bar.y-8,bar.width+16,bar.height+16})) {
            float pct = std::max(1.0f, std::min(100.0f, ((m.x - bar.x) / bar.width) * 100.0f));
            if (std::abs(pct - vr->wiperPercent) > 0.5f) { vr->wiperPercent = pct; mod = true; }
        }
    } else if (comp->type=="ACSource"||comp->type=="Transistor"||comp->type=="MOSFET"||comp->type=="Switch"||
               comp->type=="SPDTSwitch"||comp->type=="LED"||comp->type=="VoltageProbe") {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, {x, cy+4.0f, iw, 36.0f})) {
            if (auto* a = dynamic_cast<ACSource*>(comp))         { a->CycleWaveType(); mod = true; }
            else if (auto* t = dynamic_cast<Transistor*>(comp))  { t->typeValue = (t->typeValue=="NPN")?"PNP":"NPN"; mod = true; }
            else if (auto* ms = dynamic_cast<MOSFET*>(comp))     { ms->typeValue = (ms->typeValue=="NMOS")?"PMOS":"NMOS"; mod = true; }
            else if (auto* s = dynamic_cast<Switch*>(comp))      { s->isClosed = !s->isClosed; mod = true; }
            else if (auto* sp = dynamic_cast<SPDTSwitch*>(comp)) { sp->throwB = !sp->throwB; mod = true; }
            else if (auto* l = dynamic_cast<LED*>(comp))         { l->CycleColor(); mod = true; }
            else if (auto* vp = dynamic_cast<VoltageProbe*>(comp)) { vp->CycleChannel(); }
        }
    }
    return mod;
}

void PropertiesPanel::DrawRightPanel(Component* comp, int sw, int sh) {
    const auto& th = TextRenderer::Theme();
    Rectangle pr = {(float)(sw - RIGHT_W), (float)TOP_H, (float)RIGHT_W, (float)(sh - TOP_H - BOT_H)};
    DrawRectangleRec(pr, th.panelBg);
    DrawLine((int)pr.x, (int)pr.y, (int)pr.x, (int)(pr.y + pr.height), th.panelBorder);

    float x = pr.x + 18.0f, iw = RIGHT_W - 36.0f;
    auto Row = [&](const std::string& s, float py, float sz, Color c){
        float tx = TextRenderer::isArabic ? (x + iw - TextRenderer::Measure(s, sz)) : x;
        TextRenderer::Draw(s, tx, py, sz, c);
    };

    Row(TextRenderer::Tr("Inspector & Scope"), pr.y + 14.0f, 20.0f, th.accent);
    DrawLine((int)x, (int)(pr.y+42), (int)(x+iw), (int)(pr.y+42), th.panelBorder);

    if (!comp) {
        Row(TextRenderer::Tr("Select a component"), pr.y + 62, 16.0f, th.textMuted);
        Row(TextRenderer::Tr("Click Ready Circuits"), pr.y + 94, 16.0f, th.accent);
        return;
    }

    Row(std::string(TextRenderer::Tr(comp->type.c_str())) + " (" + comp->GetId() + ")", pr.y + 52, 18.0f, th.textMain);

    float fy = 148.0f;
    auto fields = GetFieldsFor(comp);
    for (int i = 0; i < (int)fields.size(); ++i) {
        Row(fields[i].label, fy, 14.0f, th.textMuted);
        Rectangle box = {x, fy + 20.0f, iw, 30.0f};
        bool ed = (activeField == i);
        DrawRectangleRounded(box, 0.2f, 6, ed ? th.buttonHover : th.buttonBg);
        DrawRectangleRoundedLines(box, 0.2f, 6, 1.5f, ed ? RED : th.panelBorder);
        TextRenderer::Draw(ed ? (editBuf + "_") : *fields[i].target, box.x + 10.0f, box.y + 7.0f, 15.5f, th.textMain);
        fy += 56.0f;
    }

    float cy = fy + 6.0f;
    if (auto* vr = dynamic_cast<VarResistor*>(comp)) {
        Row(TextFormat("%s %d%%", TextRenderer::Tr("Wiper"), (int)vr->wiperPercent), cy, 14.5f, ORANGE);
        Rectangle bar = {x, cy + 22.0f, iw, 20.0f};
        DrawRectangleRounded(bar, 0.4f, 6, th.buttonBg);
        DrawRectangleRounded({bar.x, bar.y, bar.width*(vr->wiperPercent/100.0f), bar.height}, 0.4f, 6, ORANGE);
        DrawRectangleRoundedLines(bar, 0.4f, 6, 1.2f, th.panelBorder);
        cy += 52.0f;
    } else if (comp->type=="ACSource"||comp->type=="Transistor"||comp->type=="MOSFET"||comp->type=="Switch"||
               comp->type=="SPDTSwitch"||comp->type=="LED"||comp->type=="VoltageProbe") {
        Rectangle tb = {x, cy + 4.0f, iw, 36.0f};
        DrawRectangleRounded(tb, 0.22f, 6, CheckCollisionPointRec(GetMousePosition(),tb) ? th.buttonHover : th.buttonBg);
        DrawRectangleRoundedLines(tb, 0.22f, 6, 1.4f, th.accent);
        std::string lbl;
        if (auto* a = dynamic_cast<ACSource*>(comp))          lbl = std::string(TextRenderer::Tr("Wave: ")) + a->waveType;
        else if (auto* t = dynamic_cast<Transistor*>(comp))   lbl = "Type: " + t->typeValue;
        else if (auto* ms = dynamic_cast<MOSFET*>(comp))      lbl = "Type: " + ms->typeValue;
        else if (auto* s = dynamic_cast<Switch*>(comp))       lbl = s->isClosed ? TextRenderer::Tr("Switch: ON") : TextRenderer::Tr("Switch: OFF");
        else if (auto* sp = dynamic_cast<SPDTSwitch*>(comp))  lbl = sp->throwB ? "SPDT -> OutB" : "SPDT -> OutA";
        else if (auto* l = dynamic_cast<LED*>(comp))          lbl = std::string(TextRenderer::Tr("Color: ")) + l->value;
        else if (auto* vp = dynamic_cast<VoltageProbe*>(comp))lbl = "Channel: " + vp->value;
        TextRenderer::DrawCentered(lbl, tb, 15.0f, th.accent);
        cy += 48.0f;
    }

    DrawLine((int)x, (int)cy, (int)(x+iw), (int)cy, th.panelBorder);
    float my = cy + 16.0f;
    Row(TextRenderer::Tr("LIVE MEASUREMENTS"), my, 15.0f, th.textMuted); my += 30.0f;
    Row(std::string(TextRenderer::Tr("Voltage: ")) + Component::FormatUnit(comp->voltage,"V"), my, 18.0f, {65,235,140,255}); my += 30.0f;
    Row(std::string(TextRenderer::Tr("Current: ")) + Component::FormatUnit(comp->current,"A"), my, 18.0f, {255,200,70,255}); my += 30.0f;
    Row(std::string(TextRenderer::Tr("Power: "))   + Component::FormatUnit(comp->power,"W"),   my, 18.0f, {245,115,160,255});
}

void PropertiesPanel::DrawSingleScope(Rectangle sc, const std::string& title, const std::vector<ScopeTrace>& traces, bool dualAxis) {
    const auto& th = TextRenderer::Theme();
    DrawRectangleRounded(sc, 0.04f, 6, {9, 13, 21, 255});
    DrawRectangleRoundedLines(sc, 0.04f, 6, 1.6f, {65, 110, 170, 255});

    // عنوان الشاشة في الأعلى
    DrawRectangleRounded({sc.x+2, sc.y+2, sc.width-4, 24}, 0.04f, 4, {18, 26, 40, 255});
    float tw = TextRenderer::Measure(title, 13.5f);
    TextRenderer::Draw(title, TextRenderer::isArabic ? (sc.x + sc.width - tw - 10) : (sc.x + 10), sc.y + 5, 13.5f, th.accent);

    Rectangle plot = {sc.x + 6, sc.y + 28, sc.width - 12, sc.height - 34};
    for (int g=1; g<4; ++g) DrawLine((int)plot.x,(int)(plot.y+plot.height*g/4),(int)(plot.x+plot.width),(int)(plot.y+plot.height*g/4),{24,36,54,255});
    for (int g=1; g<6; ++g) DrawLine((int)(plot.x+plot.width*g/6),(int)plot.y,(int)(plot.x+plot.width*g/6),(int)(plot.y+plot.height),{24,36,54,255});

    if (traces.empty() || timeMs.size() < 2) {
        TextRenderer::DrawCentered(TextRenderer::Tr("Press RUN"), plot, 15.0f, GRAY);
        return;
    }

    float tDiv = TDIV_STEPS[tDivIdx], windowMs = tDiv * 5.0f;
    size_t startIdx = 0;
    if (triggerOn && traces[0].samples.size() >= 4) {
        const auto& s0 = traces[0].samples;
        float mn0 = s0[0], mx0 = s0[0];
        for (float v : s0) { mn0 = std::min(mn0, v); mx0 = std::max(mx0, v); }
        float tl = (mn0 < 0.0f && mx0 > 0.0f) ? 0.0f : (mn0 + mx0) * 0.5f;
        for (size_t i=1; i+2<s0.size(); ++i) if (s0[i-1] <= tl && s0[i] > tl) { startIdx = i; break; }
    }
    float t0 = timeMs[startIdx];
    size_t endIdx = timeMs.size() - 1;
    for (size_t i = startIdx + 1; i < timeMs.size(); ++i) if (timeMs[i] - t0 >= windowMs) { endIdx = i; break; }
    if (endIdx <= startIdx) { startIdx = 0; endIdx = timeMs.size() - 1; }
    float tSpan = std::max(0.001f, timeMs[endIdx] - timeMs[startIdx]);

    // حساب المقياس المشترك (لشاشة الدائرة) أو المستقل لكل قناة (لشاشة العنصر V+I)
    float gMin = 1e9f, gMax = -1e9f;
    if (!dualAxis) {
        for (const auto& tr : traces)
            for (size_t i = startIdx; i <= endIdx && i < tr.samples.size(); ++i) {
                gMin = std::min(gMin, tr.samples[i]); gMax = std::max(gMax, tr.samples[i]);
            }
    }

    for (size_t c = 0; c < traces.size(); ++c) {
        const auto& tr = traces[c];
        float mn = gMin, mx = gMax;
        if (dualAxis) {
            mn = 1e9f; mx = -1e9f;
            for (size_t i = startIdx; i <= endIdx && i < tr.samples.size(); ++i) {
                mn = std::min(mn, tr.samples[i]); mx = std::max(mx, tr.samples[i]);
            }
        }
        float yMin, yMax;
        if (autoScale || (dualAxis && c == 1)) {
            float sp = mx - mn;
            if (sp < 1e-4f) { yMin = mn - 0.5f; yMax = mx + 0.5f; }
            else { yMin = mn - sp*0.14f; yMax = mx + sp*0.14f; }
        } else {
            float vd = VDIV_STEPS[vDivIdx];
            float mid = (mn < 0.0f && mx > 0.0f) ? 0.0f : (mn + mx) * 0.5f;
            yMin = mid - 2.0f * vd; yMax = mid + 2.0f * vd;
        }
        float yRg = std::max(1e-6f, yMax - yMin);

        if (c == 0 && yMin < 0.0f && yMax > 0.0f) {
            float zy = plot.y + plot.height - ((0.0f - yMin) / yRg) * plot.height;
            for (float gx = plot.x; gx < plot.x + plot.width; gx += 12.0f)
                DrawLineEx({gx, zy}, {std::min(gx+6.0f, plot.x+plot.width), zy}, 1.0f, Fade(WHITE, 0.35f));
        }
        for (size_t i = startIdx; i < endIdx && i + 1 < tr.samples.size(); ++i) {
            float x1 = plot.x + ((timeMs[i]   - timeMs[startIdx]) / tSpan) * plot.width;
            float x2 = plot.x + ((timeMs[i+1] - timeMs[startIdx]) / tSpan) * plot.width;
            float y1 = plot.y + plot.height - ((tr.samples[i]   - yMin) / yRg) * plot.height;
            float y2 = plot.y + plot.height - ((tr.samples[i+1] - yMin) / yRg) * plot.height;
            y1 = std::max(plot.y+2.0f, std::min(plot.y+plot.height-2.0f, y1));
            y2 = std::max(plot.y+2.0f, std::min(plot.y+plot.height-2.0f, y2));
            DrawLineEx({x1, y1}, {x2, y2}, 2.4f, tr.color);
        }
        TextRenderer::Draw(tr.label, plot.x + 6 + c * 68.0f, plot.y + 3, 12.0f, tr.color);
    }

    // مسبار الماوس الذكي فوق الشاشة
    Vector2 mp = GetMousePosition();
    if (CheckCollisionPointRec(mp, plot)) {
        float r = std::max(0.0f, std::min(1.0f, (mp.x - plot.x) / std::max(1.0f, plot.width)));
        size_t idx = startIdx + (size_t)(r * (endIdx - startIdx));
        float px = plot.x + r * plot.width;
        DrawLineEx({px, plot.y}, {px, plot.y + plot.height}, 1.4f, YELLOW);
        std::string tip = TextFormat("t=%.1fms", timeMs[idx]);
        for (size_t c = 0; c < traces.size() && c < 4; ++c) {
            if (idx < traces[c].samples.size()) {
                bool isI = (dualAxis && c == 1);
                tip += " | " + traces[c].label + "=" + Component::FormatUnit(traces[c].samples[idx], isI ? "A" : "V");
            }
        }
        DrawRectangleRounded({plot.x+4, plot.y+plot.height-24, plot.width-8, 21}, 0.25f, 4, Fade(BLACK, 0.88f));
        TextRenderer::Draw(tip, plot.x + 10, plot.y + plot.height - 21, 12.0f, YELLOW);
    }
}

void PropertiesPanel::DrawDualScopeDock(int sw, int sh) {
    const auto& th = TextRenderer::Theme();
    int dockH = GetScopeHeight();
    Rectangle dock = {(float)LEFT_W, (float)(sh - BOT_H - dockH), (float)(sw - LEFT_W - RIGHT_W), (float)dockH};

    DrawRectangleRec(dock, th.panelBg);
    DrawLine((int)dock.x, (int)dock.y, (int)(dock.x + dock.width), (int)dock.y, th.accent);

    auto SBtn = [&](Rectangle r, const std::string& lbl, bool act) {
        DrawRectangleRounded(r, 0.24f, 6, act ? th.accent : th.buttonBg);
        DrawRectangleRoundedLines(r, 0.24f, 6, 1.0f, act ? th.accent : th.panelBorder);
        TextRenderer::DrawCentered(lbl, r, 13.0f, act ? WHITE : th.textMain);
    };
    float bx = dock.x, by = dock.y + 5.0f;
    SBtn({bx+10,  by, 96, 26}, useNodeRef ? "Ref: GND" : "Ref: Diff", useNodeRef);
    SBtn({bx+112, by, 96, 26}, triggerOn  ? "Trig: ON" : "Trig: OFF", triggerOn);
    SBtn({bx+214, by, 72, 26}, "AUTO", autoScale);
    SBtn({bx+296, by, 28, 26}, "-", false);
    TextRenderer::DrawCentered(TextFormat("%.1fV/d", VDIV_STEPS[vDivIdx]), {bx+326, by, 74, 26}, 13.0f, {80,240,150,255});
    SBtn({bx+402, by, 28, 26}, "+", false);
    SBtn({bx+442, by, 28, 26}, "-", false);
    TextRenderer::DrawCentered(TextFormat("%.1fms/d", TDIV_STEPS[tDivIdx]), {bx+472, by, 80, 26}, 13.0f, SKYBLUE);
    SBtn({bx+554, by, 28, 26}, "+", false);

    const char* szLbl = (scopeSizeMode==1) ? TextRenderer::Tr("Expand") : ((scopeSizeMode==2) ? TextRenderer::Tr("Hide") : TextRenderer::Tr("Normal"));
    SBtn({dock.x + dock.width - 104, by, 94, 26}, szLbl, scopeSizeMode == 2);

    if (scopeSizeMode == 0) return;

    float pad = 10.0f;
    float scY = dock.y + 38.0f;
    float scH = dock.height - 46.0f;
    float halfW = (dock.width - pad * 3.0f) * 0.5f;

    // الشاشة 1 (يسار): تذبذب العنصر المحدد على حدة (جهد + تيار)
    DrawSingleScope({dock.x + pad, scY, halfW, scH}, TextRenderer::Tr("Component Scope"), componentTraces, true);
    // الشاشة 2 (يمين): تذبذب الدائرة بالكامل (جميع العقد والمسابير معاً)
    DrawSingleScope({dock.x + pad*2.0f + halfW, scY, halfW, scH}, TextRenderer::Tr("Full Circuit Scope"), circuitTraces, false);
}