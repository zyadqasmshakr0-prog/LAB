#include "ExtraComponents.h"
#include "../Graphics/TextRenderer.h"
#include <cmath>
#include <sstream>

// --- 1. Electrolytic Capacitor ---
ElectrolyticCap::ElectrolyticCap(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; maxVoltage = "25"; type = "ElectrolyticCap"; unit = "F";
    pins.push_back(Pin("Pos+", {-20,0})); pins.push_back(Pin("Neg-", {20,0})); UpdatePinsWorldPositions();
}
void ElectrolyticCap::Draw() {
    const auto& th = TextRenderer::Theme();
    double mv = std::max(1.0, ParseSpiceNumber(maxVoltage));
    if (showSimulationData && !isBurned && (voltage < -0.6 || voltage > mv * 1.15)) { isBurned = true; stateChanged = true; }
    Color col = isBurned ? RED : (isSelected ? th.accent : th.compStroke);
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-5,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({6,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-5,-14}), RotatePoint({-5,14}), 3.2f, col);
    DrawRotatedArc({12,0}, 14.0f, 130.0f, 230.0f, 3.0f, col, 12);
    Vector2 pp = RotatePoint({-16,-18}); TextRenderer::Draw("+", pp.x, pp.y, 13.0f, {240,80,80,255});
    if (isBurned) {
        TextRenderer::Draw(TextRenderer::Tr("REV/BLOWN!"), position.x-28, position.y-34, 11.0f, RED);
        Rectangle fb = {position.x-20, position.y+18, 40, 16}; DrawRectangleRounded(fb,0.3f,4,MAROON);
        TextRenderer::DrawCentered(TextRenderer::Tr("FIX"), fb, 10.5f, WHITE);
    } else {
        TextRenderer::Draw(id, position.x-10, position.y-30, 11.5f, th.accent);
        TextRenderer::Draw(value+" "+maxVoltage+"V", position.x-22, position.y+16, 10.5f, th.textMuted);
    }
    DrawCircleV(pins[0].worldPosition, 3.8f, {235,80,80,255}); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
void ElectrolyticCap::UpdateValueInput(Vector2 mp) {
    stateChanged = false;
    if (isBurned && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mp,{position.x-20,position.y+18,40,16})) { isBurned=false; stateChanged=true; }
}
std::string ElectrolyticCap::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    if (isBurned) return "R_"+id+"_SHORT "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" 100Meg";
    std::string m = "int_"+id;
    return "V_AM_"+id+" "+std::to_string(pins[0].netNode)+" "+m+" DC 0\nC_"+id+" "+m+" "+std::to_string(pins[1].netNode)+" "+CleanSpiceValue(value)+" ic=0";
}

// --- 2. Zener Diode ---
ZenerDiode::ZenerDiode(Vector2 pos, std::string cid, std::string vz) {
    position = pos; id = cid; value = CleanSpiceValue(vz); type = "ZenerDiode"; unit = "V";
    pins.push_back(Pin("Anode", {-40,0})); pins.push_back(Pin("Cathode", {40,0})); UpdatePinsWorldPositions();
}
void ZenerDiode::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-11,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({11,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawTriangle(RotatePoint({-11,-11}), RotatePoint({-11,11}), RotatePoint({11,0}), col);
    // خط الكاثود بشكل حرف Z الخاص بالزينر
    DrawSmoothLine(RotatePoint({6,-14}), RotatePoint({11,-11}), 2.8f, {255,180,60,255});
    DrawSmoothLine(RotatePoint({11,-11}), RotatePoint({11,11}), 3.0f, {255,180,60,255});
    DrawSmoothLine(RotatePoint({11,11}), RotatePoint({16,14}), 2.8f, {255,180,60,255});
    TextRenderer::Draw(id, position.x-10, position.y-28, 11.5f, th.accent);
    TextRenderer::Draw("Vz="+value+"V", position.x-18, position.y+14, 10.5f, ORANGE);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string ZenerDiode::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    double vz = std::max(1.2, ParseSpiceNumber(value));
    std::string m = "int_"+id, mod = "ZMOD_"+id;
    std::ostringstream ss;
    ss << "V_AM_" << id << " " << pins[0].netNode << " " << m << " DC 0\n"
       << "D_" << id << " " << m << " " << pins[1].netNode << " " << mod << "\n"
       << ".model " << mod << " D(IS=1e-14 RS=1 BV=" << vz << " IBV=5m)";
    return ss.str();
}

// --- 3. SPDT Switch (3 pins) ---
SPDTSwitch::SPDTSwitch(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "SPDTSwitch"; unit = "";
    pins.push_back(Pin("Com", {-20,0})); pins.push_back(Pin("OutA", {20,-20})); pins.push_back(Pin("OutB", {20,20}));
    UpdatePinsWorldPositions();
}
void SPDTSwitch::UpdateValueInput(Vector2 mp) {
    stateChanged = false;
    if (std::hypot(mp.x-position.x, mp.y-position.y) < 18.0f && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) { throwB = !throwB; stateChanged = true; }
}
void SPDTSwitch::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    anim += ((throwB ? 1.0f : 0.0f) - anim) * 0.25f;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-10,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({10,-14}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({10, 14}), pins[2].worldPosition, 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({-10,0}), RotatePoint({10, -14.0f + anim*28.0f}), 3.0f, {50,225,130,255});
    DrawCircleV(RotatePoint({-10,0}), 3.2f, col); DrawCircleV(RotatePoint({10,-14}), 3.0f, col); DrawCircleV(RotatePoint({10,14}), 3.0f, col);
    TextRenderer::Draw(id, position.x-14, position.y-34, 11.5f, th.accent);
    for (int i=0;i<3;++i) DrawCircleV(pins[i].worldPosition, 3.8f, th.pinColor);
}
std::string SPDTSwitch::GetSpiceString() const {
    if (pins.size()<3 || pins[0].netNode<0) return "";
    std::string out;
    if (pins[1].netNode >= 0) out += "R_"+id+"_A "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+(throwB?" 100Meg\n":" 0.001\n");
    if (pins[2].netNode >= 0) out += "R_"+id+"_B "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[2].netNode)+(throwB?" 0.001":" 100Meg");
    return out;
}

// --- 4. Push Button (Momentary) ---
PushButton::PushButton(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "PushButton"; unit = "";
    pins.push_back(Pin("Pin1", {-20,0})); pins.push_back(Pin("Pin2", {20,0})); UpdatePinsWorldPositions();
}
void PushButton::UpdateValueInput(Vector2 mp) {
    bool prev = isPressed;
    bool hit = std::hypot(mp.x-position.x, mp.y-position.y) < 18.0f;
    isPressed = (hit && IsMouseButtonDown(MOUSE_BUTTON_LEFT));
    stateChanged = (isPressed != prev);
}
void PushButton::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-10,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({10,0}), pins[1].worldPosition, 2.2f, th.compLead);
    float py = isPressed ? -2.0f : -12.0f;
    DrawSmoothLine(RotatePoint({-11,py}), RotatePoint({11,py}), 3.2f, isPressed ? GREEN : col);
    DrawSmoothLine(RotatePoint({0,py}), RotatePoint({0,py-10}), 3.0f, isPressed ? GREEN : ORANGE);
    DrawCircleV(RotatePoint({-10,0}), 3.0f, col); DrawCircleV(RotatePoint({10,0}), 3.0f, col);
    TextRenderer::Draw(id, position.x-12, position.y+10, 11.0f, th.accent);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string PushButton::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    return "R_"+id+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+(isPressed?" 0.001":" 100Meg");
}

// --- 5. Incandescent Lamp ---
Lamp::Lamp(Vector2 pos, std::string cid, std::string ratedV) {
    position = pos; id = cid; value = CleanSpiceValue(ratedV); ratedPower = "6"; type = "Lamp"; unit = "V";
    pins.push_back(Pin("Pin1", {-40,0})); pins.push_back(Pin("Pin2", {40,0})); UpdatePinsWorldPositions();
}
double Lamp::GetResistance() const {
    double v = std::max(1.0, ParseSpiceNumber(value)), p = std::max(0.1, ParseSpiceNumber(ratedPower));
    return (v * v) / p;
}
void Lamp::Draw() {
    const auto& th = TextRenderer::Theme();
    double rv = std::max(1.0, ParseSpiceNumber(value)), rp = std::max(0.1, ParseSpiceNumber(ratedPower));
    if (showSimulationData && !isBurned && std::abs(voltage) > rv * 1.55) { isBurned = true; stateChanged = true; }
    float glow = (showSimulationData && !isBurned) ? (float)std::min(1.0, power / rp) : 0.0f;
    Color col = isSelected ? th.accent : th.compStroke;
    if (glow > 0.02f) {
        DrawCircleV(position, 38.0f + glow*16.0f, Fade({255,215,70,255}, glow * 0.22f));
        DrawCircleV(position, 22.0f, Fade({255,235,120,255}, glow * 0.55f));
    }
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-18,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({18,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawCircleV(position, 18.0f, Fade({255,220,80,255}, 0.06f + glow * 0.35f));
    DrawCircleLinesV(position, 18.0f, isBurned ? RED : col);
    if (!isBurned) {
        DrawSmoothLine(RotatePoint({-12,-12}), RotatePoint({12,12}), 2.0f, glow > 0.1f ? YELLOW : col);
        DrawSmoothLine(RotatePoint({-12, 12}), RotatePoint({12,-12}), 2.0f, glow > 0.1f ? YELLOW : col);
    } else {
        Rectangle fb = {position.x-20, position.y+20, 40, 16}; DrawRectangleRounded(fb,0.3f,4,MAROON);
        TextRenderer::DrawCentered(TextRenderer::Tr("FIX"), fb, 10.5f, WHITE);
    }
    TextRenderer::Draw(id, position.x-12, position.y-34, 11.5f, th.accent);
    if (!isBurned) TextRenderer::Draw(value+"V "+ratedPower+"W", position.x-24, position.y+21, 10.5f, GOLD);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
void Lamp::UpdateValueInput(Vector2 mp) {
    stateChanged = false;
    if (isBurned && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mp,{position.x-20,position.y+20,40,16})) { isBurned=false; stateChanged=true; }
}
std::string Lamp::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    std::ostringstream ss;
    ss << "R_" << id << " " << pins[0].netNode << " " << pins[1].netNode << " " << (isBurned ? 1e8 : GetResistance());
    return ss.str();
}

// --- 6. DC Motor (Animated Rotor!) ---
DCMotor::DCMotor(Vector2 pos, std::string cid, std::string resVal) {
    position = pos; id = cid; value = CleanSpiceValue(resVal); inductance = "5mH"; type = "DCMotor"; unit = "Ohm";
    pins.push_back(Pin("Pos+", {-40,0})); pins.push_back(Pin("Neg-", {40,0})); UpdatePinsWorldPositions();
}
void DCMotor::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    if (showSimulationData) rotorAngle += (float)(current * 550.0 * GetFrameTime());
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-20,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({20,0}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawCircleV(position, 20.0f, Fade(SKYBLUE, showSimulationData && std::abs(current)>0.01 ? 0.16f : 0.06f));
    DrawCircleLinesV(position, 20.0f, col);
    // شفرات دوارة حسب سرعة واتجاه التيار
    for (int k = 0; k < 3; ++k) {
        float a = (rotorAngle + k * 120.0f) * 3.14159f / 180.0f;
        DrawLineEx(position, {position.x + cosf(a)*15.0f, position.y + sinf(a)*15.0f}, 2.4f, {80,210,255,255});
    }
    DrawCircleV(position, 5.0f, col);
    TextRenderer::Draw("M", position.x-4, position.y-36, 13.0f, SKYBLUE);
    int rpm = showSimulationData ? (int)(std::abs(current) * 2400.0) : 0;
    TextRenderer::Draw(showSimulationData ? TextFormat("%d RPM", rpm) : (value+" Ohm"), position.x-22, position.y+22, 10.5f, SKYBLUE);
    DrawCircleV(pins[0].worldPosition, 3.8f, {235,80,80,255}); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string DCMotor::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    std::string m1 = "int_"+id, m2 = "int2_"+id;
    return "V_AM_"+id+" "+std::to_string(pins[0].netNode)+" "+m1+" DC 0\n"
         + "R_"+id+" "+m1+" "+m2+" "+CleanSpiceValue(value)+"\n"
         + "L_"+id+" "+m2+" "+std::to_string(pins[1].netNode)+" "+CleanSpiceValue(inductance);
}

// --- 7. Electromagnetic Relay (4 pins) ---
Relay::Relay(Vector2 pos, std::string cid, std::string coilV) {
    position = pos; id = cid; value = CleanSpiceValue(coilV); coilRes = "100"; type = "Relay"; unit = "V";
    pins.push_back(Pin("Coil+", {-40,-20})); pins.push_back(Pin("Coil-", {-40,20}));
    pins.push_back(Pin("Com",   { 40,-20})); pins.push_back(Pin("NO",    { 40,20}));
    UpdatePinsWorldPositions();
}
void Relay::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    double cv = std::max(1.0, ParseSpiceNumber(value));
    energized = (showSimulationData && std::abs(voltage) >= cv * 0.65);
    Rectangle body = {position.x-26, position.y-28, 52, 56};
    DrawRectangleRounded(body, 0.14f, 6, Fade(energized ? GREEN : col, energized ? 0.16f : 0.05f));
    DrawRectangleRoundedLines(body, 0.14f, 6, 1.8f, energized ? Color{50,220,120,255} : col);
    for (int i=0;i<4;++i) DrawSmoothLine(pins[i].worldPosition, RotatePoint({(i<2?-26.0f:26.0f),(i%2==0?-20.0f:20.0f)}), 2.0f, th.compLead);
    // ملف المغناطيس يساراً + مفتاح التلامس يميناً
    for (int i=0;i<3;++i) DrawRotatedArc({-14.0f,-10.0f+i*10.0f}, 4.5f, -90, 90, 2.0f, energized ? YELLOW : ORANGE, 8);
    DrawSmoothLine(RotatePoint({14,-16}), RotatePoint({energized?14.0f:4.0f, 16}), 2.6f, energized ? GREEN : col);
    TextRenderer::Draw(id+" "+value+"V", position.x-22, position.y-42, 11.0f, th.accent);
    for (int i=0;i<4;++i) DrawCircleV(pins[i].worldPosition, 3.8f, th.pinColor);
}
std::string Relay::GetSpiceString() const {
    if (pins.size()<4 || pins[0].netNode<0 || pins[1].netNode<0 || pins[2].netNode<0 || pins[3].netNode<0) return "";
    double vt = std::max(0.8, ParseSpiceNumber(value) * 0.65);
    std::ostringstream ss;
    ss << "R_COIL_" << id << " " << pins[0].netNode << " " << pins[1].netNode << " " << CleanSpiceValue(coilRes) << "\n"
       << "S_" << id << " " << pins[2].netNode << " " << pins[3].netNode << " " << pins[0].netNode << " " << pins[1].netNode << " RMOD_" << id << "\n"
       << ".model RMOD_" << id << " sw(vt=" << vt << " vh=0.3 ron=0.05 roff=100Meg)";
    return ss.str();
}

// --- 8. Digital Voltmeter ---
Voltmeter::Voltmeter(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Voltmeter"; unit = "V";
    pins.push_back(Pin("Pos+", {-20,0})); pins.push_back(Pin("Neg-", {20,0})); UpdatePinsWorldPositions();
}
void Voltmeter::Draw() {
    const auto& th = TextRenderer::Theme();
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-18,0}), 2.0f, {235,80,80,255});
    DrawSmoothLine(RotatePoint({18,0}), pins[1].worldPosition, 2.0f, {80,155,245,255});
    Rectangle box = {position.x-30, position.y-18, 60, 36};
    DrawRectangleRounded(box, 0.2f, 6, {14,22,34,255});
    DrawRectangleRoundedLines(box, 0.2f, 6, 1.8f, isSelected ? th.accent : Color{60,215,130,255});
    TextRenderer::DrawCentered(showSimulationData ? FormatUnit(voltage,"V") : "V-METER", box, 11.0f, {80,245,150,255});
    DrawCircleV(pins[0].worldPosition, 4.0f, {235,80,80,255}); DrawCircleV(pins[1].worldPosition, 4.0f, {80,155,245,255});
}
std::string Voltmeter::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    return "R_VM_"+id+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" 100Meg";
}

// --- 9. Digital Ammeter ---
Ammeter::Ammeter(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; type = "Ammeter"; unit = "A";
    pins.push_back(Pin("In+", {-20,0})); pins.push_back(Pin("Out-", {20,0})); UpdatePinsWorldPositions();
}
void Ammeter::Draw() {
    const auto& th = TextRenderer::Theme();
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({-18,0}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({18,0}), pins[1].worldPosition, 2.2f, th.compLead);
    Rectangle box = {position.x-30, position.y-18, 60, 36};
    DrawRectangleRounded(box, 0.2f, 6, {24,20,12,255});
    DrawRectangleRoundedLines(box, 0.2f, 6, 1.8f, isSelected ? th.accent : ORANGE);
    TextRenderer::DrawCentered(showSimulationData ? FormatUnit(current,"A") : "A-METER", box, 11.0f, {255,205,70,255});
    DrawCircleV(pins[0].worldPosition, 4.0f, ORANGE); DrawCircleV(pins[1].worldPosition, 4.0f, th.pinColor);
}
std::string Ammeter::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    return "V_AM_"+id+" "+std::to_string(pins[0].netNode)+" "+std::to_string(pins[1].netNode)+" DC 0";
}

// --- 10. Oscilloscope Voltage Probe (CH1..CH4 vs GND) ---
VoltageProbe::VoltageProbe(Vector2 pos, std::string cid, int ch) {
    position = pos; id = cid; channel = ch; value = "CH"+std::to_string(ch); type = "VoltageProbe"; unit = "V";
    pins.push_back(Pin("Tip", {0,20})); UpdatePinsWorldPositions();
}
void VoltageProbe::CycleChannel() { channel = (channel % 4) + 1; value = "CH" + std::to_string(channel); }
Color VoltageProbe::GetChannelColor() const {
    if (channel==1) return {255,220,50,255};
    if (channel==2) return {40,225,255,255};
    if (channel==3) return {255,95,220,255};
    return {80,250,125,255};
}
void VoltageProbe::Draw() {
    Color cc = GetChannelColor();
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({0,2}), 2.4f, cc);
    DrawTriangle(RotatePoint({0,4}), RotatePoint({-11,-14}), RotatePoint({11,-14}), cc);
    DrawCircleV(RotatePoint({0,-14}), 11.0f, {16,22,32,255});
    DrawCircleLinesV(RotatePoint({0,-14}), 11.0f, isSelected ? WHITE : cc);
    TextRenderer::Draw(value, position.x-11, position.y-20, 11.0f, cc);
    if (showSimulationData) TextRenderer::Draw(FormatUnit(voltage,"V"), position.x+14, position.y-20, 11.0f, cc);
    DrawCircleV(pins[0].worldPosition, 4.0f, cc);
}
void VoltageProbe::UpdateValueInput(Vector2 mp) { stateChanged = false; }
std::string VoltageProbe::GetSpiceString() const {
    if (pins.empty() || pins[0].netNode < 0) return "";
    return "R_PRB_"+id+" "+std::to_string(pins[0].netNode)+" 0 1G";
}