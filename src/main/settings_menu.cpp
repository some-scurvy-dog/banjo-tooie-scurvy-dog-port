// Settings menu widget tree. Everything here draws from one immutable host
// Snapshot and only queues the host's typed Requests; the SDL owner applies and
// persists them. Nothing here reads game state or writes settings directly.
#include "main/settings_menu.hpp"
#include "texture_pack_menu.hpp"
#include "main/ui_style.hpp"
#include "../../include/first_person_aim_abi.h"
#include "main/frontend_render.hpp"
#include "minimum_host.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <algorithm>
#include <initializer_list>
#include <string>
#include <utility>
#include <cstring>
#include <cstdio>
#include <vector>
#include <cctype>

namespace baseline::host {
namespace {
using tooie::input::Action;
using tooie::input::Binding;
using tooie::input::BindingLayer;
using tooie::input::ControllerType;
using tooie::input::Device;

ImGuiID capture_return_id = 0;
float capture_scroll = 0;
bool restore_capture_focus = false;
bool open_binding_editor = false;
bool binding_editor_captured = false;
Request binding_edit_request;
std::string binding_edit_title;
bool focus_first_option = false;
float menu_scale = 1.f;
// Resolve the current window's inherited font scale before assigning a pixel
// size. Children and popups must not multiply the root's scale a second time.
void text_size(float pixels) {
    ImGui::SetWindowFontScale(1.f);
    ImGui::SetWindowFontScale(pixels / ImGui::GetFontSize());
}

void preference(Preference key, int value) {
    Request request;
    request.kind = RequestKind::Preference;
    request.preference = key;
    request.value = value;
    enqueue(std::move(request));
}

// A controller-scoped request carrying the controller shown when it was queued.
Request controller_request(RequestKind kind, SDL_JoystickID shown_controller) {
    Request request;
    request.kind = kind;
    request.controller = shown_controller;
    return request;
}

// Selects a controller by instance; -1 selects automatic choice.
void choose_controller(int instance) {
    Request request;
    request.kind = RequestKind::Controller;
    request.value = instance;
    enqueue(std::move(request));
}

// Narrow windows shrink this tab's controls so its widest label stays visible
// beside them; wider windows keep ImGui's default width. Pair with PopItemWidth.
void push_label_room(std::initializer_list<const char*> labels) {
    float label = 0;
    for (const char* text : labels) {
        label = std::max(label, ImGui::CalcTextSize(text).x);
    }
    const float room = ImGui::GetContentRegionAvail().x - label - ImGui::GetStyle().ItemInnerSpacing.x;
    ImGui::PushItemWidth(std::max(1.f, std::min(ImGui::CalcItemWidth(), room)));
}

std::string detail_text, detail_title, detail_value, detail_compact;
ImGuiID last_option_id = 0;
ImGuiID selected_row = 0;
void help(const char* text) {
    if (last_option_id == selected_row) {
        detail_text=text;
        std::string first=text;
        const auto end=first.find('.');
        if(end!=std::string::npos) first.resize(end+1);
        detail_compact=detail_title+(detail_value.empty()?"":": "+detail_value)+"\n"+first;
    }
}
void note(const char* text) { help(text); }

// Leave room even on the first frame of a long list. ImGui computes scroll
// limits from the preceding frame, which may have been a shorter page.
float options_width() {
    return std::max(1.f, ImGui::GetWindowSize().x - ImGui::GetCursorPosX() - ImGui::GetStyle().ScrollbarSize);
}

// One consistent game-menu row: action on the left, value on the right.
// The full row is the keyboard/controller/mouse target, never a label appended
// to a default ImGui control. Values may open compact editors.
bool option_row(const char* label, const std::string& value, bool show_current = true) {
    ImGui::PushID(label);
    const ImGuiID id = ImGui::GetID("##option");
    last_option_id = id;
    const bool disabled = (ImGui::GetCurrentContext()->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
    const bool restoring = restore_capture_focus && id == capture_return_id;
    if (focus_first_option && !disabled) {
        ImGui::SetWindowFocus();
        ImGui::SetKeyboardFocusHere();
        focus_first_option = false;
        selected_row = id;
    }
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_NavHighlight, ImVec4(0,0,0,0));
    const bool pressed = ImGui::Button("##option", ImVec2(options_width(), 48.f*menu_scale));
    ImGui::PopStyleColor(4);
    if (restoring && !disabled) {
        ImGui::SetWindowFocus();
        ImGui::SetFocusID(id,ImGui::GetCurrentWindow());
        ImGui::ScrollToItem(ImGuiScrollFlags_KeepVisibleEdgeY);
        restore_capture_focus = false;
    } else {
        tooie::ui::focus_on_pointer_motion();
    }
    if (ImGui::IsItemFocused() && !disabled) selected_row = id;
    const bool selected = selected_row == id;
    if(selected) {
        detail_title = label;
        detail_value = show_current ? value : "";
        detail_text="Select to continue.";
        detail_compact=detail_title+"\n"+detail_text;
    }
    const ImVec2 lo = ImGui::GetItemRectMin(), hi = ImGui::GetItemRectMax();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    if (ImGui::IsItemFocused() && !disabled) tooie::ui::highlight_row(lo,hi);
    const ImU32 color = ImGui::GetColorU32(tooie::ui::text);
    const float middle = lo.x + (hi.x-lo.x)*.53f;
    const float y = lo.y + (hi.y-lo.y-ImGui::GetFontSize())*.5f;
    draw->PushClipRect(ImVec2(lo.x+22.f*menu_scale,lo.y),ImVec2(middle-8.f*menu_scale,hi.y),true);
    const float available = middle - lo.x - 30.f*menu_scale;
    const float label_width = ImGui::CalcTextSize(label).x;
    const float label_size = label_width > available ?
        std::max(16.f*menu_scale, ImGui::GetFontSize()*available/label_width) : ImGui::GetFontSize();
    draw->AddText(ImGui::GetFont(),label_size,ImVec2(lo.x+22.f*menu_scale,lo.y+(hi.y-lo.y-label_size)*.5f),color,label);
    draw->PopClipRect();
    draw->PushClipRect(ImVec2(middle,lo.y),ImVec2(hi.x-10.f*menu_scale,hi.y),true);
    draw->AddText(ImGui::GetFont(),ImGui::GetFontSize(),ImVec2(std::max(middle,hi.x-12.f*menu_scale-ImGui::CalcTextSize(value.c_str()).x),y),color,value.c_str());
    draw->PopClipRect();
    ImGui::LogText("%s: %s\n", label, value.c_str());
    draw->AddLine(ImVec2(lo.x,hi.y),hi,IM_COL32(112,112,112,255));
    ImGui::PopID();
    return pressed;
}

// A navigation arrow or file extension belongs on the row only.
bool action_row(const char* label, const std::string& hint = ">") {
    return option_row(label, hint, false);
}

// Row owns horizontal navigation; the compact mouse targets are not extra
// controller stops. Cancel only ImGui's corresponding lateral move request.
int horizontal_step() {
    if(!ImGui::IsItemFocused() || (ImGui::GetCurrentContext()->CurrentItemFlags & ImGuiItemFlags_Disabled)) return 0;
    const bool left=ImGui::IsKeyPressed(ImGuiKey_LeftArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadLeft);
    const bool right=ImGui::IsKeyPressed(ImGuiKey_RightArrow) || ImGui::IsKeyPressed(ImGuiKey_GamepadDpadRight);
    if(left || right) ImGui::NavMoveRequestCancel();
    return left==right?0:(right?1:-1);
}

void value_text(ImVec2 lo,ImVec2 hi,const char* value,float right_space) {
    ImDrawList* draw=ImGui::GetWindowDrawList();
    const float x=lo.x+(hi.x-lo.x)*.53f;
    const float width=std::max(1.f,hi.x-right_space-x);
    const float natural_width=ImGui::CalcTextSize(value).x;
    const float size=natural_width>width ? std::max(16.f*menu_scale,ImGui::GetFontSize()*width/natural_width) :
        ImGui::GetFontSize();
    draw->PushClipRect(ImVec2(x,lo.y),ImVec2(hi.x-right_space,hi.y),true);
    draw->AddText(ImGui::GetFont(),size,ImVec2(x,lo.y+(hi.y-lo.y-size)*.5f),
        ImGui::GetColorU32(tooie::ui::text),value);
    draw->PopClipRect();
}

int cycle_row(const char* label,const char* value) {
    ImGui::SetNextItemAllowOverlap();
    const bool activated=option_row(label,"");
    int delta=horizontal_step();
    if(activated && !delta) delta=1;
    const ImGuiID row=last_option_id;
    const ImVec2 lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax(),next=ImGui::GetCursorPos();
    const float size=28.f*menu_scale,gap=8.f*menu_scale;
    value_text(lo,hi,value,2*size+gap+16.f*menu_scale);
    ImGui::PushID(label);
    ImGui::PushItemFlag(ImGuiItemFlags_NoNav,true);
    for(int direction=0;direction<2;++direction) {
        const float x=hi.x-12.f*menu_scale-(2-direction)*size-(1-direction)*gap;
        ImGui::SetCursorScreenPos(ImVec2(x,lo.y+(hi.y-lo.y-size)*.5f));
        ImGui::PushID(direction);
        const bool click=ImGui::InvisibleButton("##chevron",ImVec2(size,size));
        const bool bright=ImGui::IsItemHovered() || selected_row==row;
        const ImVec2 a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
        ImDrawList* draw=ImGui::GetWindowDrawList();
        const ImU32 color=ImGui::GetColorU32(bright?ImVec4(.95f,.95f,.95f,1):ImVec4(.79f,.79f,.79f,1));
        draw->AddRect(a,b,ImGui::GetColorU32(bright?ImVec4(.95f,.95f,.95f,1):ImVec4(.43f,.44f,.45f,1)),2.f);
        const float center=(a.x+b.x)*.5f, y=(a.y+b.y)*.5f, sign=direction?1.f:-1.f;
        draw->AddLine(ImVec2(center-sign*3.f*menu_scale,y-6.f*menu_scale),ImVec2(center+sign*3.f*menu_scale,y),color,2.f);
        draw->AddLine(ImVec2(center+sign*3.f*menu_scale,y),ImVec2(center-sign*3.f*menu_scale,y+6.f*menu_scale),color,2.f);
        if(click) {delta=direction?1:-1;selected_row=row;}
        ImGui::PopID();
    }
    ImGui::PopItemFlag();
    ImGui::PopID();
    ImGui::SetCursorPos(next);
    last_option_id=row;
    if(selected_row==row) {
        detail_value=value; detail_text="Use left or right to choose an option. Changes apply immediately.";
        detail_compact=detail_title+": "+value+"\nUse left or right to change.";
    }
    ImGui::LogText("%s: %s\n",label,value);
    return delta;
}

bool choice(const char* label,int* value,const char* options) {
    std::vector<const char*> items;
    for(const char* p=options;*p;p+=std::strlen(p)+1) items.push_back(p);
    if(items.empty()) return false;
    const int index=std::clamp(*value,0,int(items.size())-1);
    const int delta=cycle_row(label,items[index]);
    if(!delta) return false;
    *value=(index+delta+int(items.size()))%int(items.size());
    return true;
}

bool toggle_row(const char* label,bool* value) {
    const bool activated=option_row(label,"");
    const int delta=horizontal_step();
    const bool next=delta?delta>0:(activated?!*value:*value);
    const bool changed=next!=*value;
    *value=next;
    const ImVec2 hi=ImGui::GetItemRectMax(),lo=ImGui::GetItemRectMin();
    const float size=27.f*menu_scale;
    const ImVec2 a(hi.x-22.f*menu_scale-size,lo.y+(hi.y-lo.y-size)*.5f),b(a.x+size,a.y+size);
    ImDrawList* draw=ImGui::GetWindowDrawList();
    draw->AddRectFilled(a,b,ImGui::GetColorU32(ImVec4(.02f,.02f,.02f,1.f)));
    draw->AddRect(a,b,ImGui::GetColorU32(tooie::ui::text),0,0,1.5f);
    if(*value) draw->AddRectFilled(ImVec2(a.x+6.f*menu_scale,a.y+6.f*menu_scale),ImVec2(b.x-6.f*menu_scale,b.y-6.f*menu_scale),ImGui::GetColorU32(tooie::ui::text));
    if(selected_row==last_option_id) {
        detail_value=*value?"On":"Off"; detail_text="Select to toggle, or use right for On and left for Off.";
        detail_compact=detail_title+": "+detail_value+"\nSelect to toggle. Right turns on; left turns off.";
    }
    return changed;
}

bool number_row(const char* label,int* value,int minimum,int maximum,const char* format) {
    ImGui::SetNextItemAllowOverlap();
    option_row(label,"");
    const int delta=horizontal_step();
    const int original=*value;
    *value=std::clamp(*value+delta,minimum,maximum);
    const ImGuiID row=last_option_id;
    const ImVec2 lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax(),next=ImGui::GetCursorPos();
    const bool resolution=std::strcmp(label,"Resolution scale")==0;
    const float width=hi.x-lo.x,end=hi.x-86.f*menu_scale;
    const float base_start=lo.x+width*.57f;
    const float start=resolution ? end-(end-base_start)*1.1f : base_start;
    const float slider_scale=menu_scale*(resolution?1.1f:1.f);
    ImGui::PushID(label);
    ImGui::PushItemFlag(ImGuiItemFlags_NoNav,true);
    ImGui::SetCursorScreenPos(ImVec2(start,lo.y+5.f*menu_scale));
    ImGui::InvisibleButton("##track",ImVec2(std::max(1.f,end-start),hi.y-lo.y-10.f*menu_scale));
    if(ImGui::IsItemActive() && ImGui::IsMouseDown(0)) {
        const float fraction=std::clamp((ImGui::GetIO().MousePos.x-start)/std::max(1.f,end-start),0.f,1.f);
        *value=minimum+int(fraction*float(maximum-minimum)+.5f);
        selected_row=row;
    }
    ImGui::PopItemFlag(); ImGui::PopID();
    const float y=lo.y+(resolution?18.f:24.f)*menu_scale;
    ImDrawList* draw=ImGui::GetWindowDrawList();
    draw->AddLine(ImVec2(start,y),ImVec2(end,y),IM_COL32(155,155,155,255),2.f);
    const float tick=start+(end-start)*float(*value-minimum)/float(maximum-minimum);
    draw->AddLine(ImVec2(tick,y-10.f*slider_scale),ImVec2(tick,y+10.f*slider_scale),ImGui::GetColorU32(tooie::ui::text),4.f*slider_scale);
    if(resolution) for(int n=minimum;n<=maximum;++n) {
        const float x=start+(end-start)*float(n-minimum)/float(maximum-minimum);
        draw->AddLine(ImVec2(x,y-5.f*slider_scale),ImVec2(x,y+5.f*slider_scale),IM_COL32(155,155,155,255));
        if(n==1 || n==2 || n==4 || n==6 || n==8) {
            char text[8]; std::snprintf(text,sizeof(text),"%dx",n);
            draw->AddText(ImGui::GetFont(),16.5f*menu_scale,ImVec2(x-8.8f*menu_scale,y+9.9f*menu_scale),ImGui::GetColorU32(tooie::ui::text),text);
        }
    }
    char shown[64];std::snprintf(shown,sizeof(shown),format,*value);
    const float value_size=ImGui::GetFontSize()*(resolution?1.1f:1.f);
    const float value_width=ImGui::CalcTextSize(shown).x*(resolution?1.1f:1.f);
    draw->AddText(ImGui::GetFont(),value_size,ImVec2(hi.x-18.f*menu_scale-value_width,lo.y+(hi.y-lo.y-value_size)*.5f),ImGui::GetColorU32(tooie::ui::text),shown);
    ImGui::SetCursorPos(next); last_option_id=row;
    if(selected_row==row) {
        detail_value=shown;
        if(resolution) detail_text="Changes the internal rendering resolution.\n\nHigher values sharpen the picture and use more GPU power.";
        else detail_text="Use left or right to adjust, or drag the slider. Changes apply immediately.";
        detail_compact=detail_title+": "+shown+"\n"+(resolution?"Sharper rendering uses more GPU power.":"Use left or right to adjust, or drag the slider.");
    }
    ImGui::LogText("%s: %s\n",label,shown);
    return *value!=original;
}

bool text_tab(const char* label, bool selected, float width = 0.f) {
    ImGui::PushStyleColor(ImGuiCol_Button, selected?tooie::ui::panel:ImVec4(0,0,0,0));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(.32f,.33f,.34f,1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(.18f,.19f,.20f,1));
    ImGui::PushStyleColor(ImGuiCol_Text, selected?tooie::ui::accent:tooie::ui::text);
    const bool pressed = tooie::ui::focus_button(label, ImVec2(width,0));
    const ImVec2 lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax();
    ImGui::GetWindowDrawList()->AddRect(lo,hi,IM_COL32(130,130,130,255));
    ImGui::PopStyleColor(4);
    return pressed;
}

const char* status_text(render::Status value) {
    switch (value) {
    case render::Status::Applied:
        return "Applied";
    case render::Status::Unsupported:
        return "Unavailable";
    default:
        return "Pending";
    }
}

const std::string& display_name(const tooie::input::ControllerInfo& pad) {
    return pad.friendly_name.empty() ? pad.name : pad.friendly_name;
}

const char* label_type_name(ControllerType type) {
    return type == ControllerType::Other ? "Default (SDL)" : tooie::input::controller_type_name(type);
}

std::string binding_name(Binding binding, ControllerType type) {
    return binding.code < 0 ? std::string("None") : controller_binding_label(binding, type);
}

#if BASELINE_PLAYER && BASELINE_FIRST_PERSON_AIM
void aim_options(const Preferences& prefs) {
    bool aim = prefs.first_person_aim != 0;
    if (toggle_row("Right-stick aiming", &aim)) {
        preference(Preference::FirstPersonAim, int(aim));
    }
    help("Uses the selected controller's right stick where the game supports it.");
    ImGui::BeginDisabled(!aim);

    int sensitivity = prefs.first_person_aim_sensitivity;
    if (number_row("Aim sensitivity", &sensitivity, TOOIE_FP_AIM_SENSITIVITY_MIN,
            TOOIE_FP_AIM_SENSITIVITY_MAX, "%d%%")) {
        preference(Preference::FirstPersonAimSensitivity, sensitivity);
    }

    bool invert_x = (prefs.first_person_aim_invert & 1) != 0;
    bool invert_y = (prefs.first_person_aim_invert & 2) != 0;
    // Draw both checkboxes every frame before checking for a change.
    const bool changed_x = toggle_row("Invert aim horizontal", &invert_x);
    const bool changed_y = toggle_row("Invert aim vertical", &invert_y);
    if (changed_x || changed_y) {
        int invert_bits = 0;
        if (invert_x) {
            invert_bits |= 1; // bit 0: horizontal
        }
        if (invert_y) {
            invert_bits |= 2; // bit 1: vertical
        }
        preference(Preference::FirstPersonAimInvert, invert_bits);
    }
    ImGui::EndDisabled();
}
#endif

// Draws the controller combo and returns the controller the menu shows, or -1.
SDL_JoystickID controller_choice(const Snapshot& snapshot) {
    SDL_JoystickID shown_controller = -1;
    std::string preview = snapshot.controller_auto ? "Automatic" : "No controller selected";
    for (const auto& pad : snapshot.controllers) {
        if (!pad.selected) {
            continue;
        }
        shown_controller = pad.instance;
        preview = snapshot.controller_auto ? "Automatic: " + display_name(pad) : display_name(pad);
    }

    const int delta=cycle_row("Controller",preview.c_str());
    if(delta) {
        int index=0;
        if(!snapshot.controller_auto) for(size_t i=0;i<snapshot.controllers.size();++i)
            if(snapshot.controllers[i].instance==shown_controller) index=int(i)+1;
        const int count=int(snapshot.controllers.size())+1;
        index=(index+delta+count)%count;
        choose_controller(index?snapshot.controllers[size_t(index-1)].instance:-1);
    }
    return shown_controller;
}

#if BASELINE_PLAYER
void rumble_option(const Snapshot& snapshot) {
    const bool selected_rumbles = std::any_of(snapshot.controllers.begin(), snapshot.controllers.end(),
        [](const auto& pad) { return pad.selected && pad.rumble; });
    if (!selected_rumbles) {
        return;
    }

    int strength = snapshot.preferences.rumble_strength;
    if (number_row("Rumble strength", &strength, 0, 100, "%d%%")) {
        preference(Preference::RumbleStrength, strength);
    }
    help("Rumble strength is shared by all controllers and applies to the selected one. 0 turns rumble off.");
}
#endif

void profile_choice(const Snapshot& snapshot, SDL_JoystickID shown_controller) {
    ImGui::BeginDisabled(snapshot.capture.active || shown_controller < 0 || snapshot.profiles.empty());
    const int delta=cycle_row("Controller profile",snapshot.active_profile.c_str());
    if(delta && !snapshot.profiles.empty()) {
        auto found=std::find(snapshot.profiles.begin(),snapshot.profiles.end(),snapshot.active_profile);
        const int index=found==snapshot.profiles.end()?0:int(found-snapshot.profiles.begin());
        const int count=int(snapshot.profiles.size());
        Request request=controller_request(RequestKind::Profile,shown_controller);
        request.expected_profile=snapshot.active_profile;
        request.name=snapshot.profiles[size_t((index+delta+count)%count)];
        enqueue(std::move(request));
    }
    ImGui::EndDisabled();
}

void new_profile_layout(const Snapshot& snapshot, SDL_JoystickID controller, bool full) {
    // Browsing a template is local to this editor. Only Create can change
    // the active profile, and only for the device the player was editing.
    static SDL_JoystickID owner = -1;
    static std::string profile;
    static ControllerType choice = ControllerType::Other;
    if (owner != controller || profile != snapshot.active_profile) {
        owner = controller;
        profile = snapshot.active_profile;
        choice = snapshot.controller_layout;
    }
    constexpr ControllerType layouts[] = {ControllerType::Other, ControllerType::N64, ControllerType::DualSense,
        ControllerType::DualShock, ControllerType::Xbox, ControllerType::NintendoPro,
        ControllerType::Steam, ControllerType::SteamDeck};
    const char* name = choice == ControllerType::Other ? "Generic" : tooie::input::controller_type_name(choice);
    const int delta = cycle_row("New profile layout", name);
    if (delta) {
        const auto index = std::find(std::begin(layouts), std::end(layouts), choice) - std::begin(layouts);
        const int count = int(std::size(layouts));
        choice = layouts[(int(index) + delta + count) % count];
    }
    help(choice == ControllerType::N64 ?
        "N64 leaves Menu unbound. Use Escape or add L + Start on Setup. Some USB adapters need manual C button bindings." :
        "Choose a layout for a new profile. Your current bindings stay in place until you create it.");
    if (action_row("Create profile", full ? "Limit reached" : ">") &&
        !full && controller >= 0 && !snapshot.capture.active) {
        auto request = controller_request(RequestKind::CreateProfile, controller);
        request.expected_profile = snapshot.active_profile;
        request.value = int(choice);
        enqueue(std::move(request));
    }
    help("Start with this layout's defaults and switch to the new profile. Your other profiles stay unchanged.");
}

void profile_options(const Snapshot& snapshot, SDL_JoystickID shown_controller, bool has_controller) {
    profile_choice(snapshot, shown_controller);
    const bool full = snapshot.controller_profile_count >= 16;
    help("Choose a saved profile for this controller. You can keep up to 16 profiles per controller.");
    ImGui::BeginDisabled(!has_controller || snapshot.capture.active || full);
    new_profile_layout(snapshot, shown_controller, full);
    if (action_row("Duplicate profile", full ? "Limit reached" : ">") && !full && has_controller && !snapshot.capture.active) {
        auto request = controller_request(RequestKind::DuplicateProfile, shown_controller);
        request.expected_profile = snapshot.active_profile;
        enqueue(std::move(request));
    }
    help("Copy this controller's bindings into a new profile and switch to it.");
    ImGui::EndDisabled();
}

void label_options(const Snapshot& snapshot, SDL_JoystickID shown_controller, bool has_controller) {
    const ControllerType shown_type =
        offered_controller_labels(snapshot.controller_type) ? snapshot.controller_type : ControllerType::Other;
    ImGui::BeginDisabled(!has_controller || snapshot.capture.active);
    std::vector<ControllerType> types;
    for(auto type : {ControllerType::Other,ControllerType::Xbox,ControllerType::DualSense,
        ControllerType::DualShock,ControllerType::Steam,ControllerType::SteamDeck,
        ControllerType::NintendoPro}) if(offered_controller_labels(type)) types.push_back(type);
    const int delta=cycle_row("Controller button labels",label_type_name(shown_type));
    if(delta && !types.empty()) {
        const auto found=std::find(types.begin(),types.end(),shown_type);
        const int index=found==types.end()?0:int(found-types.begin()),count=int(types.size());
        Request request=controller_request(RequestKind::ControllerLabels,shown_controller);
        request.value=int(types[size_t((index+delta+count)%count)]);
        enqueue(std::move(request));
    }
    ImGui::EndDisabled();
    note("Changes button names only. To start with different bindings, create a profile on Setup.");
}

// What the binding tables edit during one frame.
struct BindingTarget {
    const Snapshot& snapshot;
    SDL_JoystickID shown_controller;
    bool keyboard;   // Binding type Keyboard; otherwise the shown controller's buttons.
    bool capturable; // Keyboard, or a selected controller exists.
};

// Keyboard cells show one label. Controller cells join the non-empty labels of
// the three controller binding kinds with " / "; row.controller stores two
// slots for each kind at index kind * 2 + slot.
std::string cell_label(const BindingRow& row, unsigned slot, bool keyboard) {
    if (keyboard) {
        return row.keyboard[slot];
    }
    std::string label;
    for (unsigned kind = 0; kind < 3; ++kind) {
        const std::string& binding = row.controller[kind * 2 + slot];
        if (binding.empty()) {
            continue;
        }
        if (!label.empty()) {
            label += " / ";
        }
        label += binding;
    }
    return label;
}

void binding_row(const BindingTarget& target, const BindingRow& row, Action action, BindingLayer layer) {
    ImGui::PushID(int(action));
    ImGui::PushID(int(layer));
    const std::string primary = cell_label(row,0,target.keyboard);
    const std::string secondary = cell_label(row,1,target.keyboard);
    const bool shortcut = !target.keyboard && action == Action::Menu &&
        layer == BindingLayer::Base && target.snapshot.menu_shortcut;
    const char* displayed = primary.empty() ? (shortcut ? "L + Start" : "Unbound") : primary.c_str();
    const bool open = option_row(row.action.c_str(), "");
    const ImGuiID row_id = ImGui::GetItemID();
    const ImVec2 lo=ImGui::GetItemRectMin(),hi=ImGui::GetItemRectMax();
    value_text(lo,hi,displayed,42.f*menu_scale);
    ImDrawList* draw=ImGui::GetWindowDrawList();
    const float x=hi.x-23.f*menu_scale,y=(lo.y+hi.y)*.5f;
    draw->AddLine(ImVec2(x-4.f*menu_scale,y-7.f*menu_scale),ImVec2(x+3.f*menu_scale,y),ImGui::GetColorU32(tooie::ui::text),2.f);
    draw->AddLine(ImVec2(x+3.f*menu_scale,y),ImVec2(x-4.f*menu_scale,y+7.f*menu_scale),ImGui::GetColorU32(tooie::ui::text),2.f);
    ImGui::LogText("%s: %s\n",row.action.c_str(),displayed);
    if (selected_row == row_id) {
        detail_value=displayed;
        detail_compact="Primary: "+detail_value+" | Secondary: "+(secondary.empty()?"Unbound":secondary)+
            "\nSelect to edit. Escape cancels recording.";
        detail_text = "Primary: " + (primary.empty()?std::string("Unbound"):primary) +
            "\nSecondary: " + (secondary.empty()?"Unbound":secondary) +
            "\n\nSelect to change or clear either binding. Escape cancels recording.";
    }
    if (selected_row == row_id && !target.keyboard && action == Action::Menu &&
        layer == BindingLayer::Base && target.snapshot.controller_layout == ControllerType::N64)
        help(shortcut ? "Hold L and press Start to open Settings. Change the shortcut on Setup. Select to edit a separate single-button binding." :
            "N64 leaves Menu unbound by default. Escape opens Settings. To use L + Start, enable the shortcut on Setup.");
    if (open && target.capturable) {
        capture_return_id = row_id;
        capture_scroll = ImGui::GetScrollY();
        binding_edit_title = row.action;
        binding_edit_request = {};
        binding_edit_request.action = action;
        binding_edit_request.layer = layer;
        binding_edit_request.device = target.keyboard ? Device::Keyboard : Device::Button;
        if (!target.keyboard) {
            binding_edit_request.controller = target.shown_controller;
            binding_edit_request.expected_profile = target.snapshot.active_profile;
        }
        binding_editor.store(BindingEditor::Open);
        open_binding_editor = true;
        binding_editor_captured = false;
    }
    ImGui::PopID();
    ImGui::PopID();
}

void base_binding_table(const BindingTarget& target) {
    const Snapshot& snapshot=target.snapshot;
    unsigned count=unsigned(snapshot.bindings.size());
#if BASELINE_PLAYER
    ++count;
#endif
    for (unsigned i=0;i<count;++i) {
        const bool utility=i==snapshot.bindings.size();
        binding_row(target,utility?snapshot.fast_forward:snapshot.bindings[i],
            utility?Action::FastForward:Action(i),BindingLayer::Base);
    }
}

// The modified-layer Menu row, drawn only while a profile modifier is set.
void held_menu_table(const BindingTarget& target) {
    binding_row(target,target.snapshot.held_menu,Action::Menu,BindingLayer::Modified);
}

void modifier_options(const BindingTarget& target) {
    const Snapshot& snapshot = target.snapshot;
    const Binding& modifier = snapshot.modifier;
    const std::string current = binding_name(modifier, snapshot.controller_type);

    ImGui::BeginDisabled(snapshot.capture.active);
    std::vector<Binding> choices{{Device::Button,-1}};
    for(int button=0;button<SDL_CONTROLLER_BUTTON_MAX;++button) choices.push_back({Device::Button,button});
    choices.push_back({Device::AxisPositive,SDL_CONTROLLER_AXIS_TRIGGERLEFT});
    choices.push_back({Device::AxisPositive,SDL_CONTROLLER_AXIS_TRIGGERRIGHT});
    int index=0;
    for(size_t i=0;i<choices.size();++i) if(choices[i].device==modifier.device && choices[i].code==modifier.code) index=int(i);
    const int delta=cycle_row("Profile modifier",current.c_str());
    if(delta) {
        const Binding selected=choices[size_t((index+delta+int(choices.size()))%int(choices.size()))];
        Request request=controller_request(RequestKind::Modifier,target.shown_controller);
        request.device=selected.device;request.value=selected.code;enqueue(std::move(request));
    }
    ImGui::EndDisabled();
    help("The modifier applies to the whole controller profile. None disables modified bindings without clearing them.");
    if (modifier.code < 0) {
        return;
    }

    help("Hold the modifier first; pressing the second control first also sends it to the game. When recording, press only the second control.");
    if (snapshot.modifier_solo == tooie::input::ModifierSoloBehavior::ModifierOnly) {
        help("This saved profile suppresses the modifier's normal action while it is held.");
    } else {
        help("The modifier's own action still reaches the game, including during the combination.");
    }
    held_menu_table(target);
}

void controls(const Snapshot& snapshot) {
    static int page = 0;
    const char* pages[] = {"Setup", "Controller", "Keyboard", "Options"};
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.f*menu_scale,4.f*menu_scale));
    const float page_width = (options_width() - 3.f * ImGui::GetStyle().ItemSpacing.x) / 4.f;
    for (int i=0; i<4; ++i) {
        if (i) ImGui::SameLine();
        if (text_tab(pages[i], page == i, page_width)) { page = i; focus_first_option = true; selected_row = 0; }
    }
    ImGui::PopStyleVar();
    SDL_JoystickID shown_controller = -1;
    for (const auto& pad : snapshot.controllers) if (pad.selected) shown_controller = pad.instance;
    const bool has_controller = shown_controller != -1;
    push_label_room({"Aim sensitivity", "Controller", "Rumble strength", "Controller profile",
        "Controller button labels", "Profile modifier"});
    if (page == 1 || page == 2) {
        const bool keyboard = page == 2;
        detail_text = keyboard ? "Select a binding to change it. Each action has a primary and secondary binding. Escape cancels capture."
            : "A selects and B goes back. Use the D-pad or movement controls to navigate.";
        if (!keyboard && !has_controller) detail_text = "No controller selected. Connect a controller, then choose it on Setup.";
        const BindingTarget target{snapshot, shown_controller, keyboard, keyboard || has_controller};
        ImGui::BeginDisabled(!target.capturable);
        base_binding_table(target);
        if (action_row("Reset bindings")) {
            Request reset{};
            reset.kind = RequestKind::ResetBindings;
            if (!keyboard) {
                reset.device = Device::Button;
                reset.controller = shown_controller;
                reset.expected_profile = snapshot.active_profile;
            }
            enqueue(std::move(reset));
        }
        help(keyboard ? "Reset keyboard bindings only. Controller profiles stay unchanged." :
            "Reset this controller profile's bindings, modifier, solo behavior and trigger thresholds. Keyboard bindings and other profiles stay unchanged.");
        ImGui::EndDisabled();
    } else if (page == 0) {
        shown_controller = controller_choice(snapshot);
        profile_options(snapshot, shown_controller, has_controller);
        for (const auto& pad : snapshot.controllers) {
            if (!pad.selected || !pad.needs_menu_chord) continue;
            bool enabled = snapshot.menu_shortcut;
            if (toggle_row("Use L + Start for Menu", &enabled)) {
                auto request = controller_request(RequestKind::MenuChord, shown_controller);
                request.value = int(enabled);
                request.expected_profile = snapshot.active_profile;
                enqueue(std::move(request));
            }
            help("Hold L and press Start to open Settings. Uses this profile's current L and Start bindings. Assign them to two different controls. Each still works on its own.");
        }
        if (has_controller) modifier_options({snapshot, shown_controller, false, true});
    } else {
        label_options(snapshot, shown_controller, has_controller);
#if BASELINE_PLAYER && BASELINE_TROT_TOGGLE
        bool toggle = snapshot.preferences.talon_trot_toggle != 0;
        if (toggle_row("Toggle Talon Trot", &toggle)) preference(Preference::TalonTrotToggle, int(toggle));
        help("Press Z again to stop Talon Trot. Turning off restores hold-Z immediately; turning on applies on your next Talon Trot.");
#endif
#if BASELINE_PLAYER
        rumble_option(snapshot);
#endif
    }
    ImGui::PopItemWidth();
}

void video(const Snapshot& snapshot) {
    const auto& prefs = snapshot.preferences;
    push_label_room({"Resolution scale", "Output rate", "Manual rate", "Texture filtering", "Output scaling",
        "Widescreen", "Gameplay aspect", "Cutscene aspect"});
#if BASELINE_PLAYER
    help("Resolution, output rate, texture filtering, output scaling, Widescreen, gameplay aspect, Cutscene aspect, VSync and fullscreen apply now. On/Off overrides the in-game widescreen option; Use game setting follows it.");
    bool fullscreen = prefs.fullscreen != 0;
    if (toggle_row("Fullscreen", &fullscreen)) {
        preference(Preference::Fullscreen, int(fullscreen));
    }
    help("Fill the display or play in a window. Changes apply immediately.");
#else
    help("Display settings except VSync take effect next launch.");
#endif

    int resolution = prefs.resolution;
    if (number_row("Resolution scale", &resolution, 1, 8, "%dx")) {
        preference(Preference::Resolution, resolution);
    }

    // The manual-rate slider follows this frame's combo choice.
    int rate = prefs.output_rate;
    if (choice("Output rate", &rate, "Default (Original)\0Original\0Display\0Manual\0")) {
        preference(Preference::OutputRate, rate);
    }
    help("Choose the rendered frame rate. This does not change game speed.");
    const int manual_rate_option = 3;
    if (rate == manual_rate_option) {
        int hz = prefs.manual_hz;
        if (number_row("Manual rate", &hz, 20, 360, "%d Hz")) {
            preference(Preference::ManualHz, hz);
        }
        help("Set the rendered frame rate from 20 to 360 Hz.");
    }

#if BASELINE_PLAYER
    int texture = prefs.texture_filter;
    if (choice("Texture filtering", &texture, "N64 three-point\0Standard bilinear\0")) {
        preference(Preference::TextureFilter, texture);
    }
    help("Choose original N64 three-point filtering or standard bilinear filtering for game textures.");
    int output = prefs.output_filter;
    if (choice("Output scaling", &output, "Pixel scaling\0Nearest\0Linear\0")) {
        preference(Preference::OutputFilter, output);
    }
    help("Choose how the rendered image is scaled to the window. This does not change internal resolution.");
#endif

    // Stored -1 use game, 0 off, 1 on; shown as combo entries 0..2.
    int wide = prefs.wide + 1;
    if (choice("Widescreen", &wide, "Use game setting\0Off\0On\0")) {
        preference(Preference::Wide, wide - 1);
    }
    help("Follow the in-game widescreen setting, or override it with On or Off.");
    int aspect = prefs.native_aspect;
    if (choice("Gameplay aspect", &aspect,
            "16:9\0" "21:9\0" "32:9\0" "43:18\0" "Fit window (16:9\xe2\x80\x93" "32:9)\0")) {
        preference(Preference::NativeAspect, aspect);
    }
    help("Choose the picture shape used during widescreen gameplay.");
    int cutscene = prefs.cutscene_aspect;
    if (choice("Cutscene aspect", &cutscene, "Original (4:3)\0Match gameplay\0")) {
        preference(Preference::CutsceneAspect, cutscene);
    }
    help("Keep cutscenes at their original 4:3 shape or match the gameplay aspect.");

    // Without a saved VSync preference the checkbox shows the backend's current state.
    bool vsync = prefs.vsync < 0 ? render::effective_vsync() : prefs.vsync != 0;
    if (toggle_row("VSync", &vsync)) {
        preference(Preference::VSync, int(vsync));
    }
    help("Synchronize presentation with the display to reduce screen tearing.");
    if (render::vsync_status() != render::Status::Applied)
        ImGui::Text("VSync: %s", status_text(render::vsync_status()));
    if (render::aspect_status() != render::Status::Applied)
        ImGui::Text("Aspect request: %s", status_text(render::aspect_status()));
    ImGui::PopItemWidth();
}

#if BASELINE_PLAYER
void audio(const Snapshot& snapshot) {
    const auto& prefs = snapshot.preferences;
    int master_volume = prefs.master_volume;
    if (number_row("Master volume", &master_volume, 0, 100, "%d%%")) {
        preference(Preference::MasterVolume, master_volume);
    }
    help("Scales all game audio, including music and sound effects. "
        "Music volume below applies on top of this setting. Applies to the next audio the game sends.");

    int music_volume = prefs.music_volume;
    if (number_row("Music volume", &music_volume, 0, 100, "%d%%")) {
        preference(Preference::MusicVolume, music_volume);
    }
    help("Scales sequenced music, including jingles and cues. "
        "Positional sound effects are unaffected. The game requests the new volume on its next update. "
        "If its audio queue is full, later music-volume requests still use this setting.");

#if BASELINE_QUIET_TROT
    bool quiet = prefs.quiet_talon_trot != 0;
    if (toggle_row("Mute Talon Trot movement sound", &quiet)) {
        preference(Preference::QuietTalonTrot, int(quiet));
    }
    help("Applies on the next movement sound. Long-legged and stilt movement sounds are unchanged.");
#endif
}
#endif

// All pages share one scroll region; capture and navigation live outside it.
enum class ExitChoice { None, Launcher, Quit };
ExitChoice pending_exit = ExitChoice::None;

void ask_to_exit(ExitChoice choice) {
    capture_return_id = last_option_id;
    capture_scroll = ImGui::GetScrollY();
    pending_exit = choice;
    // Mapped Menu presses should dismiss the modal, just like the remap dialog.
    binding_editor.store(BindingEditor::Open);
}

void game_options(const Snapshot& snapshot) {
#if BASELINE_PLAYER && BASELINE_TROT_TOGGLE
    bool toggle=snapshot.preferences.talon_trot_toggle!=0;
    if (toggle_row("Toggle Talon Trot",&toggle)) preference(Preference::TalonTrotToggle,int(toggle));
#endif
    ImGui::BeginDisabled();
    option_row("Pause while menu is open","Unavailable");
    ImGui::EndDisabled();
#if BASELINE_PLAYER
    bool detailed = snapshot.detailed_reports;
    if (snapshot.launcher) {
        if (toggle_row("Detailed F4 reports", &detailed)) {
            Request request{};
            request.kind = RequestKind::ReportDetail;
            request.value = int(detailed);
            enqueue(std::move(request));
        }
        help("For this play session only. Turn on before Play to collect rendering detail. This can affect performance. Off keeps F4 summaries small.");
    } else {
        ImGui::BeginDisabled();
        option_row("F4 reports", detailed ? "Detailed" : "Summary");
        ImGui::EndDisabled();
    }
    if (action_row("Open report folder")) {
        Request request{};
        request.kind = RequestKind::OpenReportFolder;
        enqueue(std::move(request));
    }
    help(snapshot.report_status.empty() ?
        "Press F4 soon after an issue. Reports cover up to the last ten seconds. Choose detailed reports before Play." :
        snapshot.report_status.c_str());
    if (!snapshot.report_status.empty() && last_option_id == selected_row)
        detail_compact = snapshot.report_status;
#endif
    if (snapshot.has_launcher) {
        if (action_row("Return to launcher")) {
            if (snapshot.launcher) request_return_to_launcher();
            else ask_to_exit(ExitChoice::Launcher);
        }
        help(snapshot.launcher ? "Close settings and return to the launcher." :
            "End this game session and return to the launcher.");
    }
    if (action_row("Quit game")) {
        if (snapshot.launcher) request_quit();
        else ask_to_exit(ExitChoice::Quit);
    }
    help(snapshot.launcher ? "Close the launcher." : "End this game session and close the player.");
}

void camera_options(const Snapshot& snapshot) {
#if BASELINE_PLAYER
    bool camera = snapshot.preferences.ordinary_camera != 0;
    if (toggle_row("Right-stick camera", &camera))
        preference(Preference::OrdinaryCamera, int(camera));
    if (camera && snapshot.preferences.ordinary_camera && !snapshot.ordinary_camera_problem.empty()) {
        help(snapshot.ordinary_camera_problem.c_str());
        if (selected_row == last_option_id) {
            detail_value = "On (inactive)";
            detail_compact = "Camera inactive\n" + snapshot.ordinary_camera_problem;
        }
    } else {
        help("Move the right stick to turn and zoom in third person. Your bindings stay unchanged. First-person aim is separate.");
    }
    if (camera) {
        int sensitivity = snapshot.preferences.camera_sensitivity;
        if (number_row("Camera sensitivity", &sensitivity, 1, 10, "%d"))
            preference(Preference::CameraSensitivity, sensitivity);
        help("Turn and zoom speed. Default 3. First-person aim has its own sensitivity.");
        int deadzone = snapshot.preferences.camera_deadzone;
        if (number_row("Camera deadzone", &deadzone, 0, 99, "%d%%"))
            preference(Preference::CameraDeadzone, deadzone);
        help("Ignore stick drift before the camera applies its per-axis threshold. Default 5%. Movement and aim stay unchanged.");
        bool invert_x = (snapshot.preferences.ordinary_camera_invert & 1) != 0;
        bool invert_y = (snapshot.preferences.ordinary_camera_invert & 2) != 0;
        const bool changed_x = toggle_row("Invert camera horizontal", &invert_x);
        const bool changed_y = toggle_row("Invert camera vertical", &invert_y);
        if (changed_x || changed_y)
            preference(Preference::OrdinaryCameraInvert, int(invert_x) | (int(invert_y) << 1));
    }
#endif
#if BASELINE_PLAYER && BASELINE_FIRST_PERSON_AIM
    aim_options(snapshot.preferences);
#endif
    ImGui::BeginDisabled();
    option_row("Detached camera","Unavailable");
    ImGui::EndDisabled();
}

bool back_pressed() {
    return ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
        ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false);
}

bool binding_target_present(const Snapshot& snapshot) {
    if (!binding_edit_request.controller) return true;
    return snapshot.active_profile == binding_edit_request.expected_profile &&
        std::any_of(snapshot.controllers.begin(), snapshot.controllers.end(), [](const auto& pad) {
            return pad.selected && pad.instance == *binding_edit_request.controller;
        });
}

std::string current_binding(const Snapshot& snapshot) {
    const auto& request = binding_edit_request;
    const auto& row = request.layer == BindingLayer::Modified ? snapshot.held_menu :
        request.action == Action::FastForward ? snapshot.fast_forward : snapshot.bindings[unsigned(request.action)];
    const auto value = cell_label(row, request.slot, request.device == Device::Keyboard);
    return "Current: " + (value.empty() ? std::string("Unbound") : value);
}

void close_dialog(bool restore) {
    binding_editor.store(BindingEditor::Closed);
    binding_editor_captured = false;
    restore_capture_focus = restore && capture_return_id != 0;
    if (!restore) {
        selected_row = 0;
        focus_first_option = true;
    }
    ImGui::CloseCurrentPopup();
}

void exit_dialog(const Snapshot& snapshot) {
    if (pending_exit == ExitChoice::None) return;
    const bool opening = !ImGui::IsPopupOpen("End session");
    if (opening) ImGui::OpenPopup("End session");
    const auto* viewport = ImGui::GetMainViewport();
    const float width = std::min(520.f, viewport->Size.x - 32.f);
    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(.5f,.5f));
    ImGui::SetNextWindowSize(ImVec2(width, 192.f), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(24.f,22.f));
    if (ImGui::BeginPopupModal("End session", nullptr, ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        const bool returning = pending_exit == ExitChoice::Launcher;
        text_size(28.f);
        ImGui::TextUnformatted(returning ? "Return to launcher?" : "Quit game?");
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        text_size(22.f);
        ImGui::TextWrapped("Any unsaved progress will be lost.");
        ImGui::SetCursorPosY(130.f);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);
        const ImVec2 size((ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * .5f, 38.f);
        const bool cancel = tooie::ui::focus_button("Cancel", size);
        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();
        const bool confirm = tooie::ui::focus_button(returning ? "Return to launcher" : "Quit game", size);
        ImGui::PopStyleVar();
        const bool back = binding_editor.load() == BindingEditor::Back || back_pressed();
        const bool stale = snapshot.launcher || (returning && !snapshot.has_launcher);
        if (back || stale || (!opening && (cancel || confirm))) {
            pending_exit = ExitChoice::None;
            close_dialog(true);
            if (!back && !stale && !cancel && confirm) {
                if (returning) request_return_to_launcher();
                else request_quit();
            }
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

void binding_dialog(const Snapshot& snapshot) {
    const bool opening = open_binding_editor;
    if (opening || (snapshot.capture.active && !ImGui::IsPopupOpen("Remap binding"))) {
        ImGui::OpenPopup("Remap binding");
        open_binding_editor = false;
    }
    if (!ImGui::IsPopupOpen("Remap binding")) return;
    const bool target_present = binding_target_present(snapshot);
    const auto& capture = snapshot.capture;
    const bool back = binding_editor.load() == BindingEditor::Back || back_pressed();
    const auto* viewport = ImGui::GetMainViewport();
    const float width = std::min(600.f, viewport->Size.x - 32.f);
    const auto current = current_binding(snapshot);
    // Measure at the dialog's actual type size before laying out fixed buttons.
    const float value_height = ImGui::GetFont()->CalcTextSizeA(23.f, FLT_MAX,
        std::max(1.f, width - 48.f), current.c_str()).y;
    const float height = std::min(viewport->Size.y - 32.f, 252.f + std::max(0.f, value_height - 23.f));
    ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(.5f,.5f));
    ImGui::SetNextWindowSize(ImVec2(width,height),ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(24.f,22.f));
    if (ImGui::BeginPopupModal("Remap binding",nullptr,ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove)) {
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,1.f);
        text_size(28.f);
        const auto title = "Remap Binding " + binding_edit_title;
        const float natural_width = ImGui::CalcTextSize(title.c_str()).x;
        if (natural_width > width - 48.f) text_size(28.f * (width - 48.f) / natural_width);
        ImGui::TextUnformatted(title.c_str());
        text_size(23.f);
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        const float buttons_y = height - 58.f;
        if (!target_present) {
            close_dialog(false);
        } else if (capture.active) {
            binding_editor_captured = true;
            ImGui::TextDisabled("%s binding",capture.slot == 0 ? "Primary" : "Secondary");
            ImGui::Spacing();
            ImGui::TextUnformatted(capture.arming ? "Release the controls" :
                (capture.device == Device::Keyboard ? "Press a key" : "Press a button or move a stick"));
            ImGui::TextDisabled("Escape cancels  |  %d seconds left", capture.remaining_seconds);
            ImGui::SetCursorPosY(buttons_y);
            ImGui::PushItemFlag(ImGuiItemFlags_NoNav, true);
            if (tooie::ui::focus_button("Cancel",ImVec2(120.f,36.f))) {
                auto request = binding_edit_request;
                request.kind = RequestKind::CancelCapture;
                request.capture_id = capture.id;
                enqueue(std::move(request));
            }
            ImGui::PopItemFlag();
        } else if (back && !snapshot.suppressed) {
            close_dialog(true);
        } else {
            for (unsigned slot = 0; slot < 2; ++slot) {
                if (slot) ImGui::SameLine();
                if (text_tab(slot == 0 ? "Primary" : "Secondary",binding_edit_request.slot == slot,145.f))
                    binding_edit_request.slot = slot;
            }
            ImGui::Spacing();
            ImGui::TextWrapped("%s",current.c_str());
            const bool keyboard_needs_focus = binding_edit_request.device == Device::Keyboard && !snapshot.focused;
            if (keyboard_needs_focus) ImGui::TextDisabled("Focus the game window to record a key.");
            ImGui::SetCursorPosY(buttons_y);
            if (opening || binding_editor_captured) ImGui::SetKeyboardFocusHere();
            binding_editor_captured = false;
            ImGui::BeginDisabled(keyboard_needs_focus);
            if (tooie::ui::focus_button("Change",ImVec2(130.f,36.f)) && !keyboard_needs_focus) {
                binding_edit_request.kind=RequestKind::Capture;
                enqueue(binding_edit_request);
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (tooie::ui::focus_button("Clear",ImVec2(110.f,36.f))) {
                binding_edit_request.kind=RequestKind::ClearBinding;
                enqueue(binding_edit_request);
            }
            ImGui::SameLine();
            if (tooie::ui::focus_button("Back",ImVec2(110.f,36.f))) close_dialog(true);
        }
        ImGui::PopStyleVar();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
}

// Above another texture pack means higher priority. The render thread only
// draws a copied list and queues requests against that particular revision.
void pack_options(const Snapshot& snapshot) {
    static std::string expanded;
    static std::weak_ptr<const packs::Page> last_page;
    const auto state = packs::view();
    if (!snapshot.launcher || !state.page) {
        // No selectable row can replace the help left by the launcher.
        ImGui::TextWrapped("%s", snapshot.launcher ? "Reading texture packs..." :
            "Return to the launcher to change texture packs before Play.");
        detail_title = "Texture packs";
        detail_value.clear();
        detail_text = "The first enabled pack takes priority when two packs replace the same texture.";
        detail_compact = detail_text;
        return;
    }
    const auto& page = *state.page;
    if (last_page.lock() != state.page) {
        last_page = state.page;
        if (!page.imported.empty()) expanded = page.imported;
        else if (std::none_of(page.rows.begin(), page.rows.end(),
                    [&](const auto& row) { return expanded == row.id; })) expanded.clear();
    }
    text_size(20.f * menu_scale);
    if (!page.message.empty()) ImGui::TextWrapped("%s", page.message.c_str());
    if (state.busy) ImGui::TextWrapped("Updating texture packs...");
    ImGui::PushStyleColor(ImGuiCol_Text, tooie::ui::accent);
    if (!page.problem.empty()) ImGui::TextWrapped("%s", page.problem.c_str());
    for (const auto& notice : page.notices) ImGui::TextWrapped("%s", notice.c_str());
    ImGui::PopStyleColor();
    text_size(26.f * menu_scale);
    using packs::Action;
    if (page.editable) {
        if (action_row("Import texture pack", ".rtz")) packs::request(state, {Action::Import});
        help("Copy an RTZ to your mods folder. Existing files are never replaced.");
    }
    if (action_row("Refresh list")) packs::request(state, {Action::Rescan});
    help("Check the mods folder again after adding, removing or repairing packs.");
    if (action_row("Open mods folder")) packs::request(state, {Action::Folder});
    help("Open the folder used by this profile.");
    if (page.rows.empty() && page.editable) ImGui::TextWrapped("No packs installed.");
    for (const auto& row : page.rows) {
        // A pack ID is data. ImGui's string IDs discard prefixes before "###".
        const auto parent = ImGui::GetCurrentWindow()->IDStack.back();
        ImGui::PushOverrideID(ImHashData(row.id.data(), row.id.size(), parent));
        const auto status = row.required && !row.enabled ? "Required" :
            row.enabled ? (row.texture ? "On" : "Unsupported") : "Off";
        if (option_row(row.title.c_str(), status)) expanded = expanded == row.id ? "" : row.id;
        std::string explanation = row.kind + ". " + row.file + " (" + row.id + ").";
        if (!row.required_by.empty()) explanation += " Required by " + row.required_by + ".";
        if (!row.texture) explanation += " Only texture packs are supported.";
        help(explanation.c_str());
        if (expanded == row.id) {
            text_size(20.f * menu_scale);
            ImGui::TextWrapped("%s", explanation.c_str());
            text_size(26.f * menu_scale);
            ImGui::PushID("pack controls");
            if (page.editable && (row.enabled || (row.texture && !row.required))) {
                bool enabled = row.enabled;
                if (toggle_row("Enabled", &enabled)) packs::request(state, {Action::Enable, row.id, enabled});
                help("Changes are saved here. Packs load when you choose Play.");
            }
            if (page.editable && row.hd.has_value()) {
                bool hd = *row.hd;
                if (toggle_row("HD textures", &hd)) packs::request(state, {Action::HD, row.id, hd});
                help("Use this pack's high-resolution textures when the pack is enabled.");
            }
            if (page.editable && row.higher) {
                if (action_row("Move up", "Higher priority")) packs::request(state, {Action::Raise, row.id});
                help("The first enabled texture pack wins when packs replace the same texture.");
            }
            if (page.editable && row.lower) {
                if (action_row("Move down", "Lower priority")) packs::request(state, {Action::Lower, row.id});
                help("Give the next texture pack priority over this one.");
            }
            ImGui::PopID();
        }
        ImGui::PopID();
    }
}

struct TabLabels { const char* left; const char* right; const char* both; };

TabLabels tab_labels(ControllerType layout) {
    switch (layout) {
    case ControllerType::N64:
    case ControllerType::NintendoPro: return {"L", "R", "L / R"};
    case ControllerType::Xbox:
    case ControllerType::Steam:
    case ControllerType::SteamDeck: return {"LB", "RB", "LB / RB"};
    default: return {"L1", "R1", "L1 / R1"};
    }
}

void settings_tabs(const Snapshot& snapshot, float footer_height) {
    static int selected_tab=0;
    if (snapshot.launcher && std::exchange(packs::open_tab, false)) {
        selected_tab = 5;
        selected_row = 0;
        focus_first_option = true;
    }
    const char* tabs[]={"GAME","CONTROLS","CAMERA","DISPLAY","AUDIO","MODS"};
    const bool editing = pending_exit != ExitChoice::None || snapshot.capture.active || ImGui::IsPopupOpen("Remap binding");
    ImGui::BeginDisabled(editing);
    if (!editing) {
        const bool previous=ImGui::IsKeyPressed(ImGuiKey_GamepadL1,false) ||
            (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_PageUp,false));
        const bool next=ImGui::IsKeyPressed(ImGuiKey_GamepadR1,false) ||
            (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_PageDown,false));
        if (previous) selected_tab=(selected_tab+5)%6;
        if (next) selected_tab=(selected_tab+1)%6;
        if (previous || next) {focus_first_option=true; selected_row=0;}
    }
    const auto shoulders = tab_labels(snapshot.controller_layout);
    const float shoulder_width = 46.f * menu_scale;
    const float tab_width=(ImGui::GetContentRegionAvail().x-2.f*shoulder_width-7.f*ImGui::GetStyle().ItemSpacing.x)/6.f;
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,menu_scale);
    if(tooie::ui::focus_button(shoulders.left,ImVec2(shoulder_width,0))) {selected_tab=(selected_tab+5)%6; focus_first_option=true; selected_row=0;}
    ImGui::PopStyleVar();
    for(int i=0;i<6;++i) {
        ImGui::SameLine();
        if(text_tab(tabs[i],selected_tab==i,tab_width)) {selected_tab=i; focus_first_option=true; selected_row=0;}
    }
    ImGui::SameLine();
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,menu_scale);
    if(tooie::ui::focus_button(shoulders.right,ImVec2(shoulder_width,0))) {selected_tab=(selected_tab+1)%6; focus_first_option=true; selected_row=0;}
    ImGui::PopStyleVar();
    ImGui::EndDisabled();
    const bool wide=ImGui::GetMainViewport()->Size.x>=1100.f;
    ImGui::Dummy(ImVec2(0,(wide?60.f:14.f)*menu_scale));
    const float available=ImGui::GetContentRegionAvail().x;
    const float help_height=wide?0.f:96.f;
    const float height=std::max(80.f,ImGui::GetContentRegionAvail().y-footer_height-help_height);
    const float gap=28.f*menu_scale;
    const float left_width=wide?(available-gap)*.65f:available;
    if (restore_capture_focus) ImGui::SetNextWindowScroll(ImVec2(-1, capture_scroll));
    else if (focus_first_option) ImGui::SetNextWindowScroll(ImVec2(-1, 0));
    ImGui::BeginChild("settings-content",ImVec2(left_width,height),false);
    text_size(28.f*menu_scale);
    ImGui::TextColored(ImVec4(.88f,.88f,.87f,1),"%s",tabs[selected_tab]);
    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
    text_size(26.f*menu_scale);
    ImGui::BeginDisabled(editing);
    switch(selected_tab) {
    case 0: game_options(snapshot); break;
    case 1: controls(snapshot); break;
    case 2: camera_options(snapshot); break;
    case 3: video(snapshot); break;
    case 4:
#if BASELINE_PLAYER
        audio(snapshot);
#endif
        break;
    case 5: pack_options(snapshot); break;
    }
    ImGui::EndDisabled();
    ImGui::EndChild();
    if(wide) ImGui::SameLine(0,gap);
    ImGui::BeginChild("settings-help",wide?ImVec2(0,height):ImVec2(0,help_height),false);
    if (!snapshot.notice.empty()) {
        text_size(wide ? 19.f : 16.f);
        ImGui::PushStyleColor(ImGuiCol_Text, tooie::ui::accent);
        ImGui::TextWrapped("%s", snapshot.notice.c_str());
        ImGui::PopStyleColor();
        ImGui::Separator();
    }
    if(wide) {
        text_size(28.f*menu_scale);
        std::string heading=detail_title;
        std::transform(heading.begin(),heading.end(),heading.begin(),[](unsigned char c){return char(std::toupper(c));});
        ImGui::TextColored(ImVec4(.88f,.88f,.87f,1),"%s",heading.c_str());
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        text_size(23.f*menu_scale);
        ImGui::TextWrapped("%s",detail_text.c_str());
        if(!detail_value.empty()) {ImGui::Spacing();ImGui::TextWrapped("Current: %s",detail_value.c_str());}
    } else {
        text_size(16.f);
        ImGui::TextWrapped("%s",detail_compact.c_str());
    }
    ImGui::EndChild();
    binding_dialog(snapshot);
    exit_dialog(snapshot);
}

// Issue-marker confirmation, bottom-left of the work area; never takes input or focus.
void draw_toast(const std::string& toast) {
    const auto* viewport = ImGui::GetMainViewport();
    const ImVec2 corner(viewport->WorkPos.x + 12.f, viewport->WorkPos.y + viewport->WorkSize.y - 12.f);
    ImGui::SetNextWindowPos(corner, ImGuiCond_Always, ImVec2(0, 1));
    const ImGuiWindowFlags toast_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoSavedSettings;
    if (ImGui::Begin("##issue-marker-toast", nullptr, toast_flags)) {
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + std::max(80.f, viewport->WorkSize.x - 72.f));
        ImGui::TextUnformatted(toast.c_str());
        ImGui::PopTextWrapPos();
    }
    ImGui::End(); // Paired with Begin even when Begin returns false.
}

}

void draw_menu(const Snapshot& snapshot, bool before_game) {
    static bool was_open = false;
    const bool opening = snapshot.menu && !was_open;
    was_open = snapshot.menu;
    if (!snapshot.menu) {
        pending_exit = ExitChoice::None;
        capture_return_id = 0;
        restore_capture_focus = binding_editor_captured = open_binding_editor = false;
        binding_editor.store(BindingEditor::Closed);
    }
    if (opening) { focus_first_option = true; selected_row = 0; }
    if (!snapshot.toast.empty()) {
        draw_toast(snapshot.toast);
    }
    if (!snapshot.menu) {
        return;
    }

    tooie::ui::ScopedStyle style;
    ImFont* font=ImGui::GetFont();
    for (ImFont* available : ImGui::GetIO().Fonts->Fonts)
        if (available->FontSize>font->FontSize) font=available;
    ImGui::PushFont(font);
    // Compact local spacing keeps the real 960x540 player useful; shared theme
    // remains owned by all three screens.
    const ImVec2 display=ImGui::GetMainViewport()->Size;
    // Larger windows show more rows; they do not magnify the menu.
    // Only compact windows reduce spacing and type, with a readable lower bound.
    menu_scale=std::clamp(std::min(display.x/960.f,display.y/540.f),.75f,1.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(display.x*.05f,display.y*.05f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(8.f*menu_scale,4.f*menu_scale));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(10.f*menu_scale,2.f*menu_scale));
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize,14.f*menu_scale);
    if (tooie::ui::begin_fullscreen("##settings")) {
        const bool editing = pending_exit != ExitChoice::None || snapshot.capture.active || ImGui::IsPopupOpen("Remap binding");
        ImGui::Dummy(ImVec2(0,6.f*menu_scale));
        text_size(32.f*menu_scale);
        const ImVec2 title_origin(ImGui::GetMainViewport()->Pos.x + display.x*.05f,
            ImGui::GetMainViewport()->Pos.y + display.y*.055f);
        ImGui::GetForegroundDrawList()->AddText(ImGui::GetFont(),ImGui::GetFontSize(),title_origin,
            ImGui::GetColorU32(tooie::ui::text),"SETTINGS");
        ImGui::Dummy(ImVec2(0,ImGui::GetFontSize()));
        text_size(20.f*menu_scale);
        ImGui::Dummy(ImVec2(0,12.f*menu_scale));
        settings_tabs(snapshot, 35.2f*menu_scale);
        ImGui::Separator();
        ImGui::BeginChild("settings-footer", ImVec2(0,0), false,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        text_size(19.8f*menu_scale);
        ImGui::BeginDisabled(editing);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,menu_scale);
        if (ImGui::SmallButton("B / ESC") || (!editing && !opening && back_pressed())) request_close();
        ImGui::PopStyleVar();
        ImGui::EndDisabled();
        ImGui::SameLine(); ImGui::TextUnformatted(before_game ? "Back" : "Back to game");
        ImGui::SameLine(0,28.f*menu_scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,menu_scale);
        ImGui::PushItemFlag(ImGuiItemFlags_NoNav,true);
        ImGui::SmallButton("A / ENTER");
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
        ImGui::SameLine(); ImGui::TextUnformatted("Select");
        ImGui::SameLine(0,28.f*menu_scale);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,menu_scale);
        ImGui::PushItemFlag(ImGuiItemFlags_NoNav,true);
        ImGui::SmallButton(tab_labels(snapshot.controller_layout).both);
        ImGui::PopItemFlag();
        ImGui::PopStyleVar();
        ImGui::SameLine(); ImGui::TextUnformatted("Tabs");
        ImGui::EndChild();
    }
    ImGui::End();
    ImGui::PopStyleVar(4);
    ImGui::PopFont();
}
}
