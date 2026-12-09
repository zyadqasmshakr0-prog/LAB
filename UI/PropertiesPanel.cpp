#include "PropertiesPanel.h"
#include "TouchKeyboard.h"
#include "../Graphics/TextRenderer.h"
#include "../Components/Battery.h"
#include "../Components/ACSource.h"
#include "../Components/VarResistor.h"
#include "../Components/Transistor.h"
#include "../Components/MOSFET.h"
#include "../Components/Transformer.h"
#include "../Components/Switch.h"
#include "../Components/LED.h"
#include "../Components/Fuse.h"
#include "../Components/ExtraComponents.h"
#include <algorithm>
#include <cmath>

static const float VDIV_STEPS[8] = {0.1f, 0.2f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f};
static const float TDIV_STEPS[6] = {0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f};
static const int RIGHT_W = 350, TOP_H = 64, BOT_H = 34;

void PropertiesPanel::SetDualScopes(const std::vector<ScopeTrace>& a, const std::vector<ScopeTrace>& b, const std::vector<float>& tm, float p) {
    componentTraces = a; circuitTraces = b; timeMs = tm; playbackProgress = p;
}
void PropertiesPanel::Clear() { activeField = -1; lastComp = nullptr; componentTraces.clear(); }

std::vector<PropertiesPanel::FieldDef> PropertiesPanel::GetFieldsFor(Component* comp) const {
    std::vector<FieldDef> fs;
    if (!comp || comp->type=="Ground"||comp->type=="Voltmeter"||comp->type=="Ammeter"||comp->type=="PushButton") return fs;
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
    } else if (comp->type=="CurrentSource") fs.push_back({TextRenderer::Tr("Current (A)"), &comp->value});
    else if (comp->type=="LED") {
        auto* l = dynamic_cast<LED*>(comp);
        fs.push_back({TextRenderer::Tr("Forward Vf (V)"), &l->forwardVoltage});
        fs.push_back({TextRenderer::Tr("Max Current (mA)"), &l->maxCurrentMa});
        fs.push_back({TextRenderer::Tr("Internal Rs (Ohm)"), &l->seriesResistance});
    } else if (comp->type=="ElectrolyticCap") {
        auto* ec = dynamic_cast<ElectrolyticCap*>(comp);
        fs.push_back({TextRenderer::Tr("Capacitance"), &ec->value});
        fs.push_back({TextRenderer::Tr("Max Voltage (V)"), &ec->maxVoltage});
    } else if (comp->type=="ZenerDiode") fs.push_back({TextRenderer::Tr("Zener Vz (V)"), &comp->value});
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

bool PropertiesPanel::UpdateInteractive(Component* comp, int sw, int sh, bool showSide, bool showProp, bool showScopes) {
    if (comp != lastComp) { activeField = -1; lastComp = comp; }
    bool mod = false;
    Vector2 m = GetMousePosition();
    int leftW = showSide ? 265 : 0, rightW = showProp ? RIGHT_W : 0;

    if (showScopes && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        int dockH = GetScopeHeight(true);
        float dx = (float)leftW, dy = (float)(sh - BOT_H - dockH), dw = (float)(sw - leftW - rightW), by = dy + 5.0f;
        if (CheckCollisionPointRec(m, {dx+10,  by, 94, 26})) useNodeRef = !useNodeRef;
        if (CheckCollisionPointRec(m, {dx+110, by, 94, 26})) triggerOn  = !triggerOn;
        if (CheckCollisionPointRec(m, {dx+210, by, 68, 26})) { autoScale = true; tDivIdx = 4; }
        if (CheckCollisionPointRec(m, {dx+286, by, 28, 26})) { autoScale = false; vDivIdx = std::max(0, vDivIdx-1); }
        if (CheckCollisionPointRec(m, {dx+390, by, 28, 26})) { autoScale = false; vDivIdx = std::min(7, vDivIdx+1); }
        if (CheckCollisionPointRec(m, {dx+428, by, 28, 26})) tDivIdx = std::max(0, tDivIdx-1);
        if (CheckCollisionPointRec(m, {dx+538, by, 28, 26})) tDivIdx = std::min(5, tDivIdx+1);
        if (CheckCollisionPointRec(m, {dx + dw - 102, by, 92, 26})) scopeSizeMode = (scopeSizeMode == 1) ? 2 : 1;
    }

    if (!showProp || !comp) return false;
    float x = (float)(sw - RIGHT_W) + 16.0f, iw = RIGHT_W - 32.0f, y = 144.0f;
    auto fields = GetFieldsFor(comp);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && m.x >= (float)(sw - RIGHT_W)) {
        int clicked = -1;
        for (int i = 0; i < (int)fields.size(); ++i)
            if (CheckCollisionPointRec(m, {x, y + i*54.0f + 19.0f, iw, 30.0f})) { clicked = i; break; }
        if (clicked != -1) { Component* cPtr = comp; TouchKeyboard::Open(fields[clicked].label, fields[clicked].target, [cPtr]() { if (auto* b = dynamic_cast<Battery*>(cPtr)) { b->value = Component::CleanSpiceValue(b->value); b->voltageValue = b->value; } if (auto* f = dynamic_cast<Fuse*>(cPtr)) { f->value = Component::CleanSpiceValue(f->value); f->isBurned = false; } if (auto* l = dynamic_cast<LED*>(cPtr)) { l->isBurned = false; } }); activeField = -1; }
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

    float cy = y + fields.size() * 54.0f + 6.0f;
    if (auto* vr = dynamic_cast<VarResistor*>(comp)) {
        Rectangle bar = {x, cy + 20.0f, iw, 22.0f};
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m,{bar.x-10,bar.y-10,bar.width+20,bar.height+20})) {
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

void PropertiesPanel::DrawRightPanel(Component* comp, int sw, int sh, bool showProp) {
    if (!showProp) return;
    const auto& th = TextRenderer::Theme();
    Rectangle pr = {(float)(sw - RIGHT_W), (float)TOP_H, (float)RIGHT_W, (float)(sh - TOP_H - BOT_H)};
    DrawRectangleRec(pr, th.panelBg);
    DrawLine((int)pr.x, (int)pr.y, (int)pr.x, (int)(pr.y + pr.height), th.panelBorder);

    float x = pr.x + 16.0f, iw = RIGHT_W - 32.0f;
    auto Row = [&](const std::string& s, float py, float sz, Color c){
        float tx = TextRenderer::isArabic ? (x + iw - TextRenderer::Measure(s, sz)) : x;
        TextRenderer::Draw(s, tx, py, sz, c);
    };
    Row(TextRenderer::Tr("Inspector & Scope"), pr.y + 12.0f, 19.0f, th.accent);
    DrawLine((int)x, (int)(pr.y+38), (int)(x+iw), (int)(pr.y+38), th.panelBorder);

    if (!comp) {
        Row(TextRenderer::Tr("Select a component"), pr.y + 58, 15.5f, th.textMuted);
        Row(TextRenderer::Tr("Click Ready Circuits"), pr.y + 88, 15.5f, th.accent);
        return;
    }
    Row(std::string(TextRenderer::Tr(comp->type.c_str())) + " (" + comp->GetId() + ")", pr.y + 48, 17.5f, th.textMain);

    float fy = 144.0f;
    auto fields = GetFieldsFor(comp);
    for (int i = 0; i < (int)fields.size(); ++i) {
        Row(fields[i].label, fy, 13.5f, th.textMuted);
        Rectangle box = {x, fy + 19.0f, iw, 30.0f};
        bool ed = (activeField == i);
        DrawRectangleRounded(box, 0.2f, 6, ed ? th.buttonHover : th.buttonBg);
        DrawRectangleRoundedLines(box, 0.2f, 6, 1.5f, ed ? RED : th.panelBorder);
        TextRenderer::Draw(ed ? (editBuf + "_") : *fields[i].target, box.x + 10.0f, box.y + 7.0f, 15.0f, th.textMain);
        fy += 54.0f;
    }
    float cy = fy + 6.0f;
    if (auto* vr = dynamic_cast<VarResistor*>(comp)) {
        Row(TextFormat("%s %d%%", TextRenderer::Tr("Wiper"), (int)vr->wiperPercent), cy, 14.0f, ORANGE);
        Rectangle bar = {x, cy + 20.0f, iw, 22.0f};
        DrawRectangleRounded(bar, 0.4f, 6, th.buttonBg);
        DrawRectangleRounded({bar.x, bar.y, bar.width*(vr->wiperPercent/100.0f), bar.height}, 0.4f, 6, ORANGE);
        cy += 50.0f;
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
    float my = cy + 14.0f;
    Row(TextRenderer::Tr("LIVE MEASUREMENTS"), my, 14.5f, th.textMuted); my += 28.0f;
    Row(std::string(TextRenderer::Tr("Voltage: ")) + Component::FormatUnit(comp->voltage,"V"), my, 17.5f, {65,235,140,255}); my += 28.0f;
    Row(std::string(TextRenderer::Tr("Current: ")) + Component::FormatUnit(comp->current,"A"), my, 17.5f, {255,200,70,255}); my += 28.0f;
    Row(std::string(TextRenderer::Tr("Power: "))   + Component::FormatUnit(comp->power,"W"),   my, 17.5f, {245,115,160,255});
}

void PropertiesPanel::DrawSingleScope(Rectangle sc, const std::string& title, const std::vector<ScopeTrace>& traces, bool dualAxis) {
    const auto& th = TextRenderer::Theme();
    DrawRectangleRounded(sc, 0.04f, 6, {9, 13, 21, 255});
    DrawRectangleRoundedLines(sc, 0.04f, 6, 1.6f, {65, 110, 170, 255});
    DrawRectangleRounded({sc.x+2, sc.y+2, sc.width-4, 24}, 0.04f, 4, {18, 26, 40, 255});
    float tw = TextRenderer::Measure(title, 13.5f);
    TextRenderer::Draw(title, TextRenderer::isArabic ? (sc.x + sc.width - tw - 10) : (sc.x + 10), sc.y + 5, 13.5f, th.accent);

    Rectangle plot = {sc.x + 6, sc.y + 28, sc.width - 12, sc.height - 34};
    for (int g=1; g<4; ++g) DrawLine((int)plot.x,(int)(plot.y+plot.height*g/4),(int)(plot.x+plot.width),(int)(plot.y+plot.height*g/4),{24,36,54,255});
    for (int g=1; g<6; ++g) DrawLine((int)(plot.x+plot.width*g/6),(int)plot.y,(int)(plot.x+plot.width*g/6),(int)(plot.y+plot.height),{24,36,54,255});

    if (traces.empty() || timeMs.size() < 2) { TextRenderer::DrawCentered(TextRenderer::Tr("Press RUN"), plot, 15.0f, GRAY); return; }

    float tDiv = TDIV_STEPS[tDivIdx], windowMs = tDiv * 5.0f;
    size_t startIdx = 0;
    if (triggerOn && traces[0].samples.size() >= 4) {
        const auto& s0 = traces[0].samples; float mn0 = s0[0], mx0 = s0[0];
        for (float v : s0) { mn0 = std::min(mn0, v); mx0 = std::max(mx0, v); }
        float tl = (mn0 < 0.0f && mx0 > 0.0f) ? 0.0f : (mn0 + mx0) * 0.5f;
        for (size_t i=1; i+2<s0.size(); ++i) if (s0[i-1] <= tl && s0[i] > tl) { startIdx = i; break; }
    }
    float t0 = timeMs[startIdx]; size_t endIdx = timeMs.size() - 1;
    for (size_t i=startIdx+1; i<timeMs.size(); ++i) if (timeMs[i]-t0 >= windowMs) { endIdx = i; break; }
    if (endIdx <= startIdx) { startIdx = 0; endIdx = timeMs.size() - 1; }
    float tSpan = std::max(0.001f, timeMs[endIdx] - timeMs[startIdx]);

    float gMin = 1e9f, gMax = -1e9f;
    if (!dualAxis) for (const auto& tr : traces) for (size_t i=startIdx; i<=endIdx && i<tr.samples.size(); ++i) { gMin=std::min(gMin,tr.samples[i]); gMax=std::max(gMax,tr.samples[i]); }

    for (size_t c=0; c<traces.size(); ++c) {
        const auto& tr = traces[c]; float mn = gMin, mx = gMax;
        if (dualAxis) { mn=1e9f; mx=-1e9f; for (size_t i=startIdx; i<=endIdx && i<tr.samples.size(); ++i) { mn=std::min(mn,tr.samples[i]); mx=std::max(mx,tr.samples[i]); } }
        float yMin, yMax;
        if (autoScale || (dualAxis && c==1)) {
            float sp = mx - mn; if (sp < 1e-4f) { yMin=mn-0.5f; yMax=mx+0.5f; } else { yMin=mn-sp*0.14f; yMax=mx+sp*0.14f; }
        } else { float vd = VDIV_STEPS[vDivIdx], mid = (mn<0&&mx>0)?0.0f:(mn+mx)*0.5f; yMin=mid-2*vd; yMax=mid+2*vd; }
        float yRg = std::max(1e-6f, yMax - yMin);
        if (c==0 && yMin<0 && yMax>0) {
            float zy = plot.y + plot.height - ((0-yMin)/yRg)*plot.height;
            for (float gx=plot.x; gx<plot.x+plot.width; gx+=12) DrawLineEx({gx,zy},{std::min(gx+6,plot.x+plot.width),zy},1.0f,Fade(WHITE,0.35f));
        }
        for (size_t i=startIdx; i<endIdx && i+1<tr.samples.size(); ++i) {
            float x1 = plot.x + ((timeMs[i]-timeMs[startIdx])/tSpan)*plot.width;
            float x2 = plot.x + ((timeMs[i+1]-timeMs[startIdx])/tSpan)*plot.width;
            float y1 = std::max(plot.y+2, std::min(plot.y+plot.height-2, plot.y+plot.height-((tr.samples[i]-yMin)/yRg)*plot.height));
            float y2 = std::max(plot.y+2, std::min(plot.y+plot.height-2, plot.y+plot.height-((tr.samples[i+1]-yMin)/yRg)*plot.height));
            DrawLineEx({x1,y1},{x2,y2}, 2.4f, tr.color);
        }
        TextRenderer::Draw(tr.label, plot.x + 6 + c*68.0f, plot.y + 3, 12.0f, tr.color);
    }

    Vector2 mp = GetMousePosition();
    if (CheckCollisionPointRec(mp, plot)) {
        float r = std::max(0.0f, std::min(1.0f, (mp.x-plot.x)/std::max(1.0f, plot.width)));
        size_t idx = startIdx + (size_t)(r * (endIdx - startIdx));
        float px = plot.x + r * plot.width;
        DrawLineEx({px, plot.y}, {px, plot.y+plot.height}, 1.4f, YELLOW);
        std::string tip = TextFormat("t=%.1fms", timeMs[idx]);
        for (size_t c=0; c<traces.size() && c<4; ++c)
            if (idx < traces[c].samples.size()) tip += " | " + traces[c].label + "=" + Component::FormatUnit(traces[c].samples[idx], (dualAxis&&c==1)?"A":"V");
        DrawRectangleRounded({plot.x+4, plot.y+plot.height-24, plot.width-8, 21}, 0.25f, 4, Fade(BLACK, 0.88f));
        TextRenderer::Draw(tip, plot.x+10, plot.y+plot.height-21, 12.0f, YELLOW);
    }
}

void PropertiesPanel::DrawDualScopeDock(int sw, int sh, bool showSide, bool showProp, bool showScopes) {
    if (!showScopes) return;
    const auto& th = TextRenderer::Theme();
    int leftW = showSide ? 265 : 0, rightW = showProp ? RIGHT_W : 0;
    int dockH = GetScopeHeight(true);
    Rectangle dock = {(float)leftW, (float)(sh - BOT_H - dockH), (float)(sw - leftW - rightW), (float)dockH};
    DrawRectangleRec(dock, th.panelBg);
    DrawLine((int)dock.x, (int)dock.y, (int)(dock.x + dock.width), (int)dock.y, th.accent);

    auto SBtn = [&](Rectangle r, const std::string& lbl, bool act) {
        DrawRectangleRounded(r, 0.24f, 6, act ? th.accent : th.buttonBg);
        DrawRectangleRoundedLines(r, 0.24f, 6, 1.0f, act ? th.accent : th.panelBorder);
        TextRenderer::DrawCentered(lbl, r, 12.5f, act ? WHITE : th.textMain);
    };
    float bx = dock.x, by = dock.y + 5.0f;
    SBtn({bx+10,  by, 94, 26}, useNodeRef ? "Ref: GND" : "Ref: Diff", useNodeRef);
    SBtn({bx+110, by, 94, 26}, triggerOn  ? "Trig: ON" : "Trig: OFF", triggerOn);
    SBtn({bx+210, by, 68, 26}, "AUTO", autoScale);
    SBtn({bx+286, by, 28, 26}, "-", false);
    TextRenderer::DrawCentered(TextFormat("%.1fV/d", VDIV_STEPS[vDivIdx]), {bx+316, by, 72, 26}, 12.5f, {80,240,150,255});
    SBtn({bx+390, by, 28, 26}, "+", false);
    SBtn({bx+428, by, 28, 26}, "-", false);
    TextRenderer::DrawCentered(TextFormat("%.1fms/d", TDIV_STEPS[tDivIdx]), {bx+458, by, 78, 26}, 12.5f, SKYBLUE);
    SBtn({bx+538, by, 28, 26}, "+", false);
    SBtn({dock.x + dock.width - 102, by, 92, 26}, TextRenderer::Tr(scopeSizeMode==1 ? "Expand" : "Normal"), scopeSizeMode==2);

    float pad = 10.0f, scY = dock.y + 38.0f, scH = dock.height - 46.0f, halfW = (dock.width - pad*3.0f) * 0.5f;
    DrawSingleScope({dock.x + pad, scY, halfW, scH}, TextRenderer::Tr("Component Scope"), componentTraces, true);
    DrawSingleScope({dock.x + pad*2.0f + halfW, scY, halfW, scH}, TextRenderer::Tr("Full Circuit Scope"), circuitTraces, false);
}