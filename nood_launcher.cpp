#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;

#ifndef NOOD_VERSION
#define NOOD_VERSION "0.1.0"
#endif

namespace {

constexpr wchar_t kReleaseApi[] =
    L"https://api.github.com/repos/nolancoords/Nood-Windows/releases/latest";

std::wstring widen(const std::string& value) {
    if (value.empty()) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.data(),
                                         static_cast<int>(value.size()), nullptr, 0);
    if (size <= 0) return {};
    std::wstring result(static_cast<size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()),
                        result.data(), size);
    return result;
}

bool http_get(const std::wstring& url, std::string* response_body,
              const fs::path& output_file = {}) {
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = static_cast<DWORD>(-1);
    parts.dwHostNameLength = static_cast<DWORD>(-1);
    parts.dwUrlPathLength = static_cast<DWORD>(-1);
    parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts)) return false;

    const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
    if (parts.dwExtraInfoLength) {
        path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
    }

    HINTERNET session = WinHttpOpen(L"NoodLauncher/1.0",
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) return false;
    WinHttpSetTimeouts(session, 1000, 1000, 2000, 5000);

    HINTERNET connection = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
    HINTERNET request = connection
        ? WinHttpOpenRequest(connection, L"GET", path.c_str(), nullptr,
                             WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                             parts.nScheme == INTERNET_SCHEME_HTTPS
                                 ? WINHTTP_FLAG_SECURE : 0)
        : nullptr;
    bool ok = false;
    HANDLE file = INVALID_HANDLE_VALUE;
    if (request && WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                                      WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(request, nullptr)) {
        DWORD status = 0;
        DWORD status_size = sizeof(status);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size,
                                WINHTTP_NO_HEADER_INDEX) && status == HTTP_STATUS_OK) {
            if (!output_file.empty()) {
                file = CreateFileW(output_file.c_str(), GENERIC_WRITE, 0, nullptr,
                                   CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY, nullptr);
                if (file == INVALID_HANDLE_VALUE) {
                    if (request) WinHttpCloseHandle(request);
                    if (connection) WinHttpCloseHandle(connection);
                    WinHttpCloseHandle(session);
                    return false;
                }
            }

            ok = true;
            DWORD available = 0;
            std::vector<char> buffer(64 * 1024);
            while (ok) {
                if (!WinHttpQueryDataAvailable(request, &available)) {
                    ok = false;
                    break;
                }
                if (!available) break;
                DWORD read = 0;
                const DWORD amount = static_cast<DWORD>(
                    (std::min)(buffer.size(), static_cast<size_t>(available)));
                if (!WinHttpReadData(request, buffer.data(), amount, &read) || read == 0) {
                    ok = false;
                    break;
                }
                if (file != INVALID_HANDLE_VALUE) {
                    DWORD written = 0;
                    if (!WriteFile(file, buffer.data(), read, &written, nullptr) ||
                        written != read) {
                        ok = false;
                    }
                } else if (response_body) {
                    response_body->append(buffer.data(), read);
                }
            }
        }
    }
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (!ok && !output_file.empty()) DeleteFileW(output_file.c_str());
    return ok;
}

std::string json_string(const std::string& json, const std::string& key,
                        size_t start = 0) {
    const std::string search = "\"" + key + "\"";
    size_t position = json.find(search, start);
    if (position == std::string::npos) return {};
    position = json.find(':', position + search.size());
    if (position == std::string::npos) return {};
    position = json.find('"', position + 1);
    if (position == std::string::npos) return {};

    std::string value;
    for (++position; position < json.size(); ++position) {
        const char ch = json[position];
        if (ch == '"') return value;
        if (ch == '\\' && position + 1 < json.size()) {
            const char escaped = json[++position];
            value.push_back(escaped == '/' ? '/' : escaped);
        } else {
            value.push_back(ch);
        }
    }
    return {};
}

std::string installer_url(const std::string& json) {
    size_t position = 0;
    while ((position = json.find("\"browser_download_url\"", position)) !=
           std::string::npos) {
        const std::string url = json_string(json, "browser_download_url", position);
        constexpr char suffix[] = "NoodSetup.exe";
        constexpr size_t suffix_size = sizeof(suffix) - 1;
        if (url.size() >= suffix_size &&
            url.compare(url.size() - suffix_size, suffix_size, suffix) == 0) {
            return url;
        }
        position += 22;
    }
    return {};
}

std::vector<unsigned long long> version_parts(std::string version) {
    if (!version.empty() && (version.front() == 'v' || version.front() == 'V')) {
        version.erase(version.begin());
    }
    std::vector<unsigned long long> parts;
    size_t position = 0;
    while (position < version.size()) {
        const size_t end = version.find('.', position);
        const std::string part = version.substr(
            position, end == std::string::npos ? std::string::npos : end - position);
        if (part.empty() || part.find_first_not_of("0123456789") != std::string::npos) {
            return {};
        }
        unsigned long long number = 0;
        const auto result = std::from_chars(part.data(), part.data() + part.size(), number);
        if (result.ec != std::errc{} || result.ptr != part.data() + part.size()) return {};
        parts.push_back(number);
        if (end == std::string::npos) break;
        position = end + 1;
    }
    return parts;
}

bool newer_version(const std::string& remote, const std::string& local) {
    auto latest = version_parts(remote);
    auto current = version_parts(local);
    if (latest.empty() || current.empty()) return false;
    const size_t count = (std::max)(latest.size(), current.size());
    latest.resize(count, 0);
    current.resize(count, 0);
    return latest > current;
}

void load_env(const fs::path& file) {
    std::ifstream input(file);
    std::string line;
    while (std::getline(input, line)) {
        if (line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        const size_t first = line.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) continue;
        line = line.substr(first);
        if (line.front() == '#') continue;
        const size_t equals = line.find('=');
        if (equals == std::string::npos) continue;
        std::string key = line.substr(0, equals);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) {
            key.pop_back();
        }
        size_t value_start = line.find_first_not_of(" \t", equals + 1);
        std::string value = value_start == std::string::npos
            ? std::string() : line.substr(value_start);
        while (!value.empty() && (value.back() == ' ' || value.back() == '\t' ||
                                  value.back() == '\r')) {
            value.pop_back();
        }
        if (value.size() >= 2 &&
            ((value.front() == '"' && value.back() == '"') ||
             (value.front() == '\'' && value.back() == '\''))) {
            value = value.substr(1, value.size() - 2);
        }
        if (key == "NOOD_SERVER") {
            const std::wstring wide_value = widen(value);
            SetEnvironmentVariableW(L"NOOD_SERVER", wide_value.c_str());
        }
    }
}

bool server_configured() {
    wchar_t value[2048]{};
    const DWORD length = GetEnvironmentVariableW(L"NOOD_SERVER", value,
                                                  static_cast<DWORD>(std::size(value)));
    if (!length || length >= std::size(value)) return false;
    const std::wstring configured(value, length);
    return configured.find(L"your-api.example.com") == std::wstring::npos &&
           configured.find(L"configure-your-api") == std::wstring::npos;
}

bool launch_process(const fs::path& executable, const std::wstring& arguments,
                    const fs::path& working_directory) {
    std::wstring command = L"\"" + executable.wstring() + L"\"";
    if (!arguments.empty()) command += L" " + arguments;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, 0,
                        nullptr, working_directory.c_str(), &startup, &process)) {
        return false;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}

bool queue_update(const fs::path& root, const std::string& download_url) {
    wchar_t temp_directory[MAX_PATH]{};
    const DWORD temp_length = GetTempPathW(MAX_PATH, temp_directory);
    if (!temp_length || temp_length >= MAX_PATH) return false;
    wchar_t temp_name[MAX_PATH]{};
    if (!GetTempFileNameW(temp_directory, L"nud", 0, temp_name)) return false;
    const fs::path placeholder(temp_name);
    DeleteFileW(placeholder.c_str());
    fs::path helper_copy = placeholder;
    helper_copy.replace_extension(L".exe");

    fs::path installer = fs::path(temp_directory) /
        (L"NoodSetup-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
         std::to_wstring(GetTickCount64()) + L".exe");

    const std::wstring url = widen(download_url);
    if (url.empty() || !http_get(url, nullptr, installer)) return false;
    if (!CopyFileW((root / L"nood_update.exe").c_str(), helper_copy.c_str(), TRUE)) {
        DeleteFileW(installer.c_str());
        return false;
    }

    const std::wstring arguments = std::to_wstring(GetCurrentProcessId()) +
                                   L" \"" + installer.wstring() + L"\" \"" +
                                   root.wstring() + L"\"";
    if (!launch_process(helper_copy, arguments, fs::path(temp_directory))) {
        DeleteFileW(helper_copy.c_str());
        DeleteFileW(installer.c_str());
        return false;
    }
    return true;
}

void check_for_update(const fs::path& root) {
    std::string release;
    if (!http_get(kReleaseApi, &release)) return;
    const std::string latest = json_string(release, "tag_name");
    if (!newer_version(latest, NOOD_VERSION)) return;

    const std::string url = installer_url(release);
    if (url.empty()) return;
    const std::wstring message = L"Nood " + widen(latest) +
        L" is available. Download and install it now?";
    if (MessageBoxW(nullptr, message.c_str(), L"Nood update",
                    MB_YESNO | MB_ICONINFORMATION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    if (queue_update(root, url)) {
        ExitProcess(0);
    }
    MessageBoxW(nullptr, L"The update could not be downloaded or started.",
                L"Nood update", MB_OK | MB_ICONERROR);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    std::vector<wchar_t> executable(32768);
    const DWORD length = GetModuleFileNameW(nullptr, executable.data(),
                                             static_cast<DWORD>(executable.size()));
    if (!length || length >= executable.size()) {
        MessageBoxW(nullptr, L"Could not determine the Nood install location.",
                    L"Nood", MB_OK | MB_ICONERROR);
        return 1;
    }
    const fs::path root = fs::path(executable.data()).parent_path();
    load_env(root / L"nood.env");

    if (!server_configured()) {
        const int choice = MessageBoxW(
            nullptr,
            L"The hosted sign-in service is not configured yet.\n\n"
            L"Set NOOD_SERVER in nood.env before signing in. Continue to open Nood?",
            L"Nood setup", MB_YESNO | MB_ICONWARNING);
        if (choice != IDYES) return 0;
    }

    check_for_update(root);
    const fs::path app = root / L"nood_app.exe";
    if (!fs::exists(app)) {
        MessageBoxW(nullptr, L"Nood is not installed correctly. Reinstall it from GitHub.",
                    L"Nood", MB_OK | MB_ICONERROR);
        return 1;
    }
    if (!launch_process(app, L"", root)) {
        MessageBoxW(nullptr, L"Could not start the Nood app.",
                    L"Nood", MB_OK | MB_ICONERROR);
        return 1;
    }
    return 0;
}
