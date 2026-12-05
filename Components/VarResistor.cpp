#include "VarResistor.h"
#include "../Graphics/TextRenderer.h"
#include <sstream>

VarResistor::VarResistor(Vector2 pos, std::string cid, std::string val) {
    position = pos; id = cid; value = val; wiperPercent = 50.0f;
    type = "VarResistor"; unit = "Ohm";
    pins.push_back(Pin("Pin1", {-40, 0})); pins.push_back(Pin("Pin2", {40, 0}));
    UpdatePinsWorldPositions();
}
double VarResistor::GetEffectiveResistance() const {
    double r = ParseSpiceNumber(value); if (r <= 0.0) r = 1000.0;
    double eff = r * (wiperPercent / 100.0);
    return (eff < 1.0) ? 1.0 : eff;
}
void VarResistor::Draw() {
    const auto& th = TextRenderer::Theme(); Color col = isSelected ? th.accent : th.compStroke;
    Vector2 pts[9] = {RotatePoint({-40,0}),RotatePoint({-24,0}),RotatePoint({-20,-9}),RotatePoint({-12,9}),
                      RotatePoint({-4,-9}),RotatePoint({4,9}),RotatePoint({12,-9}),RotatePoint({20,9}),RotatePoint({24,0})};
    DrawSmoothLine(pts[0], pts[1], 2.2f, th.compLead);
    for (int i=1;i<8;++i) DrawSmoothLine(pts[i], pts[i+1], 2.5f, col);
    DrawSmoothLine(pts[8], pins[1].worldPosition, 2.2f, th.compLead);
    // سهم المقاومة المتغيرة القطري
    DrawSmoothLine(RotatePoint({-14, 15}), RotatePoint({16, -15}), 2.2f, ORANGE);
    DrawTriangle(RotatePoint({18,-17}), RotatePoint({10,-15}), RotatePoint({15,-10}), ORANGE);

    Vector2 ip = RotatePoint({-14,-28}), vp = RotatePoint({-24,14});
    TextRenderer::Draw(id, ip.x, ip.y, 12.0f, th.accent);
    TextRenderer::Draw(FormatUnit(GetEffectiveResistance(), "Ohm") + TextFormat(" (%d%%)", (int)wiperPercent), vp.x, vp.y, 11.0f, ORANGE);
    DrawCircleV(pins[0].worldPosition, 3.8f, th.pinColor); DrawCircleV(pins[1].worldPosition, 3.8f, th.pinColor);
}
std::string VarResistor::GetSpiceString() const {
    if (pins.size()<2 || pins[0].netNode<0 || pins[1].netNode<0) return "";
    std::ostringstream ss; ss << "R_" << id << " " << pins[0].netNode << " " << pins[1].netNode << " " << GetEffectiveResistance();
    return ss.str();
}