// =============================================================================
// Altair CLI Installer
// Scriptable Windows installer/uninstaller for the Altair build system.
// =============================================================================

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>

#include "installer_safety.h"
#include "installer_version_generated.h"

namespace {

const wchar_t* kInstallerVersion = ALTAIR_INSTALLER_VERSION;

const wchar_t* kUninstallSubKeyUser =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Altair";
const wchar_t* kUninstallSubKeyMachine =
    L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\Altair";

const wchar_t* kDisplayName = L"Altair Build System";
const wchar_t* kPublisher = L"Muhammad Tahmid Ahnaf";

struct CliOptions {
    bool perUser = false;
    bool noPath = false;
    bool noRegistry = false;
    bool uninstall = false;
    bool verify = false;
    bool showHelp = false;
    bool showVersion = false;
    std::wstring installDir;
    std::wstring payloadPath;
};

struct PayloadBuffer {
    const BYTE* data = nullptr;
    size_t size = 0;
    std::wstring source;
    std::vector<BYTE> storage;
};

// ---------------------------------------------------------------------------
// Console output and error text
// ---------------------------------------------------------------------------

void WriteText(bool toStderr, const std::wstring& text) {
    if (text.empty()) return;
    HANDLE h = GetStdHandle(toStderr ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    if (h == nullptr || h == INVALID_HANDLE_VALUE) return;

    const int needed = WideCharToMultiByte(CP_UTF8, 0, text.c_str(),
                                           static_cast<int>(text.size()),
                                           nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return;
    std::string utf8(static_cast<size_t>(needed), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                            &utf8[0], needed, nullptr, nullptr) <= 0) {
        return;
    }

    size_t offset = 0;
    while (offset < utf8.size()) {
        DWORD written = 0;
        if (!WriteFile(h, utf8.data() + offset,
                       static_cast<DWORD>(utf8.size() - offset),
                       &written, nullptr) || written == 0) {
            break;
        }
        offset += written;
    }
}

void WriteOut(const std::wstring& text) { WriteText(false, text); }
void WriteErr(const std::wstring& text) { WriteText(true, text); }

std::wstring Win32ErrorMessage(DWORD err) {
    wchar_t* msg = nullptr;
    std::wstring detail = L"Win32 error " + std::to_wstring(err);
    if (FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                           FORMAT_MESSAGE_IGNORE_INSERTS,
                       nullptr, err, 0, reinterpret_cast<LPWSTR>(&msg), 0,
                       nullptr) && msg) {
        detail = msg;
        while (!detail.empty() &&
               (detail.back() == L'\r' || detail.back() == L'\n' ||
                detail.back() == L' ')) {
            detail.pop_back();
        }
        LocalFree(msg);
    }
    return detail;
}

// ---------------------------------------------------------------------------
// Help and payload
// ---------------------------------------------------------------------------

void PrintHelp() {
    WriteOut(
        std::wstring(L"Altair Setup CLI ") + kInstallerVersion + L"\n"
        L"Usage:\n"
        L"  AltairSetupCLI_x86_64 [action] [options]\n\n"
        L"Actions:\n"
        L"  (default)                Install Altair\n"
        L"  --uninstall              Uninstall Altair\n"
        L"  --verify, --check-payload\n"
        L"                           Validate the installer payload and exit\n"
        L"  --version, -V            Print the installer version and exit\n"
        L"  --help, -h               Show this help text and exit\n\n"
        L"Options:\n"
        L"  --dir, -d <path>         Installation directory\n"
        L"                           (default: %ProgramFiles%\\Altair, or\n"
        L"                           %LOCALAPPDATA%\\Programs\\Altair with --per-user)\n"
        L"  --per-user               Install or uninstall for the current user without elevation\n"
        L"  --no-path                Do not add Altair to PATH (install only)\n"
        L"  --no-registry            Do not register Altair in Apps & Features (install only)\n"
        L"  --payload, -p <file>     Use a standalone NRQB payload file instead of\n"
        L"                           the payload embedded in this executable\n\n"
        L"Exit codes: 0 success, 1 failure, 2 invalid arguments\n");
}

bool LoadPayloadBuffer(const std::wstring& filePath, PayloadBuffer& out,
                       std::wstring& outError) {
    out = PayloadBuffer{};
    outError.clear();

    if (!filePath.empty()) {
        const std::wstring openPath = altair::installer::ToExtendedPath(filePath);
        HANDLE hFile = CreateFileW(openPath.c_str(), GENERIC_READ,
                                   FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                   FILE_ATTRIBUTE_NORMAL, nullptr);
        if (hFile == INVALID_HANDLE_VALUE) {
            outError = L"Could not open payload file '" + filePath + L"': " +
                       Win32ErrorMessage(GetLastError());
            return false;
        }

        LARGE_INTEGER fileSize = {};
        if (!GetFileSizeEx(hFile, &fileSize) || fileSize.QuadPart <= 0 ||
            static_cast<unsigned long long>(fileSize.QuadPart) >
                8ull * 1024ull * 1024ull * 1024ull ||
            static_cast<unsigned long long>(fileSize.QuadPart) >
                static_cast<unsigned long long>(SIZE_MAX)) {
            CloseHandle(hFile);
            outError = L"Payload file is empty, unreadable, or too large: " + filePath;
            return false;
        }

        out.storage.resize(static_cast<size_t>(fileSize.QuadPart));
        size_t totalRead = 0;
        while (totalRead < out.storage.size()) {
            const DWORD chunk = static_cast<DWORD>(std::min<size_t>(
                out.storage.size() - totalRead, 16u * 1024u * 1024u));
            DWORD readNow = 0;
            if (!ReadFile(hFile, out.storage.data() + totalRead, chunk, &readNow,
                          nullptr) || readNow == 0) {
                CloseHandle(hFile);
                out.storage.clear();
                outError = L"Failed while reading payload file: " + filePath;
                return false;
            }
            totalRead += readNow;
        }
        CloseHandle(hFile);
        out.data = out.storage.data();
        out.size = out.storage.size();
        out.source = filePath;
        return true;
    }

    HMODULE hModule = GetModuleHandleW(nullptr);
    HRSRC hRes = FindResourceW(hModule, MAKEINTRESOURCEW(100), RT_RCDATA);
    if (!hRes) {
        outError = L"This installer executable does not contain an embedded payload resource.";
        return false;
    }
    HGLOBAL hGlobal = LoadResource(hModule, hRes);
    const DWORD dataSize = SizeofResource(hModule, hRes);
    const BYTE* pData =
        hGlobal ? static_cast<const BYTE*>(LockResource(hGlobal)) : nullptr;
    if (!pData || dataSize == 0) {
        outError = L"Could not access the embedded installer payload resource.";
        return false;
    }
    out.data = pData;
    out.size = static_cast<size_t>(dataSize);
    out.source = L"embedded resource";
    return true;
}

// ---------------------------------------------------------------------------
// Paths, registry, and elevation
// ---------------------------------------------------------------------------

std::wstring GetEnvVar(const wchar_t* name) {
    const DWORD needed = GetEnvironmentVariableW(name, nullptr, 0);
    if (needed == 0) return {};
    std::vector<wchar_t> buf(static_cast<size_t>(needed), L'\0');
    const DWORD written = GetEnvironmentVariableW(name, buf.data(), needed);
    if (written == 0 || written >= needed) return {};
    return std::wstring(buf.data(), written);
}

bool GetSpecialFolder(int csidl, std::wstring& out) {
    wchar_t buf[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, csidl, nullptr, SHGFP_TYPE_CURRENT, buf)) &&
        buf[0] != L'\0') {
        out = buf;
        return true;
    }
    return false;
}

bool GetDefaultInstallDir(bool perUser, std::wstring& out, std::wstring& outError) {
    out.clear();
    outError.clear();
    if (perUser) {
        std::wstring base;
        if (!GetSpecialFolder(CSIDL_LOCAL_APPDATA, base)) {
            base = GetEnvVar(L"LOCALAPPDATA");
        }
        if (base.empty()) {
            outError = L"Could not determine the current user's LocalAppData directory.";
            return false;
        }
        out = base + L"\\Programs\\Altair";
    } else {
        std::wstring base;
        if (!GetSpecialFolder(CSIDL_PROGRAM_FILES, base)) {
            base = GetEnvVar(L"ProgramFiles");
        }
        if (base.empty()) {
            outError = L"Could not determine the system Program Files directory.";
            return false;
        }
        out = base + L"\\Altair";
    }
    return true;
}

std::wstring ReadInstallLocationFromHive(HKEY hRoot, const wchar_t* subKey) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(hRoot, subKey, 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return {};
    DWORD type = 0;
    DWORD cbData = 0;
    LSTATUS st = RegQueryValueExW(hKey, L"InstallLocation", nullptr, &type,
                                  nullptr, &cbData);
    if (st != ERROR_SUCCESS || cbData == 0 ||
        (type != REG_SZ && type != REG_EXPAND_SZ)) {
        RegCloseKey(hKey);
        return {};
    }
    std::vector<wchar_t> buf(cbData / sizeof(wchar_t) + 2, L'\0');
    st = RegQueryValueExW(hKey, L"InstallLocation", nullptr, &type,
                          reinterpret_cast<LPBYTE>(buf.data()), &cbData);
    RegCloseKey(hKey);
    if (st != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ))
        return {};
    return std::wstring(buf.data(), wcsnlen(buf.data(), buf.size()));
}

bool SetRegistryString(HKEY hKey, const wchar_t* name, const std::wstring& value,
                       std::wstring& outError) {
    const LSTATUS st = RegSetValueExW(
        hKey, name, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()),
        static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    if (st != ERROR_SUCCESS) {
        outError = std::wstring(L"Failed to write registry value '") + name +
                   L"': " + Win32ErrorMessage(static_cast<DWORD>(st));
        return false;
    }
    return true;
}

bool SetRegistryDword(HKEY hKey, const wchar_t* name, DWORD value,
                      std::wstring& outError) {
    const LSTATUS st = RegSetValueExW(
        hKey, name, 0, REG_DWORD,
        reinterpret_cast<const BYTE*>(&value), sizeof(value));
    if (st != ERROR_SUCCESS) {
        outError = std::wstring(L"Failed to write registry value '") + name +
                   L"': " + Win32ErrorMessage(static_cast<DWORD>(st));
        return false;
    }
    return true;
}

bool RegisterUninstallEntry(const std::wstring& installDir, bool perUser,
                            uint64_t payloadBytes, std::wstring& outError) {
    outError.clear();
    HKEY hRoot = perUser ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
    const wchar_t* subKey = perUser ? kUninstallSubKeyUser : kUninstallSubKeyMachine;

    HKEY hKey = nullptr;
    const LSTATUS openStatus = RegCreateKeyExW(
        hRoot, subKey, 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr,
        &hKey, nullptr);
    if (openStatus != ERROR_SUCCESS) {
        outError = std::wstring(L"Could not open the uninstall registry key: ") +
                   Win32ErrorMessage(static_cast<DWORD>(openStatus));
        return false;
    }

    const std::wstring displayIcon = installDir + L"\\uninstall.exe,0";
    const std::wstring uninstallString = L"\"" + installDir + L"\\uninstall.exe\"";
    uint64_t sizeKb = (payloadBytes + 1023ull) / 1024ull;
    if (sizeKb == 0) sizeKb = 1;
    const DWORD estimatedSize =
        static_cast<DWORD>(std::min<uint64_t>(sizeKb, 0xFFFFFFFFull));

    bool ok = true;
    ok = ok && SetRegistryString(hKey, L"DisplayName", kDisplayName, outError);
    ok = ok && SetRegistryString(hKey, L"DisplayVersion", kInstallerVersion, outError);
    ok = ok && SetRegistryString(hKey, L"Publisher", kPublisher, outError);
    ok = ok && SetRegistryString(hKey, L"DisplayIcon", displayIcon, outError);
    ok = ok && SetRegistryString(hKey, L"InstallLocation", installDir, outError);
    ok = ok && SetRegistryString(hKey, L"UninstallString", uninstallString, outError);
    ok = ok && SetRegistryDword(hKey, L"NoModify", 1, outError);
    ok = ok && SetRegistryDword(hKey, L"NoRepair", 1, outError);
    ok = ok && SetRegistryDword(hKey, L"EstimatedSize", estimatedSize, outError);
    RegCloseKey(hKey);
    return ok;
}

bool DeleteRegistryKeyIfExists(HKEY hRoot, const wchar_t* subKey,
                               std::wstring& outError) {
    const LSTATUS st = RegDeleteKeyW(hRoot, subKey);
    if (st == ERROR_SUCCESS || st == ERROR_FILE_NOT_FOUND) return true;
    outError = std::wstring(L"Failed to remove registry key '") + subKey +
               L"': " + Win32ErrorMessage(static_cast<DWORD>(st));
    return false;
}

bool IsElevated() {
    BOOL elevated = FALSE;
    HANDLE token = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        TOKEN_ELEVATION elev = {};
        DWORD cbSize = sizeof(elev);
        if (GetTokenInformation(token, TokenElevation, &elev, cbSize, &cbSize))
            elevated = elev.TokenIsElevated;
        CloseHandle(token);
    }
    return elevated != FALSE;
}

std::wstring QuoteCommandLineArg(const std::wstring& arg) {
    if (!arg.empty() && arg.find_first_of(L" \t\n\v\"") == std::wstring::npos) {
        return arg;
    }
    std::wstring out = L"\"";
    size_t backslashes = 0;
    for (wchar_t ch : arg) {
        if (ch == L'\\') {
            ++backslashes;
        } else if (ch == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'"');
            backslashes = 0;
        } else {
            out.append(backslashes, L'\\');
            out.push_back(ch);
            backslashes = 0;
        }
    }
    out.append(backslashes * 2, L'\\');
    out.push_back(L'"');
    return out;
}

bool RelaunchElevatedAndWait(int argc, wchar_t** argv, DWORD& outExitCode,
                             std::wstring& outError) {
    outExitCode = 1;
    outError.clear();

    const std::wstring exePath = altair::installer::GetCurrentExecutablePath();
    if (exePath.empty()) {
        outError = L"Could not determine the installer executable path.";
        return false;
    }

    std::wstring parameters;
    for (int i = 1; i < argc; ++i) {
        if (!parameters.empty()) parameters.push_back(L' ');
        parameters += QuoteCommandLineArg(argv[i]);
    }

    SHELLEXECUTEINFOW sei = {};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    sei.lpVerb = L"runas";
    sei.lpFile = exePath.c_str();
    sei.lpParameters = parameters.empty() ? nullptr : parameters.c_str();
    sei.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&sei)) {
        const DWORD err = GetLastError();
        if (err == ERROR_CANCELLED) {
            outError = L"Elevation was cancelled or denied.";
        } else {
            outError = L"Could not start the elevated installer: " +
                       Win32ErrorMessage(err);
        }
        return false;
    }
    if (!sei.hProcess) {
        outError = L"The elevated installer process could not be opened.";
        return false;
    }

    WaitForSingleObject(sei.hProcess, INFINITE);
    DWORD exitCode = 1;
    if (!GetExitCodeProcess(sei.hProcess, &exitCode)) {
        outError = L"Could not read the elevated installer exit code: " +
                   Win32ErrorMessage(GetLastError());
        CloseHandle(sei.hProcess);
        return false;
    }
    CloseHandle(sei.hProcess);
    outExitCode = exitCode;
    return true;
}

// ---------------------------------------------------------------------------
// Install / uninstall operations
// ---------------------------------------------------------------------------

bool InstallAltair(const CliOptions& opts, const BYTE* payloadData,
                   size_t payloadSize,
                   const altair::installer::PayloadInfo& payloadInfo) {
    std::wstring requestedDir;
    std::wstring error;
    if (!opts.installDir.empty()) {
        requestedDir = opts.installDir;
    } else if (!GetDefaultInstallDir(opts.perUser, requestedDir, error)) {
        WriteErr(L"error: " + error + L"\n");
        return false;
    }

    std::wstring canonicalRoot;
    if (!altair::installer::ValidateInstallRootDirectory(requestedDir, canonicalRoot,
                                                         error)) {
        WriteErr(L"error: " + error + L"\n");
        return false;
    }

    WriteOut(L"Installing Altair " + std::wstring(kInstallerVersion) + L" to " +
             canonicalRoot + L"...\n");

    auto onProgress = [](uint32_t, uint32_t, const std::wstring& relPath) {
        WriteOut(L"  Extracting " + relPath + L"\n");
    };

    if (!altair::installer::ExtractPayloadToDirectory(
            payloadData, payloadSize, canonicalRoot, onProgress, error)) {
        WriteErr(L"error: " + error + L"\n");
        return false;
    }

    if (!opts.noPath) {
        if (!altair::installer::AddToPathRegistrySafe(canonicalRoot, opts.perUser)) {
            WriteErr(L"error: installation files were extracted, but updating the "
                     L"environment PATH failed.\n");
            return false;
        }
        WriteOut(L"PATH updated (" +
                 std::wstring(opts.perUser ? L"current user" : L"system") +
                 L"): " + canonicalRoot + L"\n");
    }

    if (!opts.noRegistry) {
        if (!RegisterUninstallEntry(canonicalRoot, opts.perUser,
                                    payloadInfo.totalBytes, error)) {
            WriteErr(L"error: installation files were extracted, but registering "
                     L"Altair in Apps & Features failed: " + error + L"\n");
            return false;
        }
        WriteOut(L"Apps & Features entry registered (" +
                 std::wstring(opts.perUser ? L"current user" : L"all users") +
                 L").\n");
    }

    WriteOut(L"Altair " + std::wstring(kInstallerVersion) +
             L" installed successfully.\n");
    return true;
}

bool RemoveSingleFile(const std::wstring& path, std::wstring& outError) {
    const std::wstring extPath = altair::installer::ToExtendedPath(path);
    const DWORD attrs = GetFileAttributesW(extPath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        const DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) return true;
        outError = L"Could not inspect '" + path + L"': " +
                   Win32ErrorMessage(err);
        return false;
    }
    // Never follow reparse points and never remove directories here.
    if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
        (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        return true;
    }
    if ((attrs & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
                  FILE_ATTRIBUTE_SYSTEM)) != 0) {
        SetFileAttributesW(extPath.c_str(), FILE_ATTRIBUTE_NORMAL);
    }
    if (!DeleteFileW(extPath.c_str())) {
        const DWORD err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) return true;
        outError = L"Could not remove '" + path + L"': " +
                   Win32ErrorMessage(err);
        return false;
    }
    return true;
}

bool UninstallAltair(const CliOptions& opts) {
    std::wstring requestedDir;
    std::wstring error;
    if (!opts.installDir.empty()) {
        requestedDir = opts.installDir;
    } else if (!GetDefaultInstallDir(opts.perUser, requestedDir, error)) {
        WriteErr(L"error: " + error + L"\n");
        return false;
    }

    const HKEY scopeRoot = opts.perUser ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
    const wchar_t* scopeSubKey =
        opts.perUser ? kUninstallSubKeyUser : kUninstallSubKeyMachine;

    std::vector<std::wstring> registeredLocations;
    const std::wstring registered = ReadInstallLocationFromHive(scopeRoot, scopeSubKey);
    if (!registered.empty()) registeredLocations.push_back(registered);

    std::wstring canonicalRoot;
    if (!altair::installer::ValidateUninstallDirectory(
            requestedDir, registeredLocations, canonicalRoot, error)) {
        WriteErr(L"error: " + error + L"\n");
        return false;
    }

    WriteOut(L"Uninstalling Altair from " + canonicalRoot + L"...\n");

    // 1. Remove the install root from PATH. System-wide uninstalls run elevated
    //    and clean both machine and user PATH entries; per-user only touches HKCU.
    if (opts.perUser) {
        if (!altair::installer::RemoveFromPathRegistrySafe(canonicalRoot, true)) {
            WriteErr(L"error: could not remove Altair from the current user PATH.\n");
            return false;
        }
    } else {
        if (!altair::installer::RemoveFromPathRegistrySafe(canonicalRoot, false) ||
            !altair::installer::RemoveFromPathRegistrySafe(canonicalRoot, true)) {
            WriteErr(L"error: could not remove Altair from the environment PATH.\n");
            return false;
        }
    }
    WriteOut(L"PATH entry removed.\n");

    // 2. Remove Apps & Features registration.
    if (opts.perUser) {
        if (!DeleteRegistryKeyIfExists(HKEY_CURRENT_USER, kUninstallSubKeyUser,
                                       error)) {
            WriteErr(L"error: " + error + L"\n");
            return false;
        }
    } else {
        if (!DeleteRegistryKeyIfExists(HKEY_LOCAL_MACHINE, kUninstallSubKeyMachine,
                                       error) ||
            !DeleteRegistryKeyIfExists(HKEY_CURRENT_USER, kUninstallSubKeyUser,
                                       error)) {
            WriteErr(L"error: " + error + L"\n");
            return false;
        }
    }
    WriteOut(L"Apps & Features entry removed.\n");

    // 3. Remove only Altair's flat-layout files. Never touch unrelated files.
    for (const wchar_t* fileName : {L"altair.exe", L"README.md", L"LICENSE",
                                    L"SHA256SUMS.txt", L"uninstall.exe"}) {
        const std::wstring filePath = canonicalRoot + L"\\" + fileName;
        if (!RemoveSingleFile(filePath, error)) {
            WriteErr(L"error: " + error + L"\n");
            return false;
        }
    }

    bool dirGone = false;
    if (altair::installer::RemoveDirectoryIfEmptyNoReparse(canonicalRoot)) {
        dirGone = true;
    } else {
        const DWORD attrs = GetFileAttributesW(
            altair::installer::ToExtendedPath(canonicalRoot).c_str());
        if (attrs == INVALID_FILE_ATTRIBUTES &&
            GetLastError() == ERROR_FILE_NOT_FOUND) {
            dirGone = true;
        }
    }

    if (dirGone) {
        WriteOut(L"Removed " + canonicalRoot + L".\n");
    } else {
        WriteOut(L"Other files remain in " + canonicalRoot +
                 L"; the directory was kept.\n");
    }

    WriteOut(L"Altair uninstalled successfully.\n");
    return true;
}

// ---------------------------------------------------------------------------
// Command-line parsing
// ---------------------------------------------------------------------------

bool ParseArgs(int argc, wchar_t** argv, CliOptions& opts, std::wstring& outError) {
    outError.clear();
    for (int i = 1; i < argc; ++i) {
        const std::wstring arg = argv[i];
        if (arg == L"--dir" || arg == L"-d") {
            if (i + 1 >= argc || argv[i + 1][0] == L'\0') {
                outError = arg + L" requires a non-empty directory path.";
                return false;
            }
            opts.installDir = argv[++i];
        } else if (arg == L"--per-user") {
            opts.perUser = true;
        } else if (arg == L"--no-path") {
            opts.noPath = true;
        } else if (arg == L"--no-registry") {
            opts.noRegistry = true;
        } else if (arg == L"--uninstall") {
            opts.uninstall = true;
        } else if (arg == L"--verify" || arg == L"--check-payload") {
            opts.verify = true;
        } else if (arg == L"--version" || arg == L"-V") {
            opts.showVersion = true;
        } else if (arg == L"--help" || arg == L"-h") {
            opts.showHelp = true;
        } else if (arg == L"--payload" || arg == L"-p") {
            if (i + 1 >= argc || argv[i + 1][0] == L'\0') {
                outError = arg + L" requires a non-empty payload file path.";
                return false;
            }
            opts.payloadPath = argv[++i];
        } else {
            outError = L"unexpected argument '" + arg + L"'.";
            return false;
        }
    }

    if (!opts.payloadPath.empty()) {
        const std::wstring absolute =
            altair::installer::CanonicalizePath(opts.payloadPath);
        if (!absolute.empty()) opts.payloadPath = absolute;
    }

    if (opts.verify) {
        if (opts.uninstall || !opts.installDir.empty() || opts.perUser ||
            opts.noPath || opts.noRegistry) {
            outError = L"--verify/--check-payload cannot be combined with install "
                       L"or uninstall options.";
            return false;
        }
    }
    if (opts.uninstall && (opts.noPath || opts.noRegistry)) {
        outError = L"--no-path and --no-registry are install-only options.";
        return false;
    }
    return true;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    CliOptions opts;
    std::wstring parseError;
    if (!ParseArgs(argc, argv, opts, parseError)) {
        WriteErr(L"Altair Setup CLI: " + parseError + L"\n");
        WriteErr(L"Run AltairSetupCLI_x86_64 --help for usage.\n");
        return 2;
    }

    if (opts.showHelp) {
        PrintHelp();
        return 0;
    }
    if (opts.showVersion) {
        WriteOut(std::wstring(L"Altair Setup CLI ") + kInstallerVersion + L"\n");
        return 0;
    }

    if (opts.verify) {
        PayloadBuffer payload;
        std::wstring error;
        if (!LoadPayloadBuffer(opts.payloadPath, payload, error)) {
            WriteErr(L"error: " + error + L"\n");
            return 1;
        }
        altair::installer::PayloadInfo info;
        if (!altair::installer::InspectPayload(payload.data, payload.size, &info,
                                               error)) {
            WriteErr(L"error: " + error + L"\n");
            return 1;
        }
        WriteOut(L"Payload OK (" + payload.source + L"): " +
                 std::to_wstring(info.fileCount) + L" files, " +
                 std::to_wstring(info.totalBytes) + L" bytes\n");
        return 0;
    }

    if (!opts.uninstall) {
        // Validate the payload before prompting for elevation.
        PayloadBuffer payload;
        std::wstring error;
        if (!LoadPayloadBuffer(opts.payloadPath, payload, error)) {
            WriteErr(L"error: " + error + L"\n");
            return 1;
        }
        altair::installer::PayloadInfo info;
        if (!altair::installer::InspectPayload(payload.data, payload.size, &info,
                                               error)) {
            WriteErr(L"error: " + error + L"\n");
            return 1;
        }

        if (!opts.perUser && !IsElevated()) {
            WriteOut(L"Administrator privileges are required. Requesting elevation...\n");
            DWORD childExit = 1;
            if (!RelaunchElevatedAndWait(argc, argv, childExit, error)) {
                WriteErr(L"error: " + error + L"\n");
                return 1;
            }
            return static_cast<int>(childExit);
        }

        return InstallAltair(opts, payload.data, payload.size, info) ? 0 : 1;
    }

    if (!opts.perUser && !IsElevated()) {
        WriteOut(L"Administrator privileges are required. Requesting elevation...\n");
        DWORD childExit = 1;
        std::wstring error;
        if (!RelaunchElevatedAndWait(argc, argv, childExit, error)) {
            WriteErr(L"error: " + error + L"\n");
            return 1;
        }
        return static_cast<int>(childExit);
    }

    return UninstallAltair(opts) ? 0 : 1;
}
