// Pregame UI in the existing RT64/ImGui frame. No second window or renderer.
#include "main/launcher_menu.hpp"
#include "texture_pack_menu.hpp"
#include "main/minimum_host.hpp"
#include "main/ui_style.hpp"
#include "imgui/imgui.h"
#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <utility>

namespace baseline::launcher {
namespace {
std::atomic<bool> visible{false};
std::atomic<bool> available{false};
std::atomic<bool> play{false};
std::atomic<bool> importing{false};
std::atomic<int> pending{-1};
std::function<ImportResult()> import_rom; // Main owner only; installed before threads.
std::function<void()> prepare_play;
std::mutex message_mutex;
std::string message;

}

void request(Action action) noexcept {
    if (!active() || ready_to_play() || importing.load(std::memory_order_acquire)) return;
    int expected = -1;
    pending.compare_exchange_strong(expected, int(action), std::memory_order_acq_rel);
}

void initialize(bool enabled, bool rom_available, std::function<ImportResult()> callback,
    std::function<void()> prepare) {
    import_rom = std::move(callback);
    prepare_play = std::move(prepare);
    available.store(rom_available, std::memory_order_release);
    play.store(!enabled, std::memory_order_release);
    importing.store(false, std::memory_order_release);
    pending.store(-1, std::memory_order_release);
    {
        std::lock_guard lock(message_mutex);
        message.clear();
    }
    visible.store(enabled, std::memory_order_release);
}

bool active() noexcept { return visible.load(std::memory_order_acquire); }
bool ready_to_play() noexcept { return play.load(std::memory_order_acquire); }
void game_started() noexcept { visible.store(false, std::memory_order_release); }

void tick() {
    if (!active() || ready_to_play()) return;
    const int action = pending.exchange(-1, std::memory_order_acq_rel);
    if (action == int(Action::Play)) {
        if (available.load(std::memory_order_acquire)) {
            try {
                if (prepare_play) prepare_play();
                play.store(true, std::memory_order_release);
            } catch (const std::exception& error) {
                std::lock_guard lock(message_mutex);
                // Pack problems are drawn from the current page, so fixing the
                // selection cannot leave an obsolete refusal on the launcher.
                auto packs_view = packs::view();
                message = packs_view.page && !packs_view.page->problem.empty() ? "" : error.what();
            }
        }
    } else if (action == int(Action::Import) && import_rom) {
        importing.store(true, std::memory_order_release);
        try {
            const auto result = import_rom();
            available.store(result.available, std::memory_order_release);
            std::lock_guard lock(message_mutex);
            message = result.message;
        } catch (const std::exception&) {
            std::lock_guard lock(message_mutex);
            message = "ROM import failed. Check player.log and try again.";
        }
        importing.store(false, std::memory_order_release);
    }
}

void draw(const host::Snapshot& snapshot) {
    static int last_draw_frame = -2;
    if (!active() || snapshot.menu) { last_draw_frame = -2; return; }
    const bool entering = last_draw_frame != ImGui::GetFrameCount() - 1;
    last_draw_frame = ImGui::GetFrameCount();
    tooie::ui::ScopedStyle style;
    // Full-bleed panels: navigation is a column of the window, not a card.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.f, 0.f));
    const bool content_visible = tooie::ui::begin_fullscreen("##launcher");
    if (content_visible) {
        const ImVec2 area = ImGui::GetContentRegionAvail();
        constexpr float footer_height = 36.f;
        const float body_height = std::max(1.f, area.y - footer_height);
        const float navigation_width = area.x * .30f;
        const bool has_rom = available.load(std::memory_order_acquire);
        const bool busy = importing.load(std::memory_order_acquire) || ready_to_play() || packs::view().busy;
        static int selected = 0; // Render-owner selection, never guest state.
        if (entering) selected = has_rom ? 0 : 1;
        const char* labels[] = {"Play", import_rom ? "Import ROM" : "Managed ROM", "Settings", "Mods", "Practice", "Quit"};
        const char* descriptions[] = {
            "Continue to the game.",
            "Choose your Banjo-Tooie (USA) ROM. Your imported copy stays in this profile.",
            "Adjust graphics, sound and controls. Changes are saved automatically.",
            "Import texture packs, choose which ones to use and set their priority before Play.",
            "Practice tools are not available in this menu yet.",
            "Close the application."
        };
        const bool enabled[] = {!busy && has_rom, !busy && bool(import_rom), !busy, !busy, false, true};
        ImGui::PushStyleColor(ImGuiCol_ChildBg, tooie::ui::panel);
        ImGui::BeginChild("Launcher navigation", ImVec2(navigation_width, body_height), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::SetCursorPos(ImVec2(24.f, 26.f));
        ImGui::SetWindowFontScale(1.6f);
        ImGui::TextUnformatted("MENU");
        ImGui::SetWindowFontScale(1.15f);
        // Six rows, centered vertically. The 640x480 layout still has room
        // above for MENU and below for Quit, without a scroll container.
        const float row_height = std::min(48.f, (body_height - 112.f) / 6.f);
        const float rows_top = std::max(80.f, (body_height - row_height * 6.f) * .5f);
        ImGui::SetCursorPos(ImVec2(0.f, rows_top));
        for (int row = 0; row < 6; ++row) {
            ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(0,0,0,0));
            ImGui::PushStyleColor(ImGuiCol_HeaderActive, ImVec4(0,0,0,0));
            ImGui::PushStyleColor(ImGuiCol_NavHighlight, ImVec4(0,0,0,0));
            ImGui::BeginDisabled(!enabled[row]);
            ImGui::PushID(row);
            if (entering && row == selected && enabled[row]) {
                ImGui::SetWindowFocus();
                ImGui::SetKeyboardFocusHere();
            }
            const bool pressed = ImGui::Selectable("##action", false, 0,
                ImVec2(navigation_width, row_height));
            tooie::ui::focus_on_pointer_motion();
            if (ImGui::IsItemFocused() && enabled[row]) selected = row;
            if (row == (has_rom ? 0 : 1)) ImGui::SetItemDefaultFocus();
            const auto start = ImGui::GetItemRectMin();
            const auto end = ImGui::GetItemRectMax();
            if (ImGui::IsItemFocused() && enabled[row]) tooie::ui::highlight_row(start,end);
            const ImVec4 label_color = !enabled[row] ? tooie::ui::muted : tooie::ui::text;
            ImGui::GetWindowDrawList()->AddText(
                ImVec2(start.x + 24.f, start.y + (row_height - ImGui::GetFontSize()) * .5f),
                ImGui::GetColorU32(label_color), labels[row]);
            ImGui::PopID();
            ImGui::EndDisabled();
            ImGui::PopStyleColor(3);
            if (pressed) {
                selected = row;
                if (row == 0) request(Action::Play);
                else if (row == 1) request(Action::Import);
                else if (row == 2 || row == 3) {
                    packs::open_tab = row == 3;
                    host::request_open();
                }
                else if (row == 5) host::request_quit();
            }
        }
        ImGui::SetWindowFontScale(1.f);
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImGui::SameLine(0.f, 0.f);
        ImGui::BeginChild("Launcher context", ImVec2(0.f, body_height), false);
        const float inset = area.x >= 800.f ? 44.f : 28.f;
        ImGui::SetCursorPos(ImVec2(inset, rows_top));
        ImGui::SetWindowFontScale(1.45f);
        ImGui::TextUnformatted(labels[selected]);
        ImGui::SetWindowFontScale(1.f);
        ImGui::SetCursorPos(ImVec2(inset, rows_top + 52.f));
        ImGui::PushTextWrapPos(ImGui::GetWindowWidth() - inset);
        ImGui::TextUnformatted(descriptions[selected]);
        ImGui::SetCursorPosX(inset);
        ImGui::Dummy(ImVec2(0.f, 24.f));
        ImGui::SetCursorPosX(inset);
        const char* ready_text = import_rom ? "ROM ready" : "ROM ready via RecompLauncher";
        ImGui::TextDisabled(has_rom ? ready_text : "No ROM imported");
        if (busy) {
            ImGui::SetCursorPosX(inset);
            ImGui::TextWrapped(ready_to_play() ? "Starting..." : "Importing...");
        }
        std::string notice;
        {
            std::lock_guard lock(message_mutex);
            notice = message;
        }
        if (!notice.empty()) {
            ImGui::SetCursorPosX(inset);
            ImGui::Dummy(ImVec2(0.f, 16.f));
            ImGui::SetCursorPosX(inset);
            ImGui::TextUnformatted(notice.c_str());
        }
        const auto page = packs::view().page;
        if (page && (!page->problem.empty() || !page->notices.empty())) {
            ImGui::SetCursorPosX(inset);
            ImGui::PushStyleColor(ImGuiCol_Text, tooie::ui::accent);
            const auto& issue = page->problem.empty() ? page->notices.front() : page->problem;
            ImGui::TextWrapped("Mods - %s", issue.c_str());
            ImGui::PopStyleColor();
        }
        if (!snapshot.notice.empty()) {
            ImGui::SetCursorPosX(inset);
            ImGui::PushStyleColor(ImGuiCol_Text, tooie::ui::accent);
            ImGui::TextUnformatted(snapshot.notice.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        // One compact fixed footer; no navigation content competes for it.
        ImGui::SetCursorPos(ImVec2(24.f, body_height + 9.f));
        ImGui::TextDisabled("Arrows / D-pad: navigate     Enter / A: select");
    }
    ImGui::End();
    ImGui::PopStyleVar(2);
}
}
