#pragma once
#include "../Libraries/raylib/raylib.h"
#include <string>
#include <functional>

class TouchKeyboard {
public:
    static bool isOpen;
    static bool isShift;
    static bool justCommitted;
    static std::string title;
    static std::string buffer;
    static std::string* targetPtr;
    static std::function<void()> onCommit;

    static void Open(const std::string& fieldLabel, std::string* target, std::function<void()> commitCb = nullptr);
    static void Close();
    static bool Update(int sw, int sh);
    static void Draw(int sw, int sh);
};