// Bathos - the splash: the logo's well of circles drawn large (each ring a step deeper, grey at the rim, the Atelier
// blue at the bottom), the name, the version, the credits and what's loading. Solid colours only (Atelier greys +
// the Atelier blue), drawn with ImGui's draw list so it's sharp at any size.
#include "splash.h"

#include <imgui.h>

#include <cfloat>

#ifndef BATHOS_VERSION
#define BATHOS_VERSION "1.1.0"
#endif

namespace Splash {

static ImFont *titleFont = nullptr, *smallFont = nullptr;

void setFonts(ImFont* title, ImFont* small) { titleFont = title; smallFont = small; }

static const ImU32 BG = IM_COL32(0x1a, 0x1a, 0x1a, 255), LINE = IM_COL32(0x33, 0x33, 0x33, 255),
                   TEXT = IM_COL32(0xd6, 0xd6, 0xd6, 255), DIM = IM_COL32(0x9a, 0x9a, 0x9a, 255),
                   BLUE = IM_COL32(0x00, 0x7b, 0xb7, 255);

static void text(ImDrawList* dl, ImFont* f, float size, ImVec2 p, ImU32 col, const char* s) {
    if (!f) f = ImGui::GetFont();
    dl->AddText(f, size, p, col, s);
}
static float textWidth(ImFont* f, float size, const char* s) {
    if (!f) f = ImGui::GetFont();
    return f->CalcTextSizeA(size, FLT_MAX, 0, s).x;
}

// the logo: six circles, each smaller and sunk lower than the last, from the grey rim down to the blue floor
static void well(ImDrawList* dl, ImVec2 c, float r) {
    static const ImU32 rings[] = {IM_COL32(0x3a, 0x3a, 0x3a, 255), IM_COL32(0x1c, 0x30, 0x40, 255),
                                  IM_COL32(0x0a, 0x3e, 0x5c, 255), IM_COL32(0x02, 0x55, 0x80, 255),
                                  IM_COL32(0x00, 0x68, 0x9c, 255), BLUE};
    for (int i = 0; i < 6; ++i) {
        const float k = 1.0f - i * 0.15f;                       // 1, .85, .70 ... .25 of the radius
        const float drop = r * (1.0f - k) * 0.55f;              // sunk towards the bottom edge
        dl->AddCircleFilled(ImVec2(c.x, c.y + drop), r * k, rings[i], 96);
    }
}

void draw(ImDrawList* dl, float x, float y, const char* status, float progress) {
    const ImVec2 o(x, y), end(x + W, y + H);
    dl->PushClipRect(o, end, true);
    dl->AddRectFilled(o, end, BG);

    // the art: the well large, bleeding off the right edge
    well(dl, ImVec2(x + 525, y + 180), 165);

    // the name: "Bath" in the text colour, "os" in blue
    const float ts = 50, tx = x + 40, ty = y + 92;
    text(dl, titleFont, ts, ImVec2(tx, ty), TEXT, "Bath");
    text(dl, titleFont, ts, ImVec2(tx + textWidth(titleFont, ts, "Bath"), ty), BLUE, "os");
    text(dl, nullptr, 16, ImVec2(tx + 2, ty + 62), DIM, "Version " BATHOS_VERSION);
    text(dl, nullptr, 16, ImVec2(tx + 2, ty + 84), DIM, "Depth maps by Cursed Entertainment");

    // the credits, small, like the names on a splash
    const float cs = 13, cy = y + 306;
    text(dl, smallFont, cs, ImVec2(tx, cy), DIM, "Models: Depth Anything V2, YuNet, MediaPipe Face Mesh. Edges: the guided filter.");
    text(dl, smallFont, cs, ImVec2(tx, cy + 17), DIM, "Built with Dear ImGui, SDL2, stb and ONNX Runtime.");
    text(dl, smallFont, cs, ImVec2(tx, cy + 34), DIM, "Farica\xe2\x98\x86Kimora \xc2\xa9 Cursed Entertainment");

    // what's loading, and how far along
    if (status) text(dl, nullptr, 16, ImVec2(tx, y + 368), TEXT, status);
    if (progress >= 0) {
        const float p = progress > 1 ? 1 : progress;
        dl->AddRectFilled(ImVec2(x, end.y - 3), end, LINE);
        dl->AddRectFilled(ImVec2(x, end.y - 3), ImVec2(x + W * p, end.y), BLUE);
    }
    dl->AddRect(o, end, LINE);
    dl->PopClipRect();
}

}  // namespace Splash
