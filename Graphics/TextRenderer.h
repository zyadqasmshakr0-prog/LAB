#pragma once
#include "../Libraries/raylib/raylib.h"
#include <string>
#include <vector>

struct AppTheme {
    Color canvasBg, gridMinor, gridMajor, panelBg, panelBorder;
    Color buttonBg, buttonHover, textMain, textMuted, accent;
    Color compStroke, compLead, pinColor, wireIdle;
};

class TextRenderer {
public:
    static bool isArabic;
    static bool isDarkMode;
    static void Init();
    static void Shutdown();
    static const AppTheme& Theme();
    static const char* Tr(const char* key);
    static void Draw(const std::string& text, float x, float y, float fontSize, Color color);
    static void DrawCentered(const std::string& text, Rectangle box, float fontSize, Color color);
    static float Measure(const std::string& text, float fontSize);
    static std::vector<int> ShapeToCodepoints(const std::string& utf8);
private:
    static Font uiFont;
    static bool fontLoaded;
};