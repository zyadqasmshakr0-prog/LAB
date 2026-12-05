#pragma once
#include "../Libraries/raylib/raylib.h"
#include <string>
#include <vector>

class Sidebar {
public:
    Sidebar();
    void Draw(int screenHeight);
    bool IsButtonPressed(const std::string& id) const;
    bool IsMouseOver() const;
private:
    struct Item { std::string id; bool isHeader; };
    Rectangle panel;
    float scrollOffset, maxScroll;
    bool draggingBar = false;
    std::vector<Item> items;
    Rectangle GetListArea() const;
    Rectangle GetItemRect(int i) const;
};