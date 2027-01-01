#pragma once
// Shared flat native UI. Scope every style change so RT64's inspector is unaffected.
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <algorithm>

namespace tooie::ui {
inline const ImVec4 background{0.035f, 0.039f, 0.043f, 1.f};
inline const ImVec4 panel{0.075f, 0.082f, 0.090f, 1.f};
inline const ImVec4 text{0.94f, 0.94f, 0.93f, 1.f};
inline const ImVec4 muted{0.60f, 0.62f, 0.64f, 1.f};
inline const ImVec4 accent{0.94f, 0.66f, 0.25f, 1.f};
inline const ImVec4 focus_fill{.24f,.25f,.26f,1.f};

inline float scale() { return std::max(1.f, ImGui::GetFontSize() / 16.f); }
inline float content_width() {
    return std::max(1.f, std::min(ImGui::GetContentRegionAvail().x, 960.f * scale()));
}

class ScopedStyle {
public:
    ScopedStyle() {
        ImGui::PushStyleColor(ImGuiCol_Text, text);
        ImGui::PushStyleColor(ImGuiCol_TextDisabled, muted);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, background);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, background);
        ImGui::PushStyleColor(ImGuiCol_PopupBg, panel);
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(.20f, .22f, .24f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBg, panel);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(.19f, .20f, .21f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(.26f, .23f, .17f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_Button, panel);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.24f, .21f, .16f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(.34f, .27f, .16f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(.24f, .21f, .16f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(.30f, .25f, .17f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(.34f, .27f, .16f, 1.f));
        ImGui::PushStyleColor(ImGuiCol_CheckMark, accent);
        ImGui::PushStyleColor(ImGuiCol_SliderGrab, accent);
        ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, accent);
        ImGui::PushStyleColor(ImGuiCol_NavHighlight, accent);
        ImGui::PushStyleColor(ImGuiCol_Separator, ImVec4(.20f, .22f, .24f, 1.f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.f * scale(), 18.f * scale()));
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10.f * scale(), 4.f * scale()));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.f * scale(), 6.f * scale()));
    }
    ~ScopedStyle() { ImGui::PopStyleVar(6); ImGui::PopStyleColor(20); }
    ScopedStyle(const ScopedStyle&) = delete;
    ScopedStyle& operator=(const ScopedStyle&) = delete;
};

// A parked pointer does not take the focus back from the keyboard or pad.
inline void focus_on_pointer_motion() {
    const auto& io = ImGui::GetIO();
    if ((io.MouseDelta.x != 0 || io.MouseDelta.y != 0 || ImGui::IsMouseClicked(0)) &&
        ImGui::IsItemHovered() && !ImGui::IsItemFocused()) {
        ImGui::SetFocusID(ImGui::GetItemID(), ImGui::GetCurrentWindow());
    }
}
inline void underline(ImVec2 lo, ImVec2 hi) {
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(lo.x + 5.f, hi.y - 4.f),
        ImVec2(hi.x - 5.f, hi.y - 2.f), ImGui::GetColorU32(accent));
}
inline void highlight_row(ImVec2 lo, ImVec2 hi) {
    ImGui::GetWindowDrawList()->AddRectFilled(lo, hi, ImGui::GetColorU32(focus_fill));
    underline(lo, hi);
}
// Keyboard/controller focus stays inside the control, including clipped children.
inline bool focus_button(const char* label, ImVec2 size = ImVec2(0,0)) {
    const bool focused = ImGui::GetCurrentContext()->NavId == ImGui::GetID(label);
    ImGui::PushStyleColor(ImGuiCol_NavHighlight, ImVec4(0,0,0,0));
    if (focused) {
        ImGui::PushStyleColor(ImGuiCol_Button, focus_fill);
        ImGui::PushStyleColor(ImGuiCol_Text, text);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.24f,.25f,.26f,1));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(.28f,.29f,.30f,1));
    }
    const bool pressed = ImGui::Button(label,size);
    if (ImGui::IsItemFocused()) underline(ImGui::GetItemRectMin(),ImGui::GetItemRectMax());
    ImGui::PopStyleColor(focused?5:1);
    return pressed;
}

// Always pair with ImGui::End(), including when this returns false.
inline bool begin_fullscreen(const char* id) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    return ImGui::Begin(id, nullptr, ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoScrollWithMouse);
}
}
