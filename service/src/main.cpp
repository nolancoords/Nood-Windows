// Windows service entry point. Currently starts, idles and stops; it changes nothing.
#include <windows.h>

namespace {
wchar_t kName[] = L"NoodService";
SERVICE_STATUS_HANDLE g_handle = nullptr;
HANDLE g_stop = nullptr;

void Report(DWORD state) {
    SERVICE_STATUS s{};
    s.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    s.dwCurrentState = state;
    s.dwControlsAccepted = state == SERVICE_RUNNING ? SERVICE_ACCEPT_STOP : 0;
    SetServiceStatus(g_handle, &s);
}

void WINAPI Control(DWORD code) {
    if (code == SERVICE_CONTROL_STOP) SetEvent(g_stop);
}

void WINAPI ServiceMain(DWORD, LPWSTR*) {
    g_handle = RegisterServiceCtrlHandlerW(kName, Control);
    if (!g_handle) return;
    g_stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!g_stop) { Report(SERVICE_STOPPED); return; }
    Report(SERVICE_RUNNING);
    while (WaitForSingleObject(g_stop, 30'000) == WAIT_TIMEOUT) {
        // TODO: read clocks -> core -> apply or clear policy
    }
    CloseHandle(g_stop);
    Report(SERVICE_STOPPED);
}
}  // namespace

int wmain() {
    SERVICE_TABLE_ENTRYW table[] = {{kName, ServiceMain}, {nullptr, nullptr}};
    return StartServiceCtrlDispatcherW(table) ? 0 : 1;
}
