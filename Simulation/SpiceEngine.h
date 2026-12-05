#pragma once
#include <string>

class SpiceEngine {
public:
    // دالة لتشغيل المحاكاة باستخدام الـ Netlist
    static void Run(const std::string& netlist);

    // دالة لاستخراج النتائج الخام
    static std::string GetOutput();
};