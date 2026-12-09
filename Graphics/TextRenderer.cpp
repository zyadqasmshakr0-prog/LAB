#include "TextRenderer.h"
#include <algorithm>
#include <map>

bool TextRenderer::isArabic = true;
bool TextRenderer::isDarkMode = true;
Font TextRenderer::uiFont = {0};
bool TextRenderer::fontLoaded = false;

static const AppTheme DARK_T = {
    {18,22,30,255},{28,34,46,255},{38,46,62,255},{24,29,39,255},{48,58,76,255},
    {34,42,56,255},{48,64,92,255},{235,240,248,255},{145,158,180,255},{75,165,255,255},
    {220,230,245,255},{170,185,205,255},{90,180,255,255},{115,130,152,255}
};
static const AppTheme LIGHT_T = {
    {247,249,252,255},{232,237,244,255},{210,218,230,255},{255,255,255,255},{210,218,230,255},
    {246,248,252,255},{222,235,252,255},{32,38,48,255},{105,118,138,255},{28,92,175,255},
    {45,52,64,255},{30,35,45,255},{28,92,175,255},{95,108,125,255}
};

const AppTheme& TextRenderer::Theme() { return isDarkMode ? DARK_T : LIGHT_T; }

const char* TextRenderer::Tr(const char* key) {
    if (!isArabic) return key;
    static const std::map<std::string, const char*> AR = {
        {"RUN", "\u062A\u0634\u063A\u064A\u0644"},
        {"STOP", "\u0625\u064A\u0642\u0627\u0641"},
        {"Full Demo", "\u062F\u0627\u0626\u0631\u0629 \u0627\u062E\u062A\u0628\u0627\u0631"},
        {"Fit", "\u062A\u0648\u0633\u064A\u0637"},
        {"Dark", "\u0644\u064A\u0644\u064A"},
        {"Light", "\u0646\u0647\u0627\u0631\u064A"},
        {"HD Simulator", "\u0645\u062D\u0627\u0643\u064A \u0627\u0644\u062F\u0648\u0627\u0626\u0631"},
        {"POWER & CONTROL", "\u0627\u0644\u0637\u0627\u0642\u0629 \u0648\u0627\u0644\u062A\u062D\u0643\u0645"},
        {"Battery", "\u0628\u0637\u0627\u0631\u064A\u0629 DC"},
        {"Ground", "\u0623\u0631\u0636\u064A GND"},
        {"Switch", "\u0645\u0641\u062A\u0627\u062D"},
        {"Fuse", "\u0641\u064A\u0648\u0632"},
        {"PASSIVE", "\u0639\u0646\u0627\u0635\u0631 \u062E\u0627\u0645\u0644\u0629"},
        {"Resistor", "\u0645\u0642\u0627\u0648\u0645\u0629"},
        {"Capacitor", "\u0645\u0643\u062B\u0641"},
        {"Inductor", "\u0645\u0644\u0641 \u062D\u062B\u064A"},
        {"Transformer", "\u0645\u062D\u0648\u0644"},
        {"SEMICONDUCTORS", "\u0623\u0634\u0628\u0627\u0647 \u0645\u0648\u0635\u0644\u0627\u062A"},
        {"Diode", "\u062F\u0627\u064A\u0648\u062F"},
        {"LED", "\u0644\u064A\u062F \u0636\u0648\u0626\u064A"},
        {"Transistor", "\u062A\u0631\u0627\u0646\u0632\u0633\u062A\u0648\u0631"},
        {"MOSFET", "\u0645\u0648\u0633\u0641\u062A"},
        {"TOOLS", "\u0623\u062F\u0648\u0627\u062A"},
        {"Rotate", "\u062A\u062F\u0648\u064A\u0631 (R)"},
        {"Duplicate", "\u062A\u0643\u0631\u0627\u0631 (Ctrl+D)"},
        {"Delete", "\u062D\u0630\u0641"},
        {"Clear All", "\u0645\u0633\u062D \u0627\u0644\u0643\u0644"},
        {"Inspector & Scope", "\u0627\u0644\u0641\u0627\u062D\u0635 \u0648\u0627\u0644\u0623\u0648\u0633\u064A\u0644\u0648\u0633\u0643\u0648\u0628"},
        {"OSCILLOSCOPE", "\u0631\u0627\u0633\u0645 \u0627\u0644\u0625\u0634\u0627\u0631\u0629"},
        {"LIVE MEASUREMENTS", "\u0627\u0644\u0642\u064A\u0627\u0633\u0627\u062A \u0627\u0644\u062D\u064A\u0629"},
        {"Type: ", "\u0627\u0644\u0646\u0648\u0639: "},
        {"ID: ", "\u0627\u0644\u0645\u0639\u0631\u0641: "},
        {"Value: ", "\u0627\u0644\u0642\u064A\u0645\u0629: "},
        {"Status: ", "\u0627\u0644\u062D\u0627\u0644\u0629: "},
        {"Voltage: ", "\u0627\u0644\u062C\u0647\u062F: "},
        {"Current: ", "\u0627\u0644\u062A\u064A\u0627\u0631: "},
        {"Power: ", "\u0627\u0644\u0642\u062F\u0631\u0629: "},
        {"OK", "\u0633\u0644\u064A\u0645"},
        {"BURNED", "\u0645\u062D\u062A\u0631\u0642"},
        {"EMITTING", "\u0645\u0636\u064A\u0621"},
        {"OFF", "\u0645\u0646\u0637\u0641\u0626"},
        {"ON", "\u0645\u063A\u0644\u0642"},
        {"CLOSED", "\u0645\u063A\u0644\u0642"},
        {"OPEN", "\u0645\u0641\u062A\u0648\u062D"},
        {"FIX", "\u0625\u0635\u0644\u0627\u062D"},
        {"NGSPICE Ready", "\u0645\u062D\u0631\u0643 NGSPICE \u062C\u0627\u0647\u0632"},
        {"Select a component", "\u0627\u062E\u062A\u0631 \u0623\u064A \u0639\u0646\u0635\u0631 \u0644\u0641\u062D\u0635\u0647"},
        {"Click Full Demo above", "\u0627\u0636\u063A\u0637 \u062F\u0627\u0626\u0631\u0629 \u0627\u062E\u062A\u0628\u0627\u0631 \u0628\u0627\u0644\u0623\u0639\u0644\u0649"},
                {"Ready Circuits", "\u062F\u0648\u0627\u0626\u0631 \u062C\u0627\u0647\u0632\u0629"},
        {"Click Ready Circuits", "\u0627\u0636\u063A\u0637 \u062F\u0648\u0627\u0626\u0631 \u062C\u0627\u0647\u0632\u0629 \u0628\u0627\u0644\u0623\u0639\u0644\u0649"},
        {"ACSource", "\u0645\u0635\u062F\u0631 \u0645\u062A\u0631\u062F\u062F AC"},
        {"VarResistor", "\u0645\u0642\u0627\u0648\u0645\u0629 \u0645\u062A\u063A\u064A\u0631\u0629"},
        {"Voltage (V)", "\u0627\u0644\u062C\u0647\u062F (V)"},
        {"Max Current (A)", "\u0623\u0642\u0635\u0649 \u062A\u064A\u0627\u0631 (A)"},
        {"Internal R (Ohm)", "\u0627\u0644\u0645\u0642\u0627\u0648\u0645\u0629 \u0627\u0644\u062F\u0627\u062E\u0644\u064A\u0629"},
        {"Amplitude (V)", "\u0633\u0639\u0629 \u0627\u0644\u062C\u0647\u062F (V)"},
        {"Frequency (Hz)", "\u0627\u0644\u062A\u0631\u062F\u062F (Hz)"},
        {"Model", "\u0627\u0644\u0645\u0648\u062F\u064A\u0644"},
        {"Beta (hFE)", "\u0645\u0639\u0627\u0645\u0644 \u0627\u0644\u062A\u0643\u0628\u064A\u0631 Beta"},
        {"Threshold Vto (V)", "\u062C\u0647\u062F \u0627\u0644\u0639\u062A\u0628\u0629 Vto"},
        {"Coupling K", "\u0645\u0639\u0627\u0645\u0644 \u0627\u0644\u0627\u0642\u062A\u0631\u0627\u0646 K"},
        {"Primary L1", "\u0627\u0644\u0645\u0644\u0641 \u0627\u0644\u0627\u0628\u062A\u062F\u0627\u0626\u064A L1"},
        {"Secondary L2", "\u0627\u0644\u0645\u0644\u0641 \u0627\u0644\u062B\u0627\u0646\u0648\u064A L2"},
        {"Value", "\u0627\u0644\u0642\u064A\u0645\u0629"},
        {"Wiper", "\u0646\u0633\u0628\u0629 \u0627\u0644\u0645\u0642\u0627\u0648\u0645\u0629"},
        {"Switch: ON", "\u0627\u0644\u0645\u0641\u062A\u0627\u062D: \u0645\u063A\u0644\u0642 (ON)"},
        {"Switch: OFF", "\u0627\u0644\u0645\u0641\u062A\u0627\u062D: \u0645\u0641\u062A\u0648\u062D (OFF)"},
        {"Color: ", "\u0627\u0644\u0644\u0648\u0646: "},
        {"Demo1", "1. \u0644\u064A\u062F \u0648\u0645\u0642\u0627\u0648\u0645\u0629 \u0645\u062A\u063A\u064A\u0631\u0629 \u0648\u0645\u0641\u062A\u0627\u062D"},
        {"Demo2", "2. \u062F\u0627\u0626\u0631\u0629 \u0634\u062D\u0646 \u0645\u0643\u062B\u0641 RC"},
        {"Demo3", "3. \u0645\u0642\u0648\u0645 \u0645\u0648\u062C\u0629 \u0645\u062A\u0631\u062F\u062F\u0629 AC"},
        {"Demo4", "4. \u0645\u0641\u062A\u0627\u062D \u062A\u0631\u0627\u0646\u0632\u0633\u062A\u0648\u0631 NPN"},
        {"Demo5", "5. \u0645\u062D\u0648\u0644 \u0631\u0627\u0641\u0639 \u0644\u0644\u062C\u0647\u062F AC"},
        {"Demo6", "6. \u0627\u0644\u062F\u0627\u0626\u0631\u0629 \u0627\u0644\u0634\u0627\u0645\u0644\u0629 (12 \u0639\u0646\u0635\u0631)"},
                {"CurrentSource", "\u0645\u0635\u062F\u0631 \u062A\u064A\u0627\u0631 \u062B\u0627\u0628\u062A (I)"},
        {"DC Offset (V)", "\u0625\u0632\u0627\u062D\u0629 DC (V)"},
        {"Current (A)", "\u0634\u062F\u0629 \u0627\u0644\u062A\u064A\u0627\u0631 (A)"},
        {"Forward Vf (V)", "\u062C\u0647\u062F \u0627\u0644\u062A\u0634\u063A\u064A\u0644 Vf (V)"},
        {"Max Current (mA)", "\u0623\u0642\u0635\u0649 \u062A\u064A\u0627\u0631 (mA)"},
        {"Internal Rs (Ohm)", "\u0627\u0644\u0645\u0642\u0627\u0648\u0645\u0629 \u0627\u0644\u062F\u0627\u062E\u0644\u064A\u0629 Rs"},
        {"Wave: ", "\u0646\u0648\u0639 \u0627\u0644\u0645\u0648\u062C\u0629: "},
                {"ElectrolyticCap", "\u0645\u0643\u062B\u0641 \u0645\u0633\u062A\u0642\u0637\u0628"},
        {"ZenerDiode", "\u062F\u0627\u064A\u0648\u062F \u0632\u064A\u0646\u0631"},
        {"TransistorPNP", "\u062A\u0631\u0627\u0646\u0632\u0633\u062A\u0648\u0631 PNP"},
        {"MOSFETP", "\u0645\u0648\u0633\u0641\u062A P-Ch"},
        {"SPDTSwitch", "\u0645\u0641\u062A\u0627\u062D \u0642\u0644\u0627\u0628 SPDT"},
        {"PushButton", "\u0632\u0631 \u0636\u0627\u063A\u0637"},
        {"LOADS & METERS", "\u0627\u0644\u0623\u062D\u0645\u0627\u0644 \u0648\u0627\u0644\u0642\u064A\u0627\u0633"},
        {"Lamp", "\u0645\u0635\u0628\u0627\u062D \u0641\u062A\u064A\u0644"},
        {"DCMotor", "\u0645\u062D\u0631\u0643 DC"},
        {"Relay", "\u0645\u0631\u062D\u0644 Relay"},
        {"Voltmeter", "\u0641\u0648\u0644\u062A\u0645\u064A\u062A\u0631 V"},
        {"Ammeter", "\u0623\u0645\u064A\u062A\u0631 A"},
        {"VoltageProbe", "\u0645\u0633\u0628\u0627\u0631 \u0623\u0648\u0633\u064A\u0644\u0648\u0633\u0643\u0648\u0628"},
        {"Capacitance", "\u0627\u0644\u0633\u0639\u0629"},
        {"Max Voltage (V)", "\u0623\u0642\u0635\u0649 \u062C\u0647\u062F (V)"},
        {"Zener Vz (V)", "\u062C\u0647\u062F \u0632\u064A\u0646\u0631 Vz (V)"},
        {"Rated V (V)", "\u062C\u0647\u062F \u0627\u0644\u0645\u0635\u0628\u0627\u062D (V)"},
        {"Rated P (W)", "\u0642\u062F\u0631\u0629 \u0627\u0644\u0645\u0635\u0628\u0627\u062D (W)"},
        {"Resistance (Ohm)", "\u0627\u0644\u0645\u0642\u0627\u0648\u0645\u0629 (Ohm)"},
        {"Inductance", "\u0627\u0644\u062D\u062B (H)"},
        {"Coil Voltage (V)", "\u062C\u0647\u062F \u0627\u0644\u0645\u0644\u0641 (V)"},
        {"Coil R (Ohm)", "\u0645\u0642\u0627\u0648\u0645\u0629 \u0627\u0644\u0645\u0644\u0641"},
        {"REV/BLOWN!", "\u0639\u0643\u0633 \u0642\u0637\u0628\u064A\u0629!"},
                {"Component Scope", "\u062A\u0630\u0628\u0630\u0628 \u0627\u0644\u0639\u0646\u0635\u0631 \u0627\u0644\u0645\u062D\u062F\u062F"},
        {"Full Circuit Scope", "\u062A\u0630\u0628\u0630\u0628 \u0627\u0644\u062F\u0627\u0626\u0631\u0629 \u0628\u0627\u0644\u0643\u0627\u0645\u0644"},
        {"Expand", "\u062A\u0643\u0628\u064A\u0631"},
        {"Normal", "\u0639\u0627\u062F\u064A"},
        {"Hide", "\u062A\u0635\u063A\u064A\u0631"},
                {"ElementsBtn", "\u0627\u0644\u0639\u0646\u0627\u0635\u0631"},
        {"PropsBtn", "\u0627\u0644\u062E\u0635\u0627\u0626\u0635"},
        {"ScopesBtn", "\u0627\u0644\u0645\u0648\u062C\u0627\u062A"},
        {"PanLock", "\u062A\u062D\u0631\u064A\u0643 \u0627\u0644\u0634\u0627\u0634\u0629"},
        {"EditMode", "\u062A\u062D\u0631\u064A\u0643 \u0627\u0644\u0639\u0646\u0627\u0635\u0631"},
        {"CancelWire", "\u0625\u0644\u063A\u0627\u0621 \u0627\u0644\u0633\u0644\u0643"}, {"SaveOK", "\u062D\u0641\u0638 OK"}, {"ClearKey", "\u0645\u0633\u062D"},         {"ProjectsBtn", "\u0627\u0644\u0645\u0634\u0627\u0631\u064A\u0639"},
        {"SavedProjects", "\u0630\u0627\u0643\u0631\u0629 \u0627\u0644\u0645\u0634\u0627\u0631\u064A\u0639 \u0627\u0644\u0645\u062D\u0641\u0648\u0638\u0629"},
        {"ProjectName", "\u0627\u0633\u0645 \u0627\u0644\u0645\u0634\u0631\u0648\u0639"},
        {"SaveProject", "\u062D\u0641\u0638 \u0627\u0644\u0645\u0634\u0631\u0648\u0639"},
        {"LoadProject", "\u0641\u062A\u062D"},
        {"NoSavedProjects", "\u0644\u0627 \u062A\u0648\u062C\u062F \u0645\u0634\u0627\u0631\u064A\u0639 \u0645\u062D\u0641\u0648\u0638\u0629 \u0628\u0639\u062F"},
        {"SavedOK", "\u062A\u0645 \u062D\u0641\u0638 \u0627\u0644\u0645\u0634\u0631\u0648\u0639 \u0628\u0646\u062C\u0627\u062D!"},
        {"Press RUN", "\u0627\u0636\u063A\u0637 \u062A\u0634\u063A\u064A\u0644"}
    };
    auto it = AR.find(key);
    return (it != AR.end()) ? it->second : key;
}

void TextRenderer::Init() {
    if (fontLoaded) return;
    std::vector<int> cps;
    for (int c = 32; c <= 126; ++c) cps.push_back(c);
    for (int c = 0x0600; c <= 0x06FF; ++c) cps.push_back(c);
    for (int c = 0xFE70; c <= 0xFEFF; ++c) cps.push_back(c);
#if defined(PLATFORM_ANDROID)
    uiFont = LoadFontEx("font.ttf", 36, cps.data(), (int)cps.size());
    if (uiFont.texture.id != 0) { SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR); fontLoaded = true; }
#else
    const char* paths[] = {"assets/font.ttf","C:\\Windows\\Fonts\\tahoma.ttf","C:\\Windows\\Fonts\\arial.ttf","C:\\Windows\\Fonts\\segoeui.ttf"};
    for (const char* p : paths) {
        if (FileExists(p)) {
            uiFont = LoadFontEx(p, 36, cps.data(), (int)cps.size());
            if (uiFont.texture.id != 0) { SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR); fontLoaded = true; break; }
        }
    }
#endif
    if (!fontLoaded) uiFont = GetFontDefault();
}

void TextRenderer::Shutdown() { if (fontLoaded) { UnloadFont(uiFont); fontLoaded = false; } }

struct AF { int b, iso, fin, ini, med; bool l; };
static const AF AT[] = {
    {0x0621,0xFE80,0xFE80,0xFE80,0xFE80,false},{0x0622,0xFE81,0xFE82,0xFE81,0xFE82,false},
    {0x0623,0xFE83,0xFE84,0xFE83,0xFE84,false},{0x0624,0xFE85,0xFE86,0xFE85,0xFE86,false},
    {0x0625,0xFE87,0xFE88,0xFE87,0xFE88,false},{0x0626,0xFE89,0xFE8A,0xFE8B,0xFE8C,true},
    {0x0627,0xFE8D,0xFE8E,0xFE8D,0xFE8E,false},{0x0628,0xFE8F,0xFE90,0xFE91,0xFE92,true},
    {0x0629,0xFE93,0xFE94,0xFE93,0xFE94,false},{0x062A,0xFE95,0xFE96,0xFE97,0xFE98,true},
    {0x062B,0xFE99,0xFE9A,0xFE9B,0xFE9C,true},{0x062C,0xFE9D,0xFE9E,0xFE9F,0xFEA0,true},
    {0x062D,0xFEA1,0xFEA2,0xFEA3,0xFEA4,true},{0x062E,0xFEA5,0xFEA6,0xFEA7,0xFEA8,true},
    {0x062F,0xFEA9,0xFEAA,0xFEA9,0xFEAA,false},{0x0630,0xFEAB,0xFEAC,0xFEAB,0xFEAC,false},
    {0x0631,0xFEAD,0xFEAE,0xFEAD,0xFEAE,false},{0x0632,0xFEAF,0xFEB0,0xFEAF,0xFEB0,false},
    {0x0633,0xFEB1,0xFEB2,0xFEB3,0xFEB4,true},{0x0634,0xFEB5,0xFEB6,0xFEB7,0xFEB8,true},
    {0x0635,0xFEB9,0xFEBA,0xFEBB,0xFEBC,true},{0x0636,0xFEBD,0xFEBE,0xFEBF,0xFEC0,true},
    {0x0637,0xFEC1,0xFEC2,0xFEC3,0xFEC4,true},{0x0638,0xFEC5,0xFEC6,0xFEC7,0xFEC8,true},
    {0x0639,0xFEC9,0xFECA,0xFECB,0xFECC,true},{0x063A,0xFECD,0xFECE,0xFECF,0xFED0,true},
    {0x0641,0xFED1,0xFED2,0xFED3,0xFED4,true},{0x0642,0xFED5,0xFED6,0xFED7,0xFED8,true},
    {0x0643,0xFED9,0xFEDA,0xFEDB,0xFEDC,true},{0x0644,0xFEDD,0xFEDE,0xFEDF,0xFEE0,true},
    {0x0645,0xFEE1,0xFEE2,0xFEE3,0xFEE4,true},{0x0646,0xFEE5,0xFEE6,0xFEE7,0xFEE8,true},
    {0x0647,0xFEE9,0xFEEA,0xFEEB,0xFEEC,true},{0x0648,0xFEED,0xFEEE,0xFEED,0xFEEE,false},
    {0x0649,0xFEEF,0xFEF0,0xFEEF,0xFEF0,false},{0x064A,0xFEF1,0xFEF2,0xFEF3,0xFEF4,true}
};
static const AF* FindAF(int c){ for(const auto& f:AT) if(f.b==c) return &f; return nullptr; }
static bool IsAr(int c){ return (c>=0x0600&&c<=0x06FF)||(c>=0xFE70&&c<=0xFEFF); }
static bool IsLtr(int c){ return (c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='.'||c=='_'||c=='-'||c=='+'||c=='%'||c=='/'; }

std::vector<int> TextRenderer::ShapeToCodepoints(const std::string& s) {
    std::vector<int> raw;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        int cp = 0;
        if ((c&0x80)==0){ cp=c; i+=1; }
        else if ((c&0xE0)==0xC0 && i+1<s.size()){ cp=((c&0x1F)<<6)|((unsigned char)s[i+1]&0x3F); i+=2; }
        else if ((c&0xF0)==0xE0 && i+2<s.size()){ cp=((c&0x0F)<<12)|(((unsigned char)s[i+1]&0x3F)<<6)|((unsigned char)s[i+2]&0x3F); i+=3; }
        else { i+=1; continue; }
        raw.push_back(cp);
    }
    bool hasAr = false;
    for (int cp : raw) if (IsAr(cp)) { hasAr = true; break; }
    if (!hasAr) return raw;

    std::vector<int> sh;
    for (size_t i = 0; i < raw.size(); ++i) {
        int cur = raw[i];
        const AF* cf = FindAF(cur);
        if (!cf) { sh.push_back(cur=='('?')':(cur==')'?'(':cur)); continue; }
        const AF* pf = (i>0) ? FindAF(raw[i-1]) : nullptr;
        bool cpv = (pf && pf->l && cur != 0x0621);
        if (cur == 0x0644 && i+1 < raw.size()) {
            int nx = raw[i+1], lig = 0;
            if (nx==0x0622) lig=cpv?0xFEF6:0xFEF5; else if (nx==0x0623) lig=cpv?0xFEF8:0xFEF7;
            else if (nx==0x0625) lig=cpv?0xFEFA:0xFEF9; else if (nx==0x0627) lig=cpv?0xFEFC:0xFEFB;
            if (lig) { sh.push_back(lig); ++i; continue; }
        }
        const AF* nf = (i+1<raw.size()) ? FindAF(raw[i+1]) : nullptr;
        bool cnx = (cf->l && nf && nf->b != 0x0621);
        sh.push_back((cpv&&cnx)?cf->med:(cpv?cf->fin:(cnx?cf->ini:cf->iso)));
    }
    std::reverse(sh.begin(), sh.end());
    for (size_t i = 0; i < sh.size();) {
        if (IsLtr(sh[i])) {
            size_t st = i, en = i;
            while (i < sh.size()) {
                if (IsLtr(sh[i])) { en = i + 1; ++i; }
                else if (sh[i]==' ' && i+1<sh.size() && IsLtr(sh[i+1])) ++i;
                else break;
            }
            std::reverse(sh.begin() + st, sh.begin() + en);
        } else ++i;
    }
    return sh;
}

float TextRenderer::Measure(const std::string& text, float fontSize) {
    auto cps = ShapeToCodepoints(text);
    float sc = fontSize / (float)uiFont.baseSize, tot = 0.0f;
    for (int cp : cps) {
        GlyphInfo g = GetGlyphInfo(uiFont, cp);
        tot += ((g.advanceX > 0) ? (float)g.advanceX : GetGlyphAtlasRec(uiFont, cp).width) * sc + 1.0f;
    }
    return tot;
}
void TextRenderer::Draw(const std::string& text, float x, float y, float fontSize, Color col) {
    auto cps = ShapeToCodepoints(text);
    if (!cps.empty()) DrawTextCodepoints(uiFont, cps.data(), (int)cps.size(), {x, y}, fontSize, 1.0f, col);
}
void TextRenderer::DrawCentered(const std::string& text, Rectangle box, float fontSize, Color col) {
    float w = Measure(text, fontSize);
    Draw(text, box.x + (box.width - w) * 0.5f, box.y + (box.height - fontSize) * 0.5f, fontSize, col);
}