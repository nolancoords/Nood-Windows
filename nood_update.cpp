#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <filesystem>
#include <cstdlib>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

bool run_installer(const fs::path& installer, DWORD* exit_code) {
    std::wstring command = L"\"" + installer.wstring() +
        L"\" /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /CLOSEAPPLICATIONS";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(installer.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, installer.parent_path().c_str(), &startup, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    const BOOL got_exit_code = GetExitCodeProcess(process.hProcess, exit_code);
    CloseHandle(process.hProcess);
    return got_exit_code != FALSE;
}

bool launch(const fs::path& executable) {
    std::wstring command = L"\"" + executable.wstring() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, executable.parent_path().c_str(), &startup, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

void remove_helper_on_reboot() {
    std::vector<wchar_t> path(32768);
    const DWORD length = GetModuleFileNameW(nullptr, path.data(),
                                             static_cast<DWORD>(path.size()));
    if (length && length < path.size()) {
        MoveFileExW(path.data(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    }
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    int count = 0;
    LPWSTR* arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!arguments || count != 4) {
        if (arguments) LocalFree(arguments);
        return 2;
    }

    const DWORD parent_pid = wcstoul(arguments[1], nullptr, 10);
    const fs::path installer(arguments[2]);
    const fs::path install_directory(arguments[3]);
    LocalFree(arguments);

    HANDLE parent = OpenProcess(SYNCHRONIZE, FALSE, parent_pid);
    if (parent) {
        WaitForSingleObject(parent, INFINITE);
        CloseHandle(parent);
    }

    DWORD exit_code = 1;
    if (!run_installer(installer, &exit_code) || exit_code != 0) {
        MessageBoxW(nullptr, L"Nood could not install the update. Try running the installer again.",
                    L"Nood update", MB_OK | MB_ICONERROR);
        DeleteFileW(installer.c_str());
        remove_helper_on_reboot();
        return exit_code ? static_cast<int>(exit_code) : 1;
    }

    const bool restarted = launch(install_directory / L"nood.exe");
    DeleteFileW(installer.c_str());
    remove_helper_on_reboot();
    if (!restarted) {
        MessageBoxW(nullptr, L"The update was installed, but Nood could not be restarted.",
                    L"Nood update", MB_OK | MB_ICONWARNING);
    }
    return restarted ? 0 : 1;
}
