#include "nvs30/config.hpp"
#include "nvs30/log.hpp"
#include <charconv>
#include <cmath>

namespace nvs30 {
namespace {
Config g_config;
constexpr char defaults[] =
    "; Restart the game to apply changes. 1 = on, 0 = off.\r\n"
    "[NVSmooth30]\r\n"
    "; DX11 overlay: press F11 to toggle visibility.\r\n"
    "SM86_ENABLE_OSD=1\r\n"
    "; Experimental NvPresent request. F1-F12 except F11; NONE disables the hotkey.\r\n"
    "SM86_SMOOTH_MOTION=1\r\n"
    "SM86_TOGGLE_KEY=F10\r\n"
    "SM86_ENABLE_D3D11_BRIDGE=1\r\n"
    "SM86_FORCE_VSYNC=0\r\n"
    "SM86_DIAGNOSTICS=0\r\n"
    "SM86_LOW_LATENCY=1\r\n"
    "SM86_HALF_REFRESH_CAP=0\r\n"
    "; Base FPS limit. 0 disables the manual limit.\r\n"
    "SM86_BASE_FPS_CAP=0\r\n"
    "SM86_BRIDGE_LINEARIZE=0\r\n"
    "; Optional full path to NvPresent64.dll. Leave empty for auto-detection.\r\n"
    "SM86_NVPRESENT_PATH=\r\n";

void create_if_missing(const wchar_t* path) {
    HANDLE file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                              CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS)
            logf("[config] Cannot create NVSmooth30.ini (error %lu); trying existing settings or defaults.\n", error);
        return;
    }
    DWORD written{};
    constexpr DWORD size = sizeof(defaults) - 1;
    if (!WriteFile(file, defaults, size, &written, nullptr) || written != size)
        logf("[config] Incomplete write of NVSmooth30.ini.\n");
    CloseHandle(file);
}
}

const Config& config() { return g_config; }

void load_config(HMODULE module) {
    g_config = Config{};
    std::wstring path(32768, L'\0');
    const DWORD n = GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    if (!n || n >= path.size()) {
        logf("[config] Module path unavailable; using defaults.\n");
        return;
    }
    path.resize(n);
    path.resize(path.find_last_of(L"\\/") + 1);
    path += L"NVSmooth30.ini";
    create_if_missing(path.c_str());

    auto read = [&](const wchar_t* key) {
        std::wstring value(32768, L'\0');
        const DWORD length = GetPrivateProfileStringW(L"NVSmooth30", key, L"", value.data(),
                                                      static_cast<DWORD>(value.size()), path.c_str());
        value.resize(length == value.size() - 1 ? 0 : length);
        return value;
    };
    auto flag = [&](const wchar_t* key, bool& target) {
        const auto value = read(key);
        for (auto s : {L"1", L"true", L"yes", L"on"})
            if (!_wcsicmp(value.c_str(), s)) { target = true; return; }
        for (auto s : {L"0", L"false", L"no", L"off"})
            if (!_wcsicmp(value.c_str(), s)) { target = false; return; }
    };
    flag(L"SM86_ENABLE_OSD", g_config.enable_osd);
    flag(L"SM86_SMOOTH_MOTION", g_config.smooth_motion);
    const auto key = read(L"SM86_TOGGLE_KEY");
    if (!_wcsicmp(key.c_str(), L"NONE")) g_config.toggle_key = 0;
    for (int i = 1; i <= 12; ++i) {
        if (i != 11 && !_wcsicmp(key.c_str(), (L"F" + std::to_wstring(i)).c_str()))
            g_config.toggle_key = VK_F1 + i - 1;
    }
    flag(L"SM86_ENABLE_D3D11_BRIDGE", g_config.enable_d3d11_bridge);
    flag(L"SM86_FORCE_VSYNC", g_config.force_vsync);
    flag(L"SM86_DIAGNOSTICS", g_config.diagnostics);
    flag(L"SM86_LOW_LATENCY", g_config.low_latency);
    flag(L"SM86_HALF_REFRESH_CAP", g_config.half_refresh_cap);
    flag(L"SM86_BRIDGE_LINEARIZE", g_config.bridge_linearize);
    g_config.nvpresent_path = read(L"SM86_NVPRESENT_PATH");

    const auto cap = read(L"SM86_BASE_FPS_CAP");
    if (!cap.empty() && cap.find_first_not_of(L"0123456789.") == std::wstring::npos) {
        std::string text;
        for (wchar_t digit : cap) text.push_back(static_cast<char>(digit));
        float fps{};
        const auto end = text.data() + text.size();
        const auto parsed = std::from_chars(text.data(), end, fps);
        if (parsed.ec == std::errc{} && parsed.ptr == end && std::isfinite(fps))
            g_config.base_fps_cap = fps;
    }
}
}
