#include "TouchKeyboard.h"
#include "../Graphics/TextRenderer.h"
#include <algorithm>
#include <cctype>
#include <vector>

bool TouchKeyboard::isOpen = false;
bool TouchKeyboard::isShift = false;
bool TouchKeyboard::justCommitted = false;
std::string TouchKeyboard::title = "";
std::string TouchKeyboard::buffer = "";
std::string* TouchKeyboard::targetPtr = nullptr;
std::function<void()> TouchKeyboard::onCommit = nullptr;

struct KeyItem { std::string label; std::string insert; float weight; int action; };
// action: 0=type, 1=shift, 2=backspace, 3=clear, 4=ok, 5=cancel

static std::vector<std::vector<KeyItem>> BuildRows(bool shift) {
    auto ch = [&](const char* low, const char* up) -> KeyItem {
        const char* s = shift ? up : low;
        return {s, s, 1.0f, 0};
    };
    return {
        { {"1","1",1,0},{"2","2",1,0},{"3","3",1,0},{"4","4",1,0},{"5","5",1,0},{"6","6",1,0},
          {"7","7",1,0},{"8","8",1,0},{"9","9",1,0},{"0","0",1,0},{".",".",1,0},{"-","-",1,0} },
        { ch("q","Q"),ch("w","W"),ch("e","E"),ch("r","R"),ch("t","T"),ch("y","Y"),ch("u","U"),ch("i","I"),ch("o","O"),ch("p","P") },
        { ch("a","A"),ch("s","S"),ch("d","D"),ch("f","F"),ch("g","G"),ch("h","H"),ch("j","J"),ch("k","K"),ch("l","L") },
        { {"Aa","",1.35f,1}, ch("z","Z"),ch("x","X"),ch("c","C"),ch("v","V"),ch("b","B"),ch("n","N"),ch("m","M"), {"DEL","",1.65f,2} },
        { {"k","k",0.9f,0},{"Meg","Meg",1.1f,0},{"m","m",0.9f,0},{"u","u",0.9f,0},{"n","n",0.9f,0},{"p","p",0.9f,0},
          {"SPACE"," ",1.7f,0},{"CLR","",1.1f,3},{"OK","",1.8f,4} }
    };
}

static Rectangle GetKbBox(int sw, int sh) {
    float w = std::min((float)sw - 24.0f, 840.0f);
    float h = std::min((float)sh - 40.0f, 322.0f);
    return { (sw - w) * 0.5f, (float)sh - h - 14.0f, w, h };
}

void TouchKeyboard::Open(const std::string& fieldLabel, std::string* target, std::function<void()> commitCb) {
    if (!target) return;
    title = fieldLabel;
    targetPtr = target;
    buffer = *target;
    onCommit = std::move(commitCb);
    isOpen = true;
    isShift = false;
}

void TouchKeyboard::Close() {
    isOpen = false;
    targetPtr = nullptr;
    onCommit = nullptr;
}

static void CommitValue() {
    if (TouchKeyboard::targetPtr && !TouchKeyboard::buffer.empty()) {
        *TouchKeyboard::targetPtr = TouchKeyboard::buffer;
        if (TouchKeyboard::onCommit) TouchKeyboard::onCommit();
        TouchKeyboard::justCommitted = true;
    }
    TouchKeyboard::Close();
}

bool TouchKeyboard::Update(int sw, int sh) {
    if (!isOpen) return false;

    // دعم الكتابة أيضاً من لوحة مفاتيح الكمبيوتر الفيزيائية
    int k = GetCharPressed();
    while (k > 0) {
        if (k >= 32 && k <= 125 && buffer.size() < 20) buffer += (char)k;
        k = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !buffer.empty()) buffer.pop_back();
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) { CommitValue(); return true; }
    if (IsKeyPressed(KEY_ESCAPE)) { Close(); return true; }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return true;

    Rectangle box = GetKbBox(sw, sh);
    Vector2 m = GetMousePosition();

    // النقر خارج لوحة المفاتيح يغلقها
    if (!CheckCollisionPointRec(m, box)) { Close(); return true; }

    // زر الإغلاق X في الأعلى
    Rectangle closeBtn = { box.x + box.width - 44.0f, box.y + 8.0f, 34.0f, 36.0f };
    if (CheckCollisionPointRec(m, closeBtn)) { Close(); return true; }

    auto rows = BuildRows(isShift);
    float pad = 8.0f, gap = 6.0f;
    float topY = box.y + 54.0f;
    float availH = box.height - 62.0f;
    float rowH = (availH - gap * 4.0f) / 5.0f;

    for (int r = 0; r < (int)rows.size(); ++r) {
        float sumW = 0.0f;
        for (const auto& it : rows[r]) sumW += it.weight;
        float availW = box.width - pad * 2.0f - gap * (rows[r].size() - 1);
        float curX = box.x + pad;
        float curY = topY + r * (rowH + gap);

        for (const auto& it : rows[r]) {
            float kw = availW * (it.weight / sumW);
            Rectangle kr = { curX, curY, kw, rowH };
            if (CheckCollisionPointRec(m, kr)) {
                if (it.action == 0) {
                    if (buffer.size() + it.insert.size() <= 20) buffer += it.insert;
                } else if (it.action == 1) {
                    isShift = !isShift;
                } else if (it.action == 2) {
                    if (!buffer.empty()) buffer.pop_back();
                } else if (it.action == 3) {
                    buffer.clear();
                } else if (it.action == 4) {
                    CommitValue();
                }
                return true;
            }
            curX += kw + gap;
        }
    }
    return true;
}

void TouchKeyboard::Draw(int sw, int sh) {
    if (!isOpen) return;
    const auto& th = TextRenderer::Theme();

    // خلفية معتمة خفيفة خلف اللوحة للتركيز
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.45f));

    Rectangle box = GetKbBox(sw, sh);
    DrawRectangleRounded(box, 0.04f, 8, {20, 25, 36, 252});
    DrawRectangleRoundedLines(box, 0.04f, 8, 2.0f, th.accent);

    // شريط المعاينة العلوي (اسم الحقل + القيمة الحالية)
    Rectangle disp = { box.x + 10.0f, box.y + 8.0f, box.width - 62.0f, 36.0f };
    DrawRectangleRounded(disp, 0.2f, 6, {11, 15, 22, 255});
    DrawRectangleRoundedLines(disp, 0.2f, 6, 1.4f, {80, 155, 245, 255});

    std::string preview = buffer + "_";
    TextRenderer::Draw(preview, disp.x + 12.0f, disp.y + 8.0f, 19.0f, {80, 245, 155, 255});
    float tw = TextRenderer::Measure(title, 14.0f);
    TextRenderer::Draw(title, disp.x + disp.width - tw - 12.0f, disp.y + 10.0f, 14.0f, {155, 170, 195, 255});

    Rectangle closeBtn = { box.x + box.width - 44.0f, box.y + 8.0f, 34.0f, 36.0f };
    DrawRectangleRounded(closeBtn, 0.22f, 6, {175, 48, 56, 255});
    TextRenderer::DrawCentered("X", closeBtn, 17.0f, WHITE);

    auto rows = BuildRows(isShift);
    float pad = 8.0f, gap = 6.0f;
    float topY = box.y + 54.0f;
    float availH = box.height - 62.0f;
    float rowH = (availH - gap * 4.0f) / 5.0f;
    Vector2 m = GetMousePosition();

    for (int r = 0; r < (int)rows.size(); ++r) {
        float sumW = 0.0f;
        for (const auto& it : rows[r]) sumW += it.weight;
        float availW = box.width - pad * 2.0f - gap * (rows[r].size() - 1);
        float curX = box.x + pad;
        float curY = topY + r * (rowH + gap);

        for (const auto& it : rows[r]) {
            float kw = availW * (it.weight / sumW);
            Rectangle kr = { curX, curY, kw, rowH };
            bool hv = CheckCollisionPointRec(m, kr);

            Color bg = hv ? Color{62, 82, 118, 255} : Color{36, 44, 60, 255};
            Color tc = WHITE;
            if (it.action == 1)      bg = isShift ? Color{50, 125, 220, 255} : Color{48, 56, 74, 255};
            else if (it.action == 2) bg = hv ? Color{210, 75, 75, 255} : Color{155, 52, 56, 255};
            else if (it.action == 3) bg = hv ? Color{185, 110, 35, 255} : Color{135, 80, 28, 255};
            else if (it.action == 4) bg = hv ? Color{45, 195, 105, 255} : Color{32, 158, 82, 255};
            else if (r == 4 && it.action == 0 && it.label != "SPACE") { bg = hv ? Color{55, 95, 145, 255} : Color{34, 60, 95, 255}; tc = SKYBLUE; }

            DrawRectangleRounded(kr, 0.22f, 6, bg);
            DrawRectangleRoundedLines(kr, 0.22f, 6, 1.0f, Fade(WHITE, 0.14f));

            std::string lbl = it.label;
            if (it.action == 3) lbl = TextRenderer::Tr("ClearKey");
            if (it.action == 4) lbl = TextRenderer::Tr("SaveOK");
            TextRenderer::DrawCentered(lbl, kr, (lbl.size() > 3) ? 14.0f : 17.5f, tc);
            curX += kw + gap;
        }
    }
}