#include "ProjectManager.h"
#include "TouchKeyboard.h"
#include "../Graphics/TextRenderer.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <cctype>
#include <dirent.h>
#ifdef _WIN32
#include <direct.h>
#define SHST_MKDIR(p) _mkdir(p)
#else
#include <sys/stat.h>
#define SHST_MKDIR(p) mkdir(p, 0755)
#endif

static std::string SanitizeName(const std::string& raw) {
    std::string out;
    for (char c : raw) {
        if (std::isalnum((unsigned char)c) || c == '_' || c == '-') out += c;
        else if (c == ' ') out += '_';
    }
    return out.empty() ? "Project1" : out;
}

static std::string EscField(const std::string& s) {
    std::string r = s;
    for (char& c : r) if (c == '|' || c == '\n' || c == '\r') c = '_';
    return r;
}

static std::vector<std::string> SplitPipe(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, '|')) parts.push_back(item);
    return parts;
}

std::string ProjectManager::GetStorageDir() {
#if defined(PLATFORM_ANDROID)
    const char* env = std::getenv("SHST_SAVE_DIR");
    std::string dir = (env && env[0]) ? std::string(env) : "/data/data/com.shstgbt.lab/files/projects";
#else
    std::string dir = "projects";
#endif
    SHST_MKDIR(dir.c_str());
    return dir;
}

bool ProjectManager::SaveSnapshotToFile(const std::string& rawName, const CircuitSnapshot& snap) {
    std::string name = SanitizeName(rawName);
    std::string path = GetStorageDir() + "/" + name + ".shst";
    std::ofstream f(path, std::ios::out | std::ios::trunc);
    if (!f.is_open()) return false;

    f << "SHST_V1\n";
    f << "META|" << snap.nextNum << "|" << snap.comps.size() << "|" << snap.wires.size() << "\n";
    for (const auto& c : snap.comps) {
        f << "C|" << EscField(c.type) << "|" << EscField(c.id) << "|" << EscField(c.value)
          << "|" << c.pos.x << "|" << c.pos.y << "|" << c.rot
          << "|" << EscField(c.e1) << "|" << EscField(c.e2) << "|" << EscField(c.e3)
          << "|" << c.fVal << "|" << (c.bVal ? 1 : 0) << "|" << c.iVal << "\n";
    }
    for (const auto& w : snap.wires) {
        f << "W|" << w.c1 << "|" << w.p1 << "|" << w.c2 << "|" << w.p2 << "|" << w.waypoints.size();
        for (const auto& wp : w.waypoints) f << "|" << wp.x << "|" << wp.y;
        f << "\n";
    }
    f.close();
    return true;
}

bool ProjectManager::LoadSnapshotFromFile(const std::string& rawName, CircuitSnapshot& out) {
    std::string path = GetStorageDir() + "/" + SanitizeName(rawName) + ".shst";
    std::ifstream f(path);
    if (!f.is_open()) return false;

    out = CircuitSnapshot();
    std::string line;
    if (!std::getline(f, line)) return false;
    if (line.rfind("SHST_V1", 0) != 0) return false;

    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto p = SplitPipe(line);
        if (p.empty()) continue;
        try {
            if (p[0] == "META" && p.size() >= 2) {
                out.nextNum = std::stoi(p[1]);
            } else if (p[0] == "C" && p.size() >= 13) {
                CompSnapshot cs;
                cs.type = p[1]; cs.id = p[2]; cs.value = p[3];
                cs.pos = {std::stof(p[4]), std::stof(p[5])};
                cs.rot = std::stof(p[6]);
                cs.e1 = p[7]; cs.e2 = p[8]; cs.e3 = p[9];
                cs.fVal = std::stof(p[10]);
                cs.bVal = (std::stoi(p[11]) != 0);
                cs.iVal = std::stoi(p[12]);
                out.comps.push_back(cs);
            } else if (p[0] == "W" && p.size() >= 6) {
                WireSnapshot ws;
                ws.c1 = std::stoi(p[1]); ws.p1 = std::stoi(p[2]);
                ws.c2 = std::stoi(p[3]); ws.p2 = std::stoi(p[4]);
                int cnt = std::stoi(p[5]);
                for (int i = 0; i < cnt && (6 + i*2 + 1) < (int)p.size(); ++i) {
                    ws.waypoints.push_back({std::stof(p[6 + i*2]), std::stof(p[6 + i*2 + 1])});
                }
                out.wires.push_back(ws);
            }
        } catch (...) {}
    }
    return true;
}

bool ProjectManager::DeleteProjectFile(const std::string& rawName) {
    std::string path = GetStorageDir() + "/" + SanitizeName(rawName) + ".shst";
    return (std::remove(path.c_str()) == 0);
}

void ProjectManager::RefreshList() {
    entries.clear();
    std::string dir = GetStorageDir();
    DIR* d = opendir(dir.c_str());
    if (!d) return;
    struct dirent* ent;
    while ((ent = readdir(d)) != nullptr) {
        std::string fn = ent->d_name;
        if (fn.size() > 5 && fn.substr(fn.size() - 5) == ".shst") {
            SavedProjectInfo info;
            info.name = fn.substr(0, fn.size() - 5);
            std::ifstream f(dir + "/" + fn);
            std::string h, meta;
            if (std::getline(f, h) && std::getline(f, meta)) {
                auto p = SplitPipe(meta);
                if (p.size() >= 4 && p[0] == "META") {
                    try { info.compCount = std::stoi(p[2]); info.wireCount = std::stoi(p[3]); } catch (...) {}
                }
            }
            entries.push_back(info);
        }
    }
    closedir(d);
    std::sort(entries.begin(), entries.end(), [](const SavedProjectInfo& a, const SavedProjectInfo& b){ return a.name < b.name; });
}

void ProjectManager::Open() {
    isOpen = true;
    scrollY = 0.0f;
    RefreshList();
}

void ProjectManager::Close() {
    isOpen = false;
    swiping = false;
}

static Rectangle GetModalBox(int sw, int sh) {
    float w = std::min((float)sw - 40.0f, 640.0f);
    float h = std::min((float)sh - 60.0f, 500.0f);
    return { (sw - w) * 0.5f, (sh - h) * 0.5f, w, h };
}

bool ProjectManager::Update(int sw, int sh) {
    if (statusTimer > 0.0f) statusTimer -= GetFrameTime();
    if (!isOpen) return false;

    if (IsKeyPressed(KEY_ESCAPE)) { Close(); return true; }

    Rectangle box = GetModalBox(sw, sh);
    Rectangle closeBtn = { box.x + box.width - 48.0f, box.y + 12.0f, 36.0f, 34.0f };
    Rectangle nameBox  = { box.x + 18.0f, box.y + 62.0f, box.width - 186.0f, 40.0f };
    Rectangle saveBtn  = { box.x + box.width - 158.0f, box.y + 62.0f, 140.0f, 40.0f };
    Rectangle listArea = { box.x + 18.0f, box.y + 116.0f, box.width - 36.0f, box.height - 134.0f };
    Vector2 m = GetMousePosition();

    float contentH = (float)entries.size() * 54.0f;
    float maxScroll = std::max(0.0f, contentH - listArea.height);
    if (CheckCollisionPointRec(m, listArea)) scrollY -= GetMouseWheelMove() * 44.0f;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (!CheckCollisionPointRec(m, box) || CheckCollisionPointRec(m, closeBtn)) { Close(); return true; }
        if (CheckCollisionPointRec(m, nameBox)) {
            TouchKeyboard::Open(TextRenderer::Tr("ProjectName"), &saveNameInput);
            return true;
        }
        if (CheckCollisionPointRec(m, saveBtn)) {
            requestSave = true;
            return true;
        }
        if (CheckCollisionPointRec(m, listArea)) {
            swiping = true; didSwipe = false; downPos = m; lastTouchY = m.y;
        }
    }

    if (swiping && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float dy = m.y - lastTouchY; lastTouchY = m.y;
        if (std::hypot(m.x - downPos.x, m.y - downPos.y) > 10.0f) { didSwipe = true; scrollY -= dy; }
    }
    if (swiping && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        swiping = false;
        if (!didSwipe && CheckCollisionPointRec(m, listArea)) {
            for (int i = 0; i < (int)entries.size(); ++i) {
                float ry = listArea.y + i * 54.0f - scrollY;
                Rectangle loadBtn = { listArea.x + listArea.width - 178.0f, ry + 6.0f, 84.0f, 34.0f };
                Rectangle delBtn  = { listArea.x + listArea.width - 86.0f,  ry + 6.0f, 78.0f, 34.0f };
                if (CheckCollisionPointRec(m, loadBtn)) {
                    requestLoadName = entries[i].name;
                    Close();
                    return true;
                }
                if (CheckCollisionPointRec(m, delBtn)) {
                    DeleteProjectFile(entries[i].name);
                    RefreshList();
                    return true;
                }
            }
        }
    }

    scrollY = std::max(0.0f, std::min(scrollY, maxScroll));
    return true;
}

void ProjectManager::Draw(int sw, int sh) {
    if (!isOpen) return;
    const auto& th = TextRenderer::Theme();
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.58f));

    Rectangle box = GetModalBox(sw, sh);
    DrawRectangleRounded(box, 0.04f, 8, th.panelBg);
    DrawRectangleRoundedLines(box, 0.04f, 8, 2.0f, th.accent);

    std::string hdr = TextRenderer::Tr("SavedProjects");
    float hx = TextRenderer::isArabic ? (box.x + box.width - 62.0f - TextRenderer::Measure(hdr, 20.0f)) : (box.x + 18.0f);
    TextRenderer::Draw(hdr, hx, box.y + 16.0f, 20.0f, th.accent);

    Rectangle closeBtn = { box.x + box.width - 48.0f, box.y + 12.0f, 36.0f, 34.0f };
    DrawRectangleRounded(closeBtn, 0.22f, 6, {180, 48, 56, 255});
    TextRenderer::DrawCentered("X", closeBtn, 17.0f, WHITE);

    // خانة اسم المشروع + زر الحفظ
    Rectangle nameBox = { box.x + 18.0f, box.y + 62.0f, box.width - 186.0f, 40.0f };
    Rectangle saveBtn = { box.x + box.width - 158.0f, box.y + 62.0f, 140.0f, 40.0f };
    DrawRectangleRounded(nameBox, 0.2f, 6, th.buttonBg);
    DrawRectangleRoundedLines(nameBox, 0.2f, 6, 1.5f, th.accent);
    TextRenderer::Draw(saveNameInput, nameBox.x + 12.0f, nameBox.y + 11.0f, 17.0f, th.textMain);

    bool hS = CheckCollisionPointRec(GetMousePosition(), saveBtn);
    DrawRectangleRounded(saveBtn, 0.22f, 6, hS ? Color{44,190,102,255} : Color{30,158,82,255});
    TextRenderer::DrawCentered(TextRenderer::Tr("SaveProject"), saveBtn, 15.0f, WHITE);

    // قائمة المشاريع المحفوظة
    Rectangle listArea = { box.x + 18.0f, box.y + 116.0f, box.width - 36.0f, box.height - 134.0f };
    DrawRectangleRounded(listArea, 0.03f, 6, th.canvasBg);
    DrawRectangleRoundedLines(listArea, 0.03f, 6, 1.2f, th.panelBorder);

    if (entries.empty()) {
        TextRenderer::DrawCentered(TextRenderer::Tr("NoSavedProjects"), listArea, 16.0f, th.textMuted);
    } else {
        BeginScissorMode((int)listArea.x, (int)listArea.y, (int)listArea.width, (int)listArea.height);
        Vector2 m = GetMousePosition();
        for (int i = 0; i < (int)entries.size(); ++i) {
            float ry = listArea.y + i * 54.0f - scrollY;
            Rectangle row = { listArea.x + 6.0f, ry + 4.0f, listArea.width - 12.0f, 46.0f };
            DrawRectangleRounded(row, 0.16f, 6, th.buttonBg);
            DrawRectangleRoundedLines(row, 0.16f, 6, 1.0f, th.panelBorder);

            TextRenderer::Draw(entries[i].name, row.x + 12.0f, row.y + 7.0f, 16.0f, th.textMain);
            TextRenderer::Draw(TextFormat("C:%d  W:%d", entries[i].compCount, entries[i].wireCount), row.x + 12.0f, row.y + 27.0f, 12.0f, th.textMuted);

            Rectangle loadBtn = { listArea.x + listArea.width - 178.0f, ry + 6.0f, 84.0f, 34.0f };
            Rectangle delBtn  = { listArea.x + listArea.width - 86.0f,  ry + 6.0f, 78.0f, 34.0f };
            bool hL = CheckCollisionPointRec(m, listArea) && CheckCollisionPointRec(m, loadBtn);
            bool hD = CheckCollisionPointRec(m, listArea) && CheckCollisionPointRec(m, delBtn);

            DrawRectangleRounded(loadBtn, 0.22f, 6, hL ? Color{55,125,220,255} : Color{38,96,178,255});
            TextRenderer::DrawCentered(TextRenderer::Tr("LoadProject"), loadBtn, 14.5f, WHITE);

            DrawRectangleRounded(delBtn, 0.22f, 6, hD ? Color{215,60,68,255} : Color{165,44,52,255});
            TextRenderer::DrawCentered(TextRenderer::Tr("Delete"), delBtn, 14.0f, WHITE);
        }
        EndScissorMode();
    }

    if (statusTimer > 0.0f && !statusBanner.empty()) {
        Rectangle toast = { box.x + (box.width - 260.0f) * 0.5f, box.y + box.height - 44.0f, 260.0f, 34.0f };
        DrawRectangleRounded(toast, 0.3f, 6, {28, 155, 82, 245});
        TextRenderer::DrawCentered(statusBanner, toast, 14.5f, WHITE);
    }
}