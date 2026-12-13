#pragma once

#include <filesystem>
#include <string>
#include <stdexcept>
#include <windows.h>

namespace cinema {

inline void useLocalStorage(const std::filesystem::path& previous) {
    namespace fs = std::filesystem;
    wchar_t local[32768]{};
    const auto length = GetEnvironmentVariableW(L"LOCALAPPDATA", local, 32768);
    if (!length || length >= 32768 || !fs::path(local).is_absolute())
        throw std::runtime_error("LOCALAPPDATA is unavailable");

    const auto root = fs::path(local) / L"ZvezdaCinema";
    const auto data = root / L"data";
    fs::create_directories(root);
    if (!fs::exists(data)) {
        const auto staging = root / (L"import-" + std::to_wstring(GetCurrentProcessId())
                                     + L"-" + std::to_wstring(GetTickCount64()));
        if (!fs::create_directory(staging))
            throw std::runtime_error("Cannot prepare local storage");
        if (fs::exists(previous / L"screenings.txt")) {
            for (const auto& file : fs::directory_iterator(previous)) {
                const auto name = file.path().filename().wstring();
                if (file.is_regular_file() && (name == L"screenings.txt" || name == L"bookings.txt"
                    || (name.rfind(L"poster-", 0) == 0 && file.path().extension() == L".txt")))
                    fs::copy_file(file.path(), staging / name);
            }
        }
        fs::rename(staging, data);
    }
    if (!fs::is_directory(data) || (!fs::exists(data / L"screenings.txt") && !fs::is_empty(data)))
        throw std::runtime_error("Check local screenings.txt");

    // Keep DataStore's relative paths valid for Windows profiles with Unicode names.
    fs::current_path(root);
}

} // namespace cinema
