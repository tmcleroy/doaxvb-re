#include "overlay_imgui_panel.h"

#include "imgui.h"

#include <algorithm>
#include <cstring>

namespace {

/* The panel's text is sized for the target's height, as the game's own is:
   ImGui's 13-pixel font at kReferenceHeight lines. The font is built at that
   size once, so it stays sharp. */
constexpr float kReferenceHeight = 600.0f;
constexpr float kFontPixels = 13.0f;
constexpr float kMargin = 12.0f;
float panel_scale = 1.0f;

}  // namespace

void recomp_overlay_imgui_style(float target_height)
{
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    panel_scale = target_height > kReferenceHeight ? target_height / kReferenceHeight : 1.0f;
    ImFontConfig font{};
    font.SizePixels = kFontPixels * panel_scale;
    io.Fonts->AddFontDefault(&font);
    ImGui::StyleColorsDark();
    ImGuiStyle &style = ImGui::GetStyle();
    style.WindowRounding = 6.0f;
    style.WindowBorderSize = 0.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.02f, 0.06f, 0.10f, 0.62f);
    style.ScaleAllSizes(panel_scale);
}

/* Thin lines over the picture: the window may be wider or taller than the
   picture (set by the presenter), and letterbox bars narrow it further. */
static void draw_grid(const RecompOverlayText &text, float width, float height)
{
    float x0 = 0.0f, y0 = 0.0f, w = width, h = height;
    const auto fit = [&](float aspect) {
        if (!(aspect > 0.0f)) return;
        if (w / h > aspect) {
            const float inner = h * aspect;
            x0 += (w - inner) * 0.5f;
            w = inner;
        } else {
            const float inner = w / aspect;
            y0 += (h - inner) * 0.5f;
            h = inner;
        }
    };
    fit(text.picture);
    fit(text.bars);
    ImDrawList *draw = ImGui::GetBackgroundDrawList();
    const ImU32 colour = IM_COL32(255, 255, 255, 110);
    const float thickness = (std::max)(1.0f, panel_scale);
    const auto line = [&](float ax, float ay, float bx, float by) {
        draw->AddLine(ImVec2(x0 + ax * w, y0 + ay * h), ImVec2(x0 + bx * w, y0 + by * h), colour, thickness);
    };
    if (text.grid == 3u) {
        line(0.47f, 0.5f, 0.53f, 0.5f);
        line(0.5f, 0.5f - 0.03f * w / h, 0.5f, 0.5f + 0.03f * w / h);
        return;
    }
    const float a = text.grid == 2u ? 0.382f : 1.0f / 3.0f;
    for (float t : {a, 1.0f - a}) {
        line(t, 0.0f, t, 1.0f);
        line(0.0f, t, 1.0f, t);
    }
}

/* A line "Label: value" shows its label muted (gold on the chosen row,
   which starts with '>') and its value bright and heavier: the font has no
   bold, so the value is drawn twice, a pixel apart. */
static void draw_line(const char *line, float scale)
{
    const char *colon = std::strstr(line, ": ");
    if (colon == nullptr) {
        ImGui::TextUnformatted(line);
        return;
    }
    const bool chosen = line[0] == '>';
    const ImVec4 label = chosen ? ImVec4(1.0f, 0.86f, 0.35f, 1.0f) : ImVec4(0.62f, 0.72f, 0.82f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, label);
    ImGui::TextUnformatted(line, colon + 1);
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f, ImGui::CalcTextSize(" ").x);
    const char *value = colon + 2;
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddText(ImVec2(at.x + std::max(1.0f, 0.75f * scale), at.y),
        IM_COL32(255, 255, 255, 255), value);
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    ImGui::TextUnformatted(value);
    ImGui::PopStyleColor();
}

void recomp_overlay_imgui_build(const RecompOverlayText &text, const RecompOverlayQuad *screen,
    uint32_t screen_count, float width, float height)
{
    if (text.grid != 0u) draw_grid(text, width, height);
    const float scale = panel_scale;
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

    // The screen's 640 x 480 space fits the window, centered, as the presenters letterbox the game.
    const float sy = width * 480.0f < height * 640.0f ? width / 640.0f : height / 480.0f;
    const float left = (width - 640.0f * sy) * 0.5f, top = (height - 480.0f * sy) * 0.5f;
    ImDrawList *list = ImGui::GetBackgroundDrawList();
    for (uint32_t i = 0u; i < screen_count; ++i) {
        const RecompOverlayQuad &q = screen[i];
        const ImU32 color = IM_COL32((q.argb >> 16) & 0xffu, (q.argb >> 8) & 0xffu, q.argb & 0xffu, q.argb >> 24);
        list->AddRectFilled(ImVec2(left + q.x * sy, top + q.y * sy),
            ImVec2(left + (q.x + q.width) * sy, top + (q.y + q.height) * sy), color);
    }
    if (text.title[0] != '\0' || text.count != 0u) {
        ImGui::SetNextWindowPos(ImVec2(kMargin * scale, kMargin * scale));
        ImGui::Begin("recomp-overlay-panel", nullptr, flags);
        if (text.title[0] != '\0') {
            ImGui::TextColored(ImVec4(1.0f, 0.86f, 0.35f, 1.0f), "%s", text.title);
        }
        for (unsigned i = 0u; i < text.count; ++i) draw_line(text.line[i], scale);
        ImGui::End();
    }
    if (text.hint[0] != '\0') {
        ImGui::SetNextWindowPos(ImVec2(width * 0.5f, height - kMargin * scale), 0, ImVec2(0.5f, 1.0f));
        ImGui::Begin("recomp-overlay-hint", nullptr, flags);
        /* Each line of the hint is centred on its own. */
        const char *line = text.hint;
        while (*line != '\0') {
            const char *end = line;
            while (*end != '\0' && *end != '\n') ++end;
            const float line_width = ImGui::CalcTextSize(line, end).x;
            const float room = ImGui::GetContentRegionAvail().x;
            if (room > line_width) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (room - line_width) * 0.5f);
            ImGui::TextUnformatted(line, end);
            line = *end == '\n' ? end + 1 : end;
        }
        ImGui::End();
    }
}
