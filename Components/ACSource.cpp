#include "ACSource.h"
#include "../Graphics/TextRenderer.h"
#include <cmath>
#include <sstream>

ACSource::ACSource(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = CleanSpiceValue(val);
    frequency = "60"; dcOffset = "0"; waveType = "SINE";
    type = "ACSource"; unit = "V";
    pins.push_back(Pin("Positive", {0,-40})); pins.push_back(Pin("Negative", {0,40}));
    UpdatePinsWorldPositions();
}

void ACSource::CycleWaveType() {
    if (waveType == "SINE") waveType = "SQUARE";
    else if (waveType == "SQUARE") waveType = "TRIANGLE";
    else if (waveType == "TRIANGLE") waveType = "SAWTOOTH";
    else waveType = "SINE";
}

void ACSource::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    DrawSmoothLine(pins[0].worldPosition, RotatePoint({0,-21}), 2.2f, th.compLead);
    DrawSmoothLine(RotatePoint({0,21}), pins[1].worldPosition, 2.2f, th.compLead);
    DrawCircleV(position, 21.0f, Fade(col, isSelected ? 0.16f : 0.06f));
    DrawCircleLinesV(position, 21.0f, col);

    Color wc = {75, 215, 255, 255};
    if (waveType == "SINE") {
        for (int i = -11; i < 11; ++i) {
            float x1 = (float)i, x2 = (float)(i + 1);
            DrawLineEx(RotatePoint({x1, -sinf(x1/11.0f*3.14159f)*8.5f}), RotatePoint({x2, -sinf(x2/11.0f*3.14159f)*8.5f}), 2.2f, wc);
        }
    } else if (waveType == "SQUARE") {
        DrawSmoothLine(RotatePoint({-11, 7}), RotatePoint({-11,-7}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({-11,-7}), RotatePoint({  0,-7}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({  0,-7}), RotatePoint({  0, 7}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({  0, 7}), RotatePoint({ 11, 7}), 2.2f, wc);
    } else if (waveType == "TRIANGLE") {
        DrawSmoothLine(RotatePoint({-12, 7}), RotatePoint({ -4,-8}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({ -4,-8}), RotatePoint({  4, 7}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({  4, 7}), RotatePoint({ 12,-8}), 2.2f, wc);
    } else {
        DrawSmoothLine(RotatePoint({-11, 7}), RotatePoint({  0,-8}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({  0,-8}), RotatePoint({  0, 7}), 2.2f, wc);
        DrawSmoothLine(RotatePoint({  0, 7}), RotatePoint({ 11,-8}), 2.2f, wc);
    }

    TextRenderer::Draw(id, position.x - 44, position.y - 10, 12.0f, th.accent);
    TextRenderer::Draw(waveType + " " + value + "V", position.x + 26, position.y - 14, 11.0f, {80,225,150,255});
    TextRenderer::Draw(frequency + "Hz", position.x + 26, position.y + 1, 11.0f, th.textMuted);
    DrawCircleV(pins[0].worldPosition, 4.0f, {235,80,80,255});
    DrawCircleV(pins[1].worldPosition, 4.0f, {85,155,245,255});
}

std::string ACSource::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    double amp  = ParseSpiceNumber(value); if (amp <= 0) amp = 12.0;
    double freq = ParseSpiceNumber(frequency); if (freq <= 0) freq = 60.0;
    double off  = ParseSpiceNumber(dcOffset);
    double T    = 1.0 / freq;
    double lo   = off - amp, hi = off + amp;

    std::ostringstream ss;
    ss << MakeSpiceId('V', id) << " " << pins[0].netNode << " " << pins[1].netNode << " ";
    if (waveType == "SQUARE") {
        ss << "PULSE(" << lo << " " << hi << " 0 10u 10u " << (T * 0.5) << " " << T << ")";
    } else if (waveType == "TRIANGLE") {
        ss << "PULSE(" << lo << " " << hi << " 0 " << (T * 0.5) << " " << (T * 0.5) << " 1u " << T << ")";
    } else if (waveType == "SAWTOOTH") {
        ss << "PULSE(" << lo << " " << hi << " 0 " << (T * 0.97) << " " << (T * 0.015) << " 1u " << T << ")";
    } else {
        ss << "SIN(" << off << " " << amp << " " << freq << ")";
    }
    return ss.str();
}