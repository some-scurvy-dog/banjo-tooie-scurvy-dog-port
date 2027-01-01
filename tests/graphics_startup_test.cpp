// No adapter, window or DLL is opened. Exercise the same selection and load
// decisions compiled into the player, with deterministic Windows API results.
#include <d3d12.h>
#include <dxgi1_4.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>
#include "plume/plume_render_interface_types.h"

static void require(bool ok, const char* reason) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", reason);
        std::exit(1);
    }
}

namespace selection {
using plume::RenderDeviceVendor;

struct Candidate {
    int releases = 0;
    void check_live() const { require(releases == 0, "Used a released candidate"); }
    void Release() { check_live(); ++releases; }
};

struct ID3D12Device8 : Candidate {
    HRESULT probe = S_OK;
    D3D_SHADER_MODEL supported = D3D_SHADER_MODEL_6_0;
    unsigned probes = 0;
    HRESULT CheckFeatureSupport(D3D12_FEATURE feature, void* value, UINT) {
        check_live();
        if (feature == D3D12_FEATURE_SHADER_MODEL) {
            auto& model = *static_cast<D3D12_FEATURE_DATA_SHADER_MODEL*>(value);
            require(model.HighestShaderModel == D3D_SHADER_MODEL_6_0, "Unexpected shader query");
            ++probes;
            if (SUCCEEDED(probe)) model.HighestShaderModel = supported;
            return probe;
        }
        return E_FAIL; // No optional capabilities.
    }
};

struct IDXGIAdapter1 : Candidate {
    ID3D12Device8 device;
    SIZE_T memory = 1;
    HRESULT describe = S_OK, create = S_OK, version = S_OK;
    HRESULT GetDesc1(DXGI_ADAPTER_DESC1* desc) {
        check_live();
        *desc = {};
        desc->DedicatedVideoMemory = memory;
        return describe;
    }
    HRESULT CheckInterfaceSupport(REFIID, LARGE_INTEGER* result) {
        check_live();
        if (SUCCEEDED(version)) result->QuadPart = 123;
        return version;
    }
};

static HRESULT D3D12CreateDevice(IDXGIAdapter1* option, D3D_FEATURE_LEVEL, ID3D12Device8** device) {
    option->check_live();
    if (SUCCEEDED(option->create)) *device = &option->device;
    return option->create;
}

struct Factory {
    std::vector<IDXGIAdapter1*> options;
    HRESULT EnumAdapters1(UINT index, IDXGIAdapter1** adapter) {
        if (index >= options.size()) return DXGI_ERROR_NOT_FOUND;
        *adapter = options[index];
        return S_OK;
    }
};
struct Interface { Factory* dxgiFactory; };
static std::string Utf16ToUtf8(const wchar_t*) { return "ordinary"; }

// The actual loop handles all feature tests, ranking, transfers and releases.
#undef IID_PPV_ARGS
#define IID_PPV_ARGS(pointer) pointer
struct Selection {
    IDXGIAdapter1* adapter = nullptr;
    ID3D12Device8* d3d = nullptr;
    D3D_SHADER_MODEL shaderModel{};
    plume::RenderDeviceCapabilities capabilities;
    plume::RenderDeviceDescription description;
    bool gpuUploadHeapFallback = false;
    Selection(Interface* renderInterface, const std::string& preferredDeviceName) {
#include "adapter.inc"
    }
    ~Selection() {
        if (d3d) d3d->Release();
        if (adapter) adapter->Release();
    }
};
#undef IID_PPV_ARGS

void check(Factory factory, IDXGIAdapter1* expected) {
    Interface renderer{ &factory };
    {
        Selection selected(&renderer, "");
        require(selected.adapter == expected, "Wrong winning adapter");
        require(selected.d3d == (expected ? &expected->device : nullptr), "Wrong winning device");
        if (expected) {
            require(selected.shaderModel == expected->device.supported, "Lost shader model result");
            require(selected.description.driverVersion == (SUCCEEDED(expected->version) ? 123 : 0),
                "Stale driver version after adapter replacement");
        }
    }
    for (const auto* option : factory.options) {
        const bool created = SUCCEEDED(option->describe) && SUCCEEDED(option->create);
        require(option->releases == 1, "Adapter release count");
        require(option->device.releases == int(created), "Device release count");
        require(option->device.probes == unsigned(created), "Unexpected probe count");
    }
}

void run() {
    check({}, nullptr);
    for (HRESULT error : {E_FAIL, E_INVALIDARG}) {
        for (int order : {0, 1, 2}) {
            IDXGIAdapter1 bad, good;
            bad.device.probe = error;
            bad.memory = 2;
            if (order == 0) check({{&bad}}, nullptr);
            if (order == 1) check({{&bad, &good}}, &good);
            if (order == 2) check({{&good, &bad}}, &good);
        }
    }
    IDXGIAdapter1 bad_description, failed_create, lower;
    bad_description.describe = E_FAIL;
    failed_create.create = E_FAIL;
    lower.device.supported = D3D_SHADER_MODEL_5_1;
    check({{&bad_description, &failed_create, &lower}}, &lower);
    IDXGIAdapter1 first, second;
    second.memory = 2;
    second.version = E_FAIL;
    check({{&first, &second}}, &second);
}
}

namespace libraries {
std::wstring module;
std::vector<std::wstring> paths;
std::wstring missing;
DWORD path(HMODULE, wchar_t* out, DWORD capacity) {
    if (module.empty()) return 0;
    if (capacity <= module.size()) return capacity;
    std::copy_n(module.c_str(), module.size() + 1, out);
    return DWORD(module.size());
}
HMODULE load(const wchar_t* path) {
    paths.emplace_back(path);
    return paths.back() == missing ? nullptr : GetModuleHandleW(nullptr);
}
}

#define GetModuleFileNameW libraries::path
#define LoadLibraryW libraries::load
#include "common/rt64_dynamic_libraries.cpp"
#undef LoadLibraryW
#undef GetModuleFileNameW

namespace libraries {
using RT64::DynamicLibraries;
enum class SetupResult { Success, DynamicLibrariesNotFound };
SetupResult setup() {
#include "libraries.inc"
    return SetupResult::Success;
}
void run() {
    require(setup() == SetupResult::DynamicLibrariesNotFound && paths.empty(), "Missing module path");
    for (size_t length : {3, 680}) {
        const std::wstring folder = L"C:\\" + std::wstring(length, L'\u03bb') + L"\\";
        module = folder + L"player.exe";
        const std::vector<std::wstring> both{folder + L"dxil.dll", folder + L"dxcompiler.dll"};
        for (const auto& dll : both) {
            paths.clear();
            missing = dll;
            require(setup() == SetupResult::DynamicLibrariesNotFound && !paths.empty() && paths.back() == dll,
                "Missing required DLL did not stop setup");
        }
        paths.clear();
        missing.clear();
        require(setup() == SetupResult::Success && paths == both, "Invalid module-relative DLL paths");
    }
}
}

int main() {
    selection::run();
    libraries::run();
}
