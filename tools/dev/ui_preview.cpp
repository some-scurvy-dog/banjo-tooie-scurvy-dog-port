// Developer-only preview of the actual widgets. No SDL window, ROM, profile or
// GPU. Rasterizes their ImDrawData using the actual font atlas into RGB PPM.
#include "main/launcher_menu.hpp"
#include "main/settings_menu.hpp"
#include "main/details_overlay.hpp"
#include "main/minimum_host.hpp"
#include "main/frontend_render.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

// Same host boundary doubles as ui_menu_test. Widgets still execute normally;
// a preview is never allowed to persist settings or request a real launch.
namespace baseline::host {
bool enqueue(Request) { return true; }
void request_open() noexcept {}
void request_close() noexcept {}
void request_return_to_launcher() noexcept {}
void request_quit() noexcept {}
}
namespace baseline::host::render {
Status vsync_status() noexcept { return Status::Applied; }
Status aspect_status() noexcept { return Status::Applied; }
bool effective_vsync() noexcept { return true; }
}
namespace tooie::input {
std::string binding_label(Binding binding) { return binding.code < 0 ? "None" : "A"; }
std::string binding_label_for_type(Binding binding, ControllerType) { return binding_label(binding); }
const char* controller_type_name(ControllerType type) noexcept {
    switch (type) {
    case ControllerType::N64: return "Nintendo 64";
    case ControllerType::Xbox: return "Xbox";
    case ControllerType::DualSense: return "DualSense";
    case ControllerType::DualShock: return "DualShock";
    case ControllerType::SteamDeck: return "Steam Deck";
    case ControllerType::Steam: return "Steam";
    case ControllerType::NintendoPro: return "Nintendo Switch Pro";
    case ControllerType::GameCube: return "GameCube";
    default: return "Default (SDL)";
    }
}
}

namespace {
float edge(ImVec2 a, ImVec2 b, ImVec2 p) {
    return (b.x-a.x)*(p.y-a.y) - (b.y-a.y)*(p.x-a.x);
}
bool top_left(ImVec2 a, ImVec2 b) {
    return b.y < a.y || (b.y == a.y && b.x > a.x);
}
bool inside(float value, ImVec2 a, ImVec2 b) {
    return value > 0 || (value == 0 && top_left(a, b));
}
float channel(ImU32 color, int shift) { return float((color >> shift) & 255u) / 255.f; }

void write_image(const std::filesystem::path& path, const ImDrawData& data,
        const unsigned char* atlas, int atlas_width, int atlas_height) {
    const int width = int(data.DisplaySize.x * data.FramebufferScale.x);
    const int height = int(data.DisplaySize.y * data.FramebufferScale.y);
    if (width <= 0 || height <= 0 || !atlas) throw std::runtime_error("Invalid preview dimensions");
    std::vector<std::array<float,3>> image(size_t(width) * height, {0.035f,0.039f,0.043f});
    const auto position = [&](ImVec2 p) {
        return ImVec2((p.x-data.DisplayPos.x)*data.FramebufferScale.x,
            (p.y-data.DisplayPos.y)*data.FramebufferScale.y);
    };
    const auto texture = [&](float u, float v, int channel_index) {
        // Match the UI font's ordinary linear filtering and clamp at atlas edges.
        const float x = std::clamp(u*atlas_width-0.5f, 0.f, float(atlas_width-1));
        const float y = std::clamp(v*atlas_height-0.5f, 0.f, float(atlas_height-1));
        const int x0=int(x), y0=int(y), x1=std::min(x0+1,atlas_width-1), y1=std::min(y0+1,atlas_height-1);
        const auto sample = [&](int sx,int sy) { return atlas[(size_t(sy)*atlas_width+sx)*4+channel_index]/255.f; };
        return std::lerp(std::lerp(sample(x0,y0),sample(x1,y0),x-x0),
            std::lerp(sample(x0,y1),sample(x1,y1),x-x0),y-y0);
    };
    for (const ImDrawList* list : data.CmdLists) {
        for (const auto& command : list->CmdBuffer) {
            if (command.UserCallback) {
                if (command.UserCallback == ImDrawCallback_ResetRenderState) continue;
                throw std::runtime_error("Preview does not support a custom draw callback");
            }
            if (command.GetTexID() != ImGui::GetIO().Fonts->TexID)
                throw std::runtime_error("Preview encountered a non-font texture");
            const ImVec2 clip_min = position(ImVec2(command.ClipRect.x,command.ClipRect.y));
            const ImVec2 clip_max = position(ImVec2(command.ClipRect.z,command.ClipRect.w));
            if (command.ElemCount % 3 != 0) throw std::runtime_error("Incomplete triangle list");
            for (unsigned index=0; index<command.ElemCount; index+=3) {
                ImDrawVert vertices[3];
                for (int corner=0;corner<3;++corner) {
                    const unsigned ix=command.IdxOffset+index+unsigned(corner);
                    if (ix >= unsigned(list->IdxBuffer.Size)) throw std::runtime_error("Invalid index range");
                    const unsigned vertex=command.VtxOffset+list->IdxBuffer[int(ix)];
                    if (vertex >= unsigned(list->VtxBuffer.Size)) throw std::runtime_error("Invalid vertex range");
                    vertices[corner]=list->VtxBuffer[int(vertex)];
                    vertices[corner].pos=position(vertices[corner].pos);
                }
                float area=edge(vertices[0].pos,vertices[1].pos,vertices[2].pos);
                if (area==0) continue;
                if (area<0) { std::swap(vertices[1],vertices[2]); area=-area; }
                const auto& a=vertices[0]; const auto& b=vertices[1]; const auto& c=vertices[2];
                const int left=std::max(0,int(std::floor(std::max(clip_min.x,std::min({a.pos.x,b.pos.x,c.pos.x})))));
                const int top=std::max(0,int(std::floor(std::max(clip_min.y,std::min({a.pos.y,b.pos.y,c.pos.y})))));
                const int right=std::min(width,int(std::ceil(std::min(clip_max.x,std::max({a.pos.x,b.pos.x,c.pos.x})))));
                const int bottom=std::min(height,int(std::ceil(std::min(clip_max.y,std::max({a.pos.y,b.pos.y,c.pos.y})))));
                for (int y=top;y<bottom;++y) for (int x=left;x<right;++x) {
                    const ImVec2 point(float(x)+0.5f,float(y)+0.5f);
                    if (point.x<clip_min.x || point.y<clip_min.y || point.x>=clip_max.x || point.y>=clip_max.y) continue;
                    const float ea=edge(b.pos,c.pos,point), eb=edge(c.pos,a.pos,point), ec=edge(a.pos,b.pos,point);
                    if (!inside(ea,b.pos,c.pos) || !inside(eb,c.pos,a.pos) || !inside(ec,a.pos,b.pos)) continue;
                    const float wa=ea/area, wb=eb/area, wc=ec/area;
                    const float u=wa*a.uv.x+wb*b.uv.x+wc*c.uv.x, v=wa*a.uv.y+wb*b.uv.y+wc*c.uv.y;
                    const auto color = [&](int shift) {
                        return wa*channel(a.col,shift)+wb*channel(b.col,shift)+wc*channel(c.col,shift);
                    };
                    const float alpha=color(IM_COL32_A_SHIFT)*texture(u,v,3);
                    auto& pixel=image[size_t(y)*width+x];
                    constexpr int shifts[]={IM_COL32_R_SHIFT,IM_COL32_G_SHIFT,IM_COL32_B_SHIFT};
                    for (int component=0;component<3;++component)
                        pixel[component]=color(shifts[component])*texture(u,v,component)*alpha+pixel[component]*(1-alpha);
                }
            }
        }
    }
    std::ofstream output(path,std::ios::binary);
    output << "P6\n" << width << ' ' << height << "\n255\n";
    for (const auto& pixel:image) for (float value:pixel) {
        const unsigned char byte=static_cast<unsigned char>(std::lround(std::clamp(value,0.f,1.f)*255.f));
        output.write(reinterpret_cast<const char*>(&byte),1);
    }
    if (!output) throw std::runtime_error("Cannot write preview image");
}

baseline::host::Snapshot representative_snapshot() {
    baseline::host::Snapshot snapshot;
    snapshot.focused=true;
    snapshot.menu=true;
    snapshot.active_profile="Default";
    snapshot.profiles={"Default"};
    snapshot.controller_type=tooie::input::ControllerType::N64;
    snapshot.preferences.first_person_aim=1;
    snapshot.preferences.first_person_aim_sensitivity=100;
    snapshot.preferences.resolution=2;
    tooie::input::ControllerInfo controller;
    controller.instance=1;
    controller.name="Nintendo 64 Controller";
    controller.friendly_name="Nintendo 64 Controller";
    controller.selected=true;
    controller.rumble=true;
    snapshot.controllers.push_back(controller);
    constexpr const char* actions[]={"A","B","Z","Start","L","R","C Up","C Down","C Left","C Right",
        "D-pad Up","D-pad Down","D-pad Left","D-pad Right","Move Up","Move Down","Move Left","Move Right","Open Menu"};
    constexpr const char* keys[]={"J","K","Space","Enter","Q","E","Up","Down","Left","Right",
        "I","M","U","O","W","S","A","D","Escape"};
    for (size_t i=0;i<snapshot.bindings.size();++i) {
        auto& row=snapshot.bindings[i];
        row.action=i<std::size(actions)?actions[i]:"Action";
        row.keyboard[0]=i<std::size(keys)?keys[i]:"Space";
        row.controller[0]=i<std::size(actions)?actions[i]:"A";
    }
    snapshot.fast_forward.action="Fast-forward";
    snapshot.fast_forward.keyboard[0]="F6";
    snapshot.fast_forward.controller[0]="Z + R";
    // Authored example mapping: button primary cells plus actual SDL axis-kind
    // slots. These are display samples, not a claim about a connected device.
    snapshot.bindings[0].controller[0]="A";
    snapshot.bindings[0].controller[1]="Right shoulder";
    snapshot.bindings[1].controller[0]="B";
    snapshot.bindings[2].controller[0].clear();
    snapshot.bindings[2].controller[2]="Left trigger +";
    snapshot.bindings[2].controller[3]="Right trigger +";
    snapshot.bindings[4].controller[0]="Left shoulder";
    snapshot.bindings[5].controller[0]="Right shoulder";
    snapshot.bindings[6].controller[0].clear();
    snapshot.bindings[6].controller[4]="Right stick Y -";
    snapshot.bindings[7].controller[0].clear();
    snapshot.bindings[7].controller[2]="Right stick Y +";
    return snapshot;
}

void settings_frame(const baseline::host::Snapshot& snapshot) {
    ImGui::NewFrame();
    baseline::host::draw_menu(snapshot,false);
    ImGui::Render();
}

void shoulder(const baseline::host::Snapshot& snapshot,ImGuiKey key) {
    ImGui::GetIO().AddKeyEvent(key,true);
    settings_frame(snapshot);
    ImGui::GetIO().AddKeyEvent(key,false);
    settings_frame(snapshot);
    settings_frame(snapshot);
}

void select_resolution(const baseline::host::Snapshot& snapshot) {
    // Display opens on Fullscreen. Use the same navigation event as a player,
    // then verify the real row/slider focus; never write a UI selection field.
    shoulder(snapshot,ImGuiKey_DownArrow);
    const auto& context=*ImGui::GetCurrentContext();
    if (!context.NavWindow) throw std::runtime_error("Display navigation has no focused window");
    const ImGuiID scope=context.NavWindow->GetID("Resolution scale");
    const ImGuiID row=ImHashStr("##option",0,scope);
    const ImGuiID slider=ImHashStr("##slider",0,scope);
    if (context.NavId!=row && context.NavId!=slider)
        throw std::runtime_error("Down did not select the actual Resolution scale control");
}

void require_page_text(const baseline::host::Snapshot& snapshot,const char* expected) {
    auto& io=ImGui::GetIO();
    const auto old_callback=io.SetClipboardTextFn;
    void* old_data=io.ClipboardUserData;
    std::string rendered;
    io.ClipboardUserData=&rendered;
    io.SetClipboardTextFn=[](void* target,const char* text) { *static_cast<std::string*>(target)=text; };
    ImGui::NewFrame();
    ImGui::LogToClipboard();
    baseline::host::draw_menu(snapshot,false);
    ImGui::Render();
    io.SetClipboardTextFn=old_callback;
    io.ClipboardUserData=old_data;
    if (rendered.find(expected)==std::string::npos)
        throw std::runtime_error(std::string("Preview input did not reach expected page: ")+expected);
    settings_frame(snapshot); // Final image uses ordinary clipping, not logging.
}

void preview(const std::filesystem::path& directory,const std::string& font_path,ImVec2 size) {
    std::filesystem::create_directories(directory);
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr; io.LogFilename=nullptr;
    io.DisplaySize=size; io.DeltaTime=1.f/60.f;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard|ImGuiConfigFlags_NavEnableGamepad;
    io.BackendFlags|=ImGuiBackendFlags_HasGamepad;
    if (!io.Fonts->AddFontFromFileTTF(font_path.c_str(),18.f)) throw std::runtime_error("Cannot load preview font");
    if (!io.Fonts->AddFontFromFileTTF(font_path.c_str(),48.f)) throw std::runtime_error("Cannot load settings font");
    unsigned char* atlas=nullptr; int atlas_width=0,atlas_height=0;
    io.Fonts->GetTexDataAsRGBA32(&atlas,&atlas_width,&atlas_height);
    io.Fonts->SetTexID(reinterpret_cast<ImTextureID>(uintptr_t(1)));
    auto snapshot=representative_snapshot();
    snapshot.width=int(size.x); snapshot.height=int(size.y);
    baseline::launcher::initialize(true, true, [] { return baseline::launcher::ImportResult{true, {}}; });
    for (const char* page:{"launcher","settings","details"}) {
        snapshot.menu=std::string(page)=="settings";
        for (int frame=0;frame<5;++frame) {
            ImGui::NewFrame();
            if (std::string(page)=="launcher") baseline::launcher::draw(snapshot);
            else if (std::string(page)=="settings") baseline::host::draw_menu(snapshot,false);
            else baseline::host::details::draw();
            ImGui::Render();
        }
        write_image(directory/(std::string(page)+".ppm"),*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
        if (std::string(page)=="settings") {
            // Actual Escape navigation: GAME -> CONTROLS -> CAMERA -> DISPLAY.
            shoulder(snapshot,ImGuiKey_GamepadR1);
            require_page_text(snapshot,"Bindings");
            write_image(directory/"settings-controls.ppm",*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
            for(auto* window:ImGui::GetCurrentContext()->Windows) {
                if(!window->Active || !std::strstr(window->Name,"settings-content")) continue;
                const int zero=0;
                auto id=ImHashData(&zero,sizeof(zero),window->ID);
                id=ImHashData(&zero,sizeof(zero),id);
                id=ImHashStr(snapshot.bindings[0].action.c_str(),0,id);
                id=ImHashStr("##option",0,id);
                ImGui::FocusWindow(window); ImGui::SetFocusID(id,window);
                ImGui::GetCurrentContext()->NavDisableHighlight=false;
                ImGui::GetCurrentContext()->NavDisableMouseHover=true;
            }
            shoulder(snapshot,ImGuiKey_Enter);
            settings_frame(snapshot);
            write_image(directory/"binding-editor.ppm",*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
            snapshot.capture.active=true;
            snapshot.capture.remaining_seconds=10;
            settings_frame(snapshot); settings_frame(snapshot);
            write_image(directory/"binding-recording.ppm",*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
            snapshot.capture.active=false;
            settings_frame(snapshot); settings_frame(snapshot); settings_frame(snapshot);
            shoulder(snapshot,ImGuiKey_GamepadR1);
            require_page_text(snapshot,"Aim sensitivity");
            write_image(directory/"settings-camera.ppm",*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
            shoulder(snapshot,ImGuiKey_GamepadR1);
            require_page_text(snapshot,"Resolution scale");
            select_resolution(snapshot);
            write_image(directory/"settings-display.ppm",*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
            shoulder(snapshot,ImGuiKey_GamepadR1);
            require_page_text(snapshot,"Master volume");
            write_image(directory/"settings-audio.ppm",*ImGui::GetDrawData(),atlas,atlas_width,atlas_height);
            // Restore through the same ordinary controls for the next size;
            // the real widgets retain their tab variables across contexts.
            for (int step=0;step<4;++step) shoulder(snapshot,ImGuiKey_GamepadL1);
        }
    }
    ImGui::DestroyContext();
}
}

int main(int argc,char** argv) {
    if (argc!=3) { std::fprintf(stderr,"Usage: ui_preview output_directory font.ttf\n"); return 2; }
    try {
        const auto root=std::filesystem::path(argv[1]);
        preview(root/"1600x900",argv[2],ImVec2(1600,900));
        preview(root/"640x480",argv[2],ImVec2(640,480));
        preview(root/"960x540",argv[2],ImVec2(960,540));
        preview(root/"1280x800",argv[2],ImVec2(1280,800));
        std::puts("Actual widget previews written (authored state; no game or GPU).");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr,"UI preview: %s\n",error.what());
        if (ImGui::GetCurrentContext()) ImGui::DestroyContext();
        return 1;
    }
}
