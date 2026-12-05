#pragma once
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include "raylib.h"

struct Pin {
    std::string name; Vector2 localPosition; Vector2 worldPosition; int netNode; bool isConnected;
    Pin(std::string n, Vector2 lp) : name(n), localPosition(lp), worldPosition({0,0}), netNode(-1), isConnected(false) {}
};

class Component {
protected:
    std::string id; Vector2 position; float rotation = 0.0f; bool isSelected = false; std::vector<Pin> pins;
public:
    std::string type, value, unit, editBuffer;
    bool isEditingValue = false, isBurned = false, showSimulationData = false;
    Rectangle valueBox = {0,0,0,0};
    double voltage = 0.0, current = 0.0, power = 0.0;

    Component() = default; virtual ~Component() = default;
    virtual std::string GetSpiceString() const = 0;
    virtual void Draw() = 0;
    virtual void DrawSimulationData();
    virtual void UpdateValueInput(Vector2 mouseWorldPos);
    virtual void ResetSimulationState() { isBurned = false; voltage = current = power = 0.0; }

    std::string GetId() const { return id; }
    std::string GetType() const { return type; }
    std::string GetValue() const { return value; }
    Vector2 GetPosition() const { return position; }
    float GetRotation() const { return rotation; }
    bool GetIsSelected() const { return isSelected; }
    std::vector<Pin>& GetPins() { return pins; }
    const std::vector<Pin>& GetPins() const { return pins; }
    void SetIsSelected(bool s) { isSelected = s; }
    void SetPosition(Vector2 p) { position = p; UpdatePinsWorldPositions(); }
    void SetRotation(float deg) { rotation = std::fmod(deg, 360.0f); if (rotation < 0) rotation += 360.0f; UpdatePinsWorldPositions(); }
    virtual void Rotate() { SetRotation(rotation + 90.0f); }

    void UpdatePinsWorldPositions() {
        float rad = rotation * 3.14159265f / 180.0f, c = cosf(rad), s = sinf(rad);
        for (auto& p : pins) p.worldPosition = { position.x + p.localPosition.x*c - p.localPosition.y*s, position.y + p.localPosition.x*s + p.localPosition.y*c };
    }
    Vector2 RotatePoint(Vector2 lp) const {
        float rad = rotation * 3.14159265f / 180.0f, c = cosf(rad), s = sinf(rad);
        return { position.x + lp.x*c - lp.y*s, position.y + lp.x*s + lp.y*c };
    }
    void DrawSmoothLine(Vector2 a, Vector2 b, float t, Color col) const {
        DrawLineEx(a, b, t, col); DrawCircleV(a, t*0.48f, col); DrawCircleV(b, t*0.48f, col);
    }
    void DrawRotatedArc(Vector2 lc, float r, float sd, float ed, float t, Color col, int segs = 12) const {
        float st = (ed - sd) / (float)segs;
        for (int i = 0; i < segs; ++i) {
            float a1 = (sd + i*st)*3.14159265f/180.0f, a2 = (sd + (i+1)*st)*3.14159265f/180.0f;
            DrawLineEx(RotatePoint({lc.x+cosf(a1)*r, lc.y+sinf(a1)*r}), RotatePoint({lc.x+cosf(a2)*r, lc.y+sinf(a2)*r}), t, col);
        }
    }
    static double ParseSpiceNumber(const std::string& raw) {
        if (raw.empty()) return 0.0;
        try {
            size_t idx = 0; double v = std::stod(raw, &idx); std::string low;
            for (char c : raw.substr(idx)) if (!std::isspace((unsigned char)c)) low += (char)std::tolower((unsigned char)c);
            if (low.rfind("meg", 0) == 0) return v * 1e6;
            if (!low.empty()) {
                if (low[0]=='g') return v*1e9; if (low[0]=='k') return v*1e3; if (low[0]=='m') return v*1e-3;
                if (low[0]=='u') return v*1e-6; if (low[0]=='n') return v*1e-9; if (low[0]=='p') return v*1e-12;
            }
            return v;
        } catch (...) { return 0.0; }
    }
    static std::string CleanSpiceValue(const std::string& raw) {
        std::string s; for (char c : raw) if (!std::isspace((unsigned char)c)) s += c;
        if (s.empty()) return "1";
        while (s.size() > 1 && (s.back()=='V'||s.back()=='v'||s.back()=='A'||s.back()=='a')) s.pop_back();
        return s;
    }
    static std::string MakeSpiceId(char pfx, const std::string& cid) {
        return (!cid.empty() && std::toupper((unsigned char)cid[0]) == std::toupper((unsigned char)pfx)) ? cid : (std::string(1, pfx) + cid);
    }
    static std::string FormatUnit(double val, const std::string& u) {
        double a = std::abs(val); char b[64];
        if (a < 1e-12) std::snprintf(b,64,"0.00 %s",u.c_str());
        else if (a>=1e6) std::snprintf(b,64,"%.2f M%s",val/1e6,u.c_str());
        else if (a>=1e3) std::snprintf(b,64,"%.2f k%s",val/1e3,u.c_str());
        else if (a>=1.0) std::snprintf(b,64,"%.2f %s",val,u.c_str());
        else if (a>=1e-3) std::snprintf(b,64,"%.2f m%s",val*1e3,u.c_str());
        else if (a>=1e-6) std::snprintf(b,64,"%.2f u%s",val*1e6,u.c_str());
        else std::snprintf(b,64,"%.2f n%s",val*1e9,u.c_str());
        return b;
    }
};