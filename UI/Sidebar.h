#pragma once
#include "../Libraries/raylib/raylib.h"
#include <string>
#include <vector>

class Sidebar {
public:
    Sidebar();
    void Update(int screenHeight, bool visible);
    void Draw(int screenHeight, bool visible);
    bool IsButtonPressed(const std::string& id) const;
    bool IsMouseOver(bool visible) const;
private:
    struct Item { std::string id; bool isHeader; };
    Rectangle panel;
    float scrollOffset, maxScroll, lastTouchY = 0;
    bool draggingBar = false, touchSwiping = false, didSwipe = false, hasTapClick = false;
    Vector2 touchDownPos = {0,0}, tapReleasePos = {0,0};
    std::vector<Item> items;
    Rectangle GetListArea() const;
    Rectangle GetItemRect(int i) const;
};