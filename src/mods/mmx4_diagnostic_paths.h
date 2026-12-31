#pragma once
#include <array>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

/* RecompLauncher's data folder for this game, or empty when the game was not
 * started by RecompLauncher. The launcher replaces the program's own folder on
 * every update (on Linux that is the unpacked AppImage's usr/bin), and backs up
 * saves/ on its own, so recordings and startup logs go here instead. */
inline std::filesystem::path mmx4_diagnostic_launcher_data() {
#ifdef _WIN32
    const wchar_t *data=_wgetenv(L"RECOMPLAUNCHER_DATA");
    if(!data || !data[0])return {};
    std::filesystem::path path(data);
#else
    const char *data=std::getenv("RECOMPLAUNCHER_DATA");
    if(!data || !data[0])return {};
    auto path=std::filesystem::u8path(data);
#endif
    return path.is_absolute()?path:std::filesystem::path{};
}

inline std::filesystem::path mmx4_diagnostic_application_directory() {
    if(auto data=mmx4_diagnostic_launcher_data(); !data.empty())return data;
#ifdef _WIN32
    std::array<wchar_t,32768> path{};
    DWORD n=GetModuleFileNameW(nullptr,path.data(),(DWORD)path.size());
    if(!n || n>=path.size())throw std::runtime_error("cannot locate executable");
    return std::filesystem::path(path.data()).parent_path();
#else
    /* AppRun preserves APPIMAGE under RECOMP_APPIMAGE_PATH before unsetting
     * APPIMAGE. The real executable lives inside the read-only temporary mount. */
    const char *appimage=std::getenv("RECOMP_APPIMAGE_PATH");
    if(!appimage || !appimage[0])appimage=std::getenv("APPIMAGE");
    if(appimage && appimage[0]) {
        auto path=std::filesystem::u8path(appimage);
        if(path.is_absolute())return path.parent_path();
    }
    return std::filesystem::read_symlink("/proc/self/exe").parent_path();
#endif
}

/* Where recordings and startup logs go: saves/diagnostics beside the program,
 * or diagnostics/ in RecompLauncher's data folder, outside the saves it backs up. */
inline std::filesystem::path mmx4_diagnostic_folder(const std::filesystem::path& application) {
    return mmx4_diagnostic_launcher_data().empty()
        ? application/"saves"/"diagnostics"
        : application/"diagnostics";
}
