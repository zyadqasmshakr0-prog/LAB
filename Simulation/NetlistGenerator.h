#pragma once
#include <vector>
#include <memory>
#include <string>
#include "../Components/Component.h"


class NetlistGenerator {
public:
    // دالة لتوليد نص الـ Netlist من المكونات الحالية في مساحة العمل
    static std::string Generate(const std::vector<std::unique_ptr<Component>>& components);
};