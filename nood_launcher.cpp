#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

static std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

static void load_env(const fs::path& file) {
    std::ifstream input(file);
    std::string line;
    while (std::getline(input, line)) {
        line = trim(line);
        if (line.empty() || line.front() == '#') continue;
        if (line.rfind("export ", 0) == 0) line = trim(line.substr(7));
        const auto equals = line.find('=');
        if (equals == std::string::npos) continue;
        const auto key = trim(line.substr(0, equals));
        auto value = trim(line.substr(equals + 1));
        if (value.size() >= 2 && ((value.front() == '"' && value.back() == '"') ||
                                  (value.front() == '\'' && value.back() == '\''))) {
            value = value.substr(1, value.size() - 2);
        }
        if (!key.empty()) SetEnvironmentVariableA(key.c_str(), value.c_str());
    }
}

static bool start_process(const std::wstring& command, const fs::path& cwd,
                          bool separate_console, DWORD* exit_code = nullptr) {
    std::wstring mutable_command = command;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    const DWORD flags = separate_console ? CREATE_NEW_CONSOLE : 0;
    if (!CreateProcessW(nullptr, mutable_command.data(), nullptr, nullptr, FALSE, flags,
                        nullptr, cwd.c_str(), &startup, &process)) {
        std::wcerr << L"Could not start: " << command << L" (Windows error "
                   << GetLastError() << L")\n";
        return false;
    }
    CloseHandle(process.hThread);
    if (exit_code) {
        WaitForSingleObject(process.hProcess, INFINITE);
        GetExitCodeProcess(process.hProcess, exit_code);
    }
    CloseHandle(process.hProcess);
    return true;
}

int wmain() {
    wchar_t executable[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
    if (length == 0 || length == MAX_PATH) {
        std::wcerr << L"Could not determine nood.exe location.\n";
        return 1;
    }
    const fs::path root = fs::path(executable).parent_path();
    const fs::path server = root / L"server";
    const fs::path app_dir = root / L"build-mingw" / L"app";
    const fs::path app = app_dir / L"nood_app.exe";

    load_env(server / L".env");
    std::wcout << L"Starting the Nood server...\n";
    if (!start_process(L"python -m uvicorn server:app --reload --port 8000",
                       server, true)) return 1;

    std::wcout << L"Building the Nood app...\n";
    DWORD build_exit = 1;
    if (!start_process(L"cmake --build build-mingw --target nood_app --config Release",
                       root, false, &build_exit) || build_exit != 0) {
        std::wcerr << L"Build failed. The server console remains open.\n";
        return build_exit ? static_cast<int>(build_exit) : 1;
    }

    std::wcout << L"Launching the Nood app...\n";
    if (!start_process(L"nood_app.exe", app_dir, false)) return 1;
    return 0;
}
