// =============================================================================
// Altair Windows Installer & Uninstaller Safety Primitives
// Shared, unit-testable path validation, reparse-safe deletion, payload
// extraction, and registry PATH manipulation helpers.
// =============================================================================
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

namespace altair::installer {

inline std::wstring ToExtendedPath(const std::wstring& path) {
  if (path.size() < 240) return path;
  if (path.rfind(L"\\\\?\\", 0) == 0 || path.rfind(L"\\\\.\\", 0) == 0) {
    return path;
  }
  if (path.size() >= 3 && std::iswalpha(path[0]) && path[1] == L':' &&
      (path[2] == L'\\' || path[2] == L'/')) {
    return L"\\\\?\\" + path;
  }
  return path;
}

inline std::wstring StripTrailingSeparators(std::wstring path) {
  for (wchar_t& ch : path) {
    if (ch == L'/') ch = L'\\';
  }
  // Keep drive root "X:\" intact so root checks can distinguish it cleanly.
  while (path.size() > 3 && path.back() == L'\\') {
    path.pop_back();
  }
  if (path.size() == 2 && std::iswalpha(path[0]) && path[1] == L':') {
    path.push_back(L'\\');
  }
  return path;
}

inline std::wstring CanonicalizePath(const std::wstring& path) {
  if (path.empty()) return {};
  DWORD needed = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
  if (needed == 0) return {};
  std::vector<wchar_t> buf(static_cast<size_t>(needed) + 1, L'\0');
  DWORD written = GetFullPathNameW(path.c_str(), needed + 1, buf.data(), nullptr);
  if (written == 0 || written > needed) return {};
  std::wstring result(buf.data(), written);
  return StripTrailingSeparators(std::move(result));
}

inline bool EqualsPathInsensitive(const std::wstring& a, const std::wstring& b) {
  if (a.size() != b.size()) return false;
  return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

inline std::wstring GetCurrentExecutablePath() {
  std::vector<wchar_t> buf(MAX_PATH, L'\0');
  for (;;) {
    DWORD len = GetModuleFileNameW(nullptr, buf.data(),
                                   static_cast<DWORD>(buf.size()));
    if (len == 0) return {};
    if (len < buf.size() - 1) {
      return std::wstring(buf.data(), len);
    }
    if (buf.size() >= 32768) return {};
    buf.resize(buf.size() * 2, L'\0');
  }
}

inline std::wstring ParentDirectoryOf(const std::wstring& path) {
  std::wstring norm = StripTrailingSeparators(path);
  if (norm.size() <= 3 && norm.size() >= 2 && norm[1] == L':') {
    return {};
  }
  const size_t pos = norm.rfind(L'\\');
  if (pos == std::wstring::npos) return {};
  if (pos == 2 && std::iswalpha(norm[0]) && norm[1] == L':') {
    return norm.substr(0, 3);
  }
  return norm.substr(0, pos);
}

inline bool IsDriveRootOrUncPath(const std::wstring& canonicalPath) {
  if (canonicalPath.empty()) return true;
  if (canonicalPath.rfind(L"\\\\", 0) == 0) return true;
  if (canonicalPath.size() < 3 || !std::iswalpha(canonicalPath[0]) ||
      canonicalPath[1] != L':' || canonicalPath[2] != L'\\') {
    return true;
  }
  // Bare drive root like "C:\"
  if (canonicalPath.size() == 3) return true;
  return false;
}

inline std::wstring GetEnvVarW(const wchar_t* name) {
  DWORD needed = GetEnvironmentVariableW(name, nullptr, 0);
  if (needed == 0) return {};
  std::vector<wchar_t> buf(static_cast<size_t>(needed) + 1, L'\0');
  DWORD written = GetEnvironmentVariableW(name, buf.data(), needed + 1);
  if (written == 0 || written > needed) return {};
  return std::wstring(buf.data(), written);
}

inline bool IsProtectedSystemDirectory(const std::wstring& canonicalPath) {
  if (IsDriveRootOrUncPath(canonicalPath)) return true;

  std::vector<std::wstring> protectedDirs;
  auto addIfSet = [&](const wchar_t* envName, const wchar_t* suffix = nullptr) {
    std::wstring val = GetEnvVarW(envName);
    if (val.empty()) return;
    if (suffix != nullptr && suffix[0] != L'\0') {
      val = StripTrailingSeparators(val) + L"\\" + suffix;
    }
    std::wstring canon = CanonicalizePath(val);
    if (!canon.empty()) protectedDirs.push_back(std::move(canon));
  };

  addIfSet(L"SystemRoot");
  addIfSet(L"SystemRoot", L"System32");
  addIfSet(L"SystemRoot", L"SysWOW64");
  addIfSet(L"ProgramFiles");
  addIfSet(L"ProgramFiles(x86)");
  addIfSet(L"ProgramData");
  addIfSet(L"SystemDrive", L"Users");
  addIfSet(L"USERPROFILE");
  addIfSet(L"USERPROFILE", L"Desktop");
  addIfSet(L"USERPROFILE", L"Documents");
  addIfSet(L"USERPROFILE", L"Downloads");
  addIfSet(L"LOCALAPPDATA");
  addIfSet(L"LOCALAPPDATA", L"Programs");
  addIfSet(L"APPDATA");

  for (const std::wstring& dir : protectedDirs) {
    if (EqualsPathInsensitive(canonicalPath, dir)) return true;
  }
  return false;
}

inline bool IsReparsePointPath(const std::wstring& path) {
  const DWORD attrs = GetFileAttributesW(ToExtendedPath(path).c_str());
  if (attrs == INVALID_FILE_ATTRIBUTES) return false;
  return (attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}

inline bool IsRegularFileNoReparse(const std::wstring& path) {
  const DWORD attrs = GetFileAttributesW(ToExtendedPath(path).c_str());
  if (attrs == INVALID_FILE_ATTRIBUTES) return false;
  if ((attrs & FILE_ATTRIBUTE_DIRECTORY) != 0) return false;
  if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) return false;
  return true;
}

inline bool IsRegularDirNoReparse(const std::wstring& path) {
  const DWORD attrs = GetFileAttributesW(ToExtendedPath(path).c_str());
  if (attrs == INVALID_FILE_ATTRIBUTES) return false;
  if ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) return false;
  if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) return false;
  return true;
}

inline bool IsDirectoryWritable(const std::wstring& dirPath) {
  // Request create-file/create-subdirectory rights only. Do not request
  // FILE_DELETE_CHILD: Administrators hold Modify on C:\Program Files, which
  // grants add-file/add-subdirectory but not FILE_DELETE_CHILD, so including
  // that bit makes an elevated install into Program Files falsely fail.
  HANDLE hDir = CreateFileW(
      ToExtendedPath(dirPath).c_str(), FILE_ADD_FILE | FILE_ADD_SUBDIRECTORY,
      FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
      OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
  if (hDir == INVALID_HANDLE_VALUE) return false;
  CloseHandle(hDir);
  return true;
}

inline bool IsReservedWindowsDeviceName(const std::wstring& segment) {
  const size_t dot = segment.find(L'.');
  std::wstring stem = (dot == std::wstring::npos) ? segment : segment.substr(0, dot);
  while (!stem.empty() && stem.back() == L' ') stem.pop_back();
  if (stem.empty()) return false;
  for (wchar_t& ch : stem) ch = static_cast<wchar_t>(towupper(ch));
  if (stem == L"CON" || stem == L"PRN" || stem == L"AUX" || stem == L"NUL") {
    return true;
  }
  if (stem.size() == 4 &&
      (stem.rfind(L"COM", 0) == 0 || stem.rfind(L"LPT", 0) == 0)) {
    return stem[3] >= L'1' && stem[3] <= L'9';
  }
  return false;
}

// Pure lexical normalization/validation of a payload-relative Windows path.
// Rejects traversal, ADS/drive colons, control and invalid characters, empty
// segments, reserved device names, and components ending in space or dot.
inline bool ValidateRelativePayloadPath(const std::wstring& relPath,
                                        std::wstring& outNormalized,
                                        std::wstring& outError) {
  outNormalized.clear();
  outError.clear();

  if (relPath.empty()) {
    outError = L"Payload entry has an empty relative path.";
    return false;
  }
  if (relPath.find(L'\0') != std::wstring::npos) {
    outError = L"Payload entry path contains an embedded NUL character.";
    return false;
  }
  if (relPath.front() == L'\\' || relPath.front() == L'/') {
    outError = L"Payload entry path must be relative (leading separator rejected).";
    return false;
  }
  for (wchar_t ch : relPath) {
    if (ch < 0x20 || ch == 0x7F) {
      outError = L"Payload entry path contains a control character.";
      return false;
    }
    if (ch == L':') {
      outError = L"Payload entry path contains a forbidden colon (drive/ADS rejected).";
      return false;
    }
    if (ch == L'<' || ch == L'>' || ch == L'"' || ch == L'|' ||
        ch == L'?' || ch == L'*') {
      outError = L"Payload entry path contains a character invalid on Windows.";
      return false;
    }
  }

  std::wstring normalized;
  normalized.reserve(relPath.size());
  size_t pos = 0;
  while (pos < relPath.size()) {
    size_t next = relPath.find_first_of(L"\\/", pos);
    if (next == std::wstring::npos) next = relPath.size();
    const std::wstring seg = relPath.substr(pos, next - pos);
    if (seg.empty() || seg == L"." || seg == L"..") {
      outError = L"Payload entry path contains an invalid segment ('.', '..', or empty).";
      return false;
    }
    if (seg.back() == L'.' || seg.back() == L' ') {
      outError = L"Payload entry path component cannot end with a space or dot.";
      return false;
    }
    if (seg.size() > 255) {
      outError = L"Payload entry path component exceeds 255 characters.";
      return false;
    }
    if (IsReservedWindowsDeviceName(seg)) {
      outError = L"Payload entry path contains a reserved Windows device name.";
      return false;
    }
    if (!normalized.empty()) normalized.push_back(L'\\');
    normalized += seg;
    pos = next + 1;
    if (next < relPath.size() && pos == relPath.size()) {
      outError = L"Payload entry path cannot end with a directory separator.";
      return false;
    }
  }
  if (normalized.empty()) {
    outError = L"Payload entry path is empty after normalization.";
    return false;
  }
  if (normalized.size() > 32000) {
    outError = L"Payload entry path is too long.";
    return false;
  }
  outNormalized = std::move(normalized);
  return true;
}

inline bool IsDirectoryEmptyNoReparse(const std::wstring& dirPath,
                                      bool& outEmpty,
                                      std::wstring& outError) {
  outEmpty = false;
  outError.clear();
  const std::wstring search = ToExtendedPath(dirPath) + L"\\*";
  WIN32_FIND_DATAW ffd = {};
  HANDLE hFind = FindFirstFileW(search.c_str(), &ffd);
  if (hFind == INVALID_HANDLE_VALUE) {
    const DWORD err = GetLastError();
    if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) {
      outEmpty = true;
      return true;
    }
    outError = L"Failed to inspect installation directory: " + dirPath;
    return false;
  }
  outEmpty = true;
  do {
    if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) {
      continue;
    }
    outEmpty = false;
    break;
  } while (FindNextFileW(hFind, &ffd));
  FindClose(hFind);
  return true;
}

inline bool LooksLikeAltairInstallation(const std::wstring& canonicalRoot) {
  return IsRegularFileNoReparse(canonicalRoot + L"\\altair.exe") &&
         IsRegularFileNoReparse(canonicalRoot + L"\\README.md");
}

// Rejects installing anywhere inside the Windows system directory tree.
// (Subfolders of Program Files / LocalAppData are legitimate targets.)
inline bool IsForbiddenInstallTree(const std::wstring& canonicalPath) {
  auto underSystemTree = [&](const wchar_t* envName) -> bool {
    std::wstring base = GetEnvVarW(envName);
    if (base.empty()) return false;
    const std::wstring canon = CanonicalizePath(base);
    if (canon.empty() || IsDriveRootOrUncPath(canon)) return false;
    if (EqualsPathInsensitive(canonicalPath, canon)) return true;
    const std::wstring prefix = canon + L"\\";
    return canonicalPath.size() > prefix.size() &&
           _wcsnicmp(canonicalPath.c_str(), prefix.c_str(), prefix.size()) == 0;
  };
  return underSystemTree(L"SystemRoot") || underSystemTree(L"windir");
}

inline bool CheckWritableAncestor(const std::wstring& canonicalPath,
                                  std::wstring& outError) {
  outError.clear();
  std::wstring current = ParentDirectoryOf(canonicalPath);
  while (!current.empty()) {
    const DWORD attrs = GetFileAttributesW(ToExtendedPath(current).c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES) {
      if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        outError = L"Installation parent directory cannot be a symbolic link or junction: " + current;
        return false;
      }
      if ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        outError = L"Installation parent path is not a directory: " + current;
        return false;
      }
      if (!IsDirectoryWritable(current)) {
        outError = L"Installation parent directory is not writable: " + current;
        return false;
      }
      return true;
    }
    const DWORD err = GetLastError();
    if (err != ERROR_FILE_NOT_FOUND && err != ERROR_PATH_NOT_FOUND) {
      outError = L"Cannot inspect installation parent directory: " + current;
      return false;
    }
    if (IsDriveRootOrUncPath(current)) break;
    current = ParentDirectoryOf(current);
  }
  outError = L"Could not find an existing writable parent directory for installation.";
  return false;
}

// Validates that `candidateDir` is a genuine Altair installation directory and
// not a drive root, UNC path, system folder, junction, or unrelated directory.
inline bool ValidateUninstallDirectory(
    const std::wstring& candidateDir,
    const std::vector<std::wstring>& registeredLocations,
    std::wstring& outCanonicalDir, std::wstring& outError) {
  outCanonicalDir.clear();
  outError.clear();

  if (candidateDir.empty()) {
    outError = L"Install directory path is empty.";
    return false;
  }
  if (candidateDir.find(L'\0') != std::wstring::npos) {
    outError = L"Install directory path contains an invalid NUL character.";
    return false;
  }
  // Reject raw UNC paths before GetFullPathNameW normalizes anything.
  if (candidateDir.rfind(L"\\\\", 0) == 0) {
    outError = L"Refusing to uninstall from a network/UNC path.";
    return false;
  }

  const std::wstring canonical = CanonicalizePath(candidateDir);
  if (canonical.empty() || IsProtectedSystemDirectory(canonical) ||
      IsForbiddenInstallTree(canonical)) {
    outError = L"Refusing to uninstall from a root or protected system directory.";
    return false;
  }

  if (!IsRegularDirNoReparse(canonical)) {
    outError = L"Target install directory does not exist or is a symbolic link/junction.";
    return false;
  }

  // Require the Altair marker binary in the installation root (regular file).
  const std::wstring compilerExe = canonical + L"\\altair.exe";
  if (!IsRegularFileNoReparse(compilerExe)) {
    outError = L"Refusing to uninstall: expected Altair executable (altair.exe) was not found.";
    return false;
  }

  if (!registeredLocations.empty()) {
    bool matched = false;
    for (const std::wstring& regLoc : registeredLocations) {
      const std::wstring regCanon = CanonicalizePath(regLoc);
      if (!regCanon.empty() && EqualsPathInsensitive(canonical, regCanon)) {
        matched = true;
        break;
      }
    }
    if (!matched) {
      outError = L"Refusing to uninstall: directory does not match the registered Altair InstallLocation.";
      return false;
    }
  } else {
    // Fallback when registry uninstall metadata was already removed: require
    // a root `README.md` alongside `altair.exe` so an unrelated folder with a
    // stray altair.exe cannot be wiped.
    if (!IsRegularFileNoReparse(canonical + L"\\README.md")) {
      outError = L"Refusing to uninstall: directory does not match a verified Altair installation layout.";
      return false;
    }
  }

  outCanonicalDir = canonical;
  return true;
}

// Deletes a directory tree without EVER following NTFS junctions, mount points,
// or symbolic links. Any reparse point encountered is unlinked itself while its
// target remains completely untouched.
inline bool DeleteDirectoryRecursiveNoReparse(const std::wstring& dirPath) {
  const std::wstring extRoot = ToExtendedPath(dirPath);
  const DWORD rootAttrs = GetFileAttributesW(extRoot.c_str());
  if (rootAttrs == INVALID_FILE_ATTRIBUTES) {
    const DWORD err = GetLastError();
    return err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND;
  }
  if ((rootAttrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
    if ((rootAttrs & FILE_ATTRIBUTE_DIRECTORY) != 0) {
      return RemoveDirectoryW(extRoot.c_str()) != FALSE;
    }
    return DeleteFileW(extRoot.c_str()) != FALSE;
  }
  if ((rootAttrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
    return false;
  }

  const std::wstring search = extRoot + L"\\*";
  WIN32_FIND_DATAW ffd = {};
  HANDLE hFind = FindFirstFileW(search.c_str(), &ffd);
  if (hFind == INVALID_HANDLE_VALUE) {
    return RemoveDirectoryW(extRoot.c_str()) != FALSE;
  }

  bool ok = true;
  do {
    if (wcscmp(ffd.cFileName, L".") == 0 || wcscmp(ffd.cFileName, L"..") == 0) {
      continue;
    }
    const std::wstring item = dirPath + L"\\" + ffd.cFileName;
    const std::wstring extItem = ToExtendedPath(item);
    // CRITICAL: Check FILE_ATTRIBUTE_REPARSE_POINT BEFORE FILE_ATTRIBUTE_DIRECTORY
    // so NTFS junctions / symlinks are NEVER traversed into their targets.
    if ((ffd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
      if ((ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        if (!RemoveDirectoryW(extItem.c_str())) ok = false;
      } else {
        if (!DeleteFileW(extItem.c_str())) ok = false;
      }
      continue;
    }

    if ((ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
      if (!DeleteDirectoryRecursiveNoReparse(item)) ok = false;
    } else {
      if ((ffd.dwFileAttributes & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
                                   FILE_ATTRIBUTE_SYSTEM)) != 0) {
        SetFileAttributesW(extItem.c_str(), FILE_ATTRIBUTE_NORMAL);
      }
      if (!DeleteFileW(extItem.c_str())) ok = false;
    }
  } while (FindNextFileW(hFind, &ffd));
  FindClose(hFind);

  if ((rootAttrs & FILE_ATTRIBUTE_READONLY) != 0) {
    SetFileAttributesW(extRoot.c_str(), FILE_ATTRIBUTE_NORMAL);
  }
  if (!RemoveDirectoryW(extRoot.c_str())) ok = false;
  return ok;
}

inline bool RemoveDirectoryIfEmptyNoReparse(const std::wstring& dirPath) {
  if (!IsRegularDirNoReparse(dirPath)) return false;
  return RemoveDirectoryW(ToExtendedPath(dirPath).c_str()) != FALSE;
}

// Deletes `filePath` without invoking cmd.exe or any shell command. On NTFS,
// renames the primary stream to an alternate stream and marks it delete-on-close
// so even a currently running executable is removed immediately when the process
// exits. Falls back to MOVEFILE_DELAY_UNTIL_REBOOT only when `allowRebootDelay`
// is true (elevated caller).
inline bool SafeSelfDeleteFile(const std::wstring& filePath,
                               bool allowRebootDelay) {
  if (!IsRegularFileNoReparse(filePath)) return false;
  const std::wstring extPath = ToExtendedPath(filePath);

  // Fast path: direct delete succeeds if not currently mapped.
  if (DeleteFileW(extPath.c_str())) return true;

  // NTFS running-image self-delete: rename primary stream to ":nrqdel", close,
  // then reopen with DELETE and mark FileDispositionInfo = TRUE.
  const wchar_t kAltStream[] = L":nrqdel";
  const DWORD streamBytes = static_cast<DWORD>(wcslen(kAltStream) * sizeof(wchar_t));
  const size_t renameInfoSize = sizeof(FILE_RENAME_INFO) + streamBytes;
  std::vector<BYTE> renameBuf(renameInfoSize, 0);
  auto* renameInfo = reinterpret_cast<FILE_RENAME_INFO*>(renameBuf.data());
  renameInfo->ReplaceIfExists = FALSE;
  renameInfo->RootDirectory = nullptr;
  renameInfo->FileNameLength = streamBytes;
  std::memcpy(renameInfo->FileName, kAltStream, streamBytes);

  HANDLE hRename = CreateFileW(extPath.c_str(), DELETE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (hRename != INVALID_HANDLE_VALUE) {
    const BOOL renamed = SetFileInformationByHandle(
        hRename, FileRenameInfo, renameInfo, static_cast<DWORD>(renameBuf.size()));
    CloseHandle(hRename);
    if (renamed) {
      HANDLE hDispose = CreateFileW(
          extPath.c_str(), DELETE,
          FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
          OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
      if (hDispose != INVALID_HANDLE_VALUE) {
        FILE_DISPOSITION_INFO disp = {};
        disp.DeleteFile = TRUE;
        const BOOL marked = SetFileInformationByHandle(
            hDispose, FileDispositionInfo, &disp, sizeof(disp));
        CloseHandle(hDispose);
        if (marked) return true;
      }
    }
  }

  if (allowRebootDelay) {
    return MoveFileExW(extPath.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT) != FALSE;
  }
  return false;
}

// ---------------------------------------------------------------------------
// 1.7.4: Payload Extraction, Zip-Slip Defense, Long-Path I/O & PATH Safety
// ---------------------------------------------------------------------------

inline bool ValidateInstallRootDirectory(const std::wstring& installRoot,
                                         std::wstring& outCanonical,
                                         std::wstring& outError) {
  outCanonical.clear();
  outError.clear();
  if (installRoot.empty() || installRoot.find(L'\0') != std::wstring::npos) {
    outError = L"Installation directory path is empty or invalid.";
    return false;
  }
  if (installRoot.rfind(L"\\\\", 0) == 0) {
    outError = L"Network/UNC installation paths are not supported.";
    return false;
  }
  if (installRoot.size() < 3 || !std::iswalpha(installRoot[0]) ||
      installRoot[1] != L':' ||
      (installRoot[2] != L'\\' && installRoot[2] != L'/')) {
    outError = L"Installation directory must be an absolute path on a local drive (for example C:\\Program Files\\Altair).";
    return false;
  }

  std::wstring trimmed = installRoot;
  for (wchar_t& ch : trimmed) {
    if (ch == L'/') ch = L'\\';
  }
  while (trimmed.size() > 3 && trimmed.back() == L'\\') trimmed.pop_back();

  for (size_t i = 0; i < trimmed.size(); ++i) {
    const wchar_t ch = trimmed[i];
    if (ch < 0x20 || ch == 0x7F) {
      outError = L"Installation directory path contains a control character.";
      return false;
    }
    if (ch == L':' && i != 1) {
      outError = L"Installation directory path contains an invalid colon.";
      return false;
    }
    if (ch == L'<' || ch == L'>' || ch == L'"' || ch == L'|' ||
        ch == L'?' || ch == L'*') {
      outError = L"Installation directory path contains a character invalid on Windows.";
      return false;
    }
  }

  // Reject traversal, empty, trailing-dot/space, and reserved device names.
  size_t pos = 3;
  while (pos < trimmed.size()) {
    size_t next = trimmed.find(L'\\', pos);
    if (next == std::wstring::npos) next = trimmed.size();
    const std::wstring seg = trimmed.substr(pos, next - pos);
    if (seg.empty() || seg == L"." || seg == L"..") {
      outError = L"Installation directory path contains an invalid segment ('.', '..', or empty).";
      return false;
    }
    if (seg.back() == L'.' || seg.back() == L' ') {
      outError = L"Installation directory path component cannot end with a space or dot.";
      return false;
    }
    if (seg.size() > 255) {
      outError = L"Installation directory path component exceeds 255 characters.";
      return false;
    }
    if (IsReservedWindowsDeviceName(seg)) {
      outError = L"Installation directory path contains a reserved Windows device name.";
      return false;
    }
    if (next == trimmed.size()) break;
    pos = next + 1;
  }

  const std::wstring canonical = CanonicalizePath(trimmed);
  if (canonical.empty() || IsDriveRootOrUncPath(canonical)) {
    outError = L"Installation directory must be a subfolder on a local drive.";
    return false;
  }
  if (IsProtectedSystemDirectory(canonical) || IsForbiddenInstallTree(canonical)) {
    outError = L"Refusing to install directly into a protected system or user directory: " + canonical;
    return false;
  }
  if (IsReparsePointPath(canonical)) {
    outError = L"Installation directory cannot be a symbolic link or junction.";
    return false;
  }

  const DWORD attrs = GetFileAttributesW(ToExtendedPath(canonical).c_str());
  if (attrs != INVALID_FILE_ATTRIBUTES) {
    if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
      outError = L"Installation directory cannot be a symbolic link or junction.";
      return false;
    }
    if ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
      outError = L"Installation path exists and is not a directory: " + canonical;
      return false;
    }
    bool empty = true;
    if (!IsDirectoryEmptyNoReparse(canonical, empty, outError)) return false;
    if (!empty && !LooksLikeAltairInstallation(canonical)) {
      outError = L"Installation directory is not empty and does not contain an existing Altair installation: " + canonical;
      return false;
    }
  } else {
    const DWORD err = GetLastError();
    if (err != ERROR_FILE_NOT_FOUND && err != ERROR_PATH_NOT_FOUND) {
      outError = L"Cannot inspect installation directory: " + canonical;
      return false;
    }
  }

  if (!CheckWritableAncestor(canonical, outError)) return false;

  outCanonical = canonical;
  return true;
}

inline bool ValidateAndResolvePayloadPath(const std::wstring& canonicalInstallRoot,
                                          const std::wstring& relPath,
                                          std::wstring& outDestPath,
                                          std::wstring& outError) {
  outDestPath.clear();
  outError.clear();

  if (canonicalInstallRoot.empty() || IsDriveRootOrUncPath(canonicalInstallRoot)) {
    outError = L"Invalid canonical installation root.";
    return false;
  }
  std::wstring normalizedRel;
  if (!ValidateRelativePayloadPath(relPath, normalizedRel, outError)) {
    return false;
  }

  const std::wstring combined = canonicalInstallRoot + L"\\" + normalizedRel;
  const std::wstring canonicalDest = CanonicalizePath(combined);
  if (canonicalDest.empty()) {
    outError = L"Failed to canonicalize payload destination path.";
    return false;
  }

  const std::wstring expectedPrefix = canonicalInstallRoot + L"\\";
  if (canonicalDest.size() <= expectedPrefix.size() ||
      _wcsnicmp(canonicalDest.c_str(), expectedPrefix.c_str(),
                expectedPrefix.size()) != 0) {
    outError = L"Payload entry escapes target installation directory.";
    return false;
  }

  outDestPath = canonicalDest;
  return true;
}

inline bool CreateDirectoriesRecursiveSafe(const std::wstring& dirPath,
                                           std::wstring& outError) {
  outError.clear();
  const std::wstring canonical = CanonicalizePath(dirPath);
  if (canonical.empty() || IsDriveRootOrUncPath(canonical)) {
    outError = L"Invalid directory path for creation.";
    return false;
  }

  // Walk each prefix starting after "X:\".
  size_t pos = 3;
  while (pos <= canonical.size()) {
    size_t next = canonical.find(L'\\', pos);
    if (next == std::wstring::npos) next = canonical.size();
    const std::wstring prefix = canonical.substr(0, next);
    const std::wstring extPrefix = ToExtendedPath(prefix);
    const DWORD attrs = GetFileAttributesW(extPrefix.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES) {
      if ((attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        outError = L"Refusing to traverse symbolic link or junction during extraction: " + prefix;
        return false;
      }
      if ((attrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        outError = L"Path component exists as a file instead of a directory: " + prefix;
        return false;
      }
    } else {
      if (!CreateDirectoryW(extPrefix.c_str(), nullptr)) {
        const DWORD err = GetLastError();
        if (err != ERROR_ALREADY_EXISTS || !IsRegularDirNoReparse(prefix)) {
          outError = L"Failed to create directory: " + prefix;
          return false;
        }
      }
    }
    if (next == canonical.size()) break;
    pos = next + 1;
  }
  return true;
}

struct PayloadInfo {
  uint32_t fileCount = 0;
  uint64_t totalBytes = 0;
};

inline uint16_t ReadU16Le(const BYTE* p) {
  uint16_t value = 0;
  std::memcpy(&value, p, sizeof(value));
  return value;
}

inline uint32_t ReadU32Le(const BYTE* p) {
  uint32_t value = 0;
  std::memcpy(&value, p, sizeof(value));
  return value;
}

inline std::wstring LowercasePathKey(const std::wstring& value) {
  std::wstring key = value;
  for (wchar_t& ch : key) ch = static_cast<wchar_t>(towlower(ch));
  return key;
}

// Validates the full NRQB container without writing anything to disk.
inline bool InspectPayload(const BYTE* pData, size_t dataSize,
                           PayloadInfo* outInfo, std::wstring& outError) {
  outError.clear();
  if (outInfo) *outInfo = PayloadInfo{};
  if (pData == nullptr || dataSize < 8 || std::memcmp(pData, "NRQB", 4) != 0) {
    outError = L"Corrupt or invalid installer payload header.";
    return false;
  }

  const uint32_t fileCount = ReadU32Le(pData + 4);
  if (fileCount == 0) {
    outError = L"Installer payload does not contain any files.";
    return false;
  }
  if (fileCount > 1000000u) {
    outError = L"Installer payload declares an unreasonable file count.";
    return false;
  }

  std::unordered_set<std::wstring> seenFiles;
  std::unordered_set<std::wstring> seenDirs;
  size_t offset = 8;
  uint64_t totalBytes = 0;

  for (uint32_t i = 0; i < fileCount; ++i) {
    if (dataSize - offset < sizeof(uint16_t)) {
      outError = L"Truncated installer payload while reading entry path length.";
      return false;
    }
    const uint16_t pathLen = ReadU16Le(pData + offset);
    offset += sizeof(uint16_t);
    if (pathLen == 0 || dataSize - offset < pathLen) {
      outError = L"Corrupt or truncated installer payload entry path.";
      return false;
    }
    const char* pathUtf8 = reinterpret_cast<const char*>(pData + offset);
    offset += pathLen;

    const int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                         pathUtf8, static_cast<int>(pathLen),
                                         nullptr, 0);
    if (wlen <= 0) {
      outError = L"Installer payload contains an invalid UTF-8 file path.";
      return false;
    }
    std::wstring relW(static_cast<size_t>(wlen), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, pathUtf8,
                            static_cast<int>(pathLen), &relW[0], wlen) <= 0) {
      outError = L"Failed to decode installer payload UTF-8 file path.";
      return false;
    }

    std::wstring normalized;
    if (!ValidateRelativePayloadPath(relW, normalized, outError)) {
      outError = L"Invalid payload entry '" + relW + L"': " + outError;
      return false;
    }
    const std::wstring key = LowercasePathKey(normalized);
    if (seenFiles.find(key) != seenFiles.end()) {
      outError = L"Installer payload contains a duplicate path: " + normalized;
      return false;
    }
    if (seenDirs.find(key) != seenDirs.end()) {
      outError = L"Installer payload path conflicts with a directory entry: " + normalized;
      return false;
    }
    for (size_t slash = key.find(L'\\'); slash != std::wstring::npos;
         slash = key.find(L'\\', slash + 1)) {
      const std::wstring prefix = key.substr(0, slash);
      if (seenFiles.find(prefix) != seenFiles.end()) {
        outError = L"Installer payload path uses a file as a directory: " + normalized;
        return false;
      }
      seenDirs.insert(prefix);
    }
    seenFiles.insert(key);

    if (dataSize - offset < sizeof(uint32_t)) {
      outError = L"Truncated installer payload while reading entry file size.";
      return false;
    }
    const uint32_t fileSize = ReadU32Le(pData + offset);
    offset += sizeof(uint32_t);
    if (dataSize - offset < fileSize) {
      outError = L"Truncated installer payload while reading entry file contents.";
      return false;
    }
    offset += fileSize;
    if (totalBytes > UINT64_MAX - static_cast<uint64_t>(fileSize)) {
      outError = L"Installer payload declares an unreasonable total size.";
      return false;
    }
    totalBytes += fileSize;
  }

  if (offset != dataSize) {
    outError = L"Installer payload contains unexpected trailing data.";
    return false;
  }
  if (outInfo) {
    outInfo->fileCount = fileCount;
    outInfo->totalBytes = totalBytes;
  }
  return true;
}

using ExtractProgressCallback =
    std::function<void(uint32_t index, uint32_t total, const std::wstring& relPath)>;

inline bool ExtractPayloadToDirectory(const BYTE* pData, size_t dataSize,
                                      const std::wstring& installRoot,
                                      const ExtractProgressCallback& onProgress,
                                      std::wstring& outError) {
  outError.clear();

  // Validate the entire payload before touching the destination.
  PayloadInfo info;
  if (!InspectPayload(pData, dataSize, &info, outError)) {
    return false;
  }

  std::wstring canonicalRoot;
  if (!ValidateInstallRootDirectory(installRoot, canonicalRoot, outError)) {
    return false;
  }

  const std::wstring parent = ParentDirectoryOf(canonicalRoot);
  if (parent.empty()) {
    outError = L"Installation directory must be a subfolder on a local drive.";
    return false;
  }
  if (!IsDriveRootOrUncPath(parent)) {
    if (!CreateDirectoriesRecursiveSafe(parent, outError)) return false;
  }

  bool rootExists = false;
  bool rootEmpty = false;
  const DWORD rootAttrs = GetFileAttributesW(ToExtendedPath(canonicalRoot).c_str());
  if (rootAttrs != INVALID_FILE_ATTRIBUTES) {
    if ((rootAttrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
        (rootAttrs & FILE_ATTRIBUTE_DIRECTORY) == 0) {
      outError = L"Installation directory cannot be a symbolic link, junction, or file: " + canonicalRoot;
      return false;
    }
    rootExists = true;
    if (!IsDirectoryEmptyNoReparse(canonicalRoot, rootEmpty, outError)) return false;
    if (!rootEmpty && !LooksLikeAltairInstallation(canonicalRoot)) {
      outError = L"Installation directory is not empty and does not contain an existing Altair installation: " + canonicalRoot;
      return false;
    }
  } else {
    const DWORD err = GetLastError();
    if (err != ERROR_FILE_NOT_FOUND && err != ERROR_PATH_NOT_FOUND) {
      outError = L"Cannot inspect installation directory: " + canonicalRoot;
      return false;
    }
  }

  // Create a private staging directory next to the destination so a failure
  // or crash never leaves a partial installation in the target location.
  const std::wstring parentPrefix =
      (!parent.empty() && parent.back() == L'\\') ? parent : parent + L"\\";
  const DWORD pid = GetCurrentProcessId();
  const ULONGLONG tick = GetTickCount64();
  std::wstring stagingDir;
  for (int attempt = 0; attempt < 64; ++attempt) {
    const std::wstring candidate =
        parentPrefix + L".altair-install-" + std::to_wstring(pid) + L"-" +
        std::to_wstring(tick + static_cast<ULONGLONG>(attempt));
    if (CreateDirectoryW(ToExtendedPath(candidate).c_str(), nullptr)) {
      stagingDir = CanonicalizePath(candidate);
      if (stagingDir.empty()) stagingDir = candidate;
      break;
    }
    if (GetLastError() != ERROR_ALREADY_EXISTS) break;
  }
  if (stagingDir.empty()) {
    outError = L"Failed to create a staging directory next to: " + canonicalRoot;
    return false;
  }

  struct StagingGuard {
    std::wstring path;
    bool committed = false;
    ~StagingGuard() {
      if (!committed && !path.empty()) {
        DeleteDirectoryRecursiveNoReparse(path);
      }
    }
  } guard{stagingDir, false};

  const uint32_t fileCount = ReadU32Le(pData + 4);
  size_t offset = 8;
  for (uint32_t i = 0; i < fileCount; ++i) {
    if (dataSize - offset < sizeof(uint16_t)) {
      outError = L"Truncated installer payload while reading entry path length.";
      return false;
    }
    const uint16_t pathLen = ReadU16Le(pData + offset);
    offset += sizeof(uint16_t);
    if (pathLen == 0 || dataSize - offset < pathLen) {
      outError = L"Corrupt or truncated installer payload entry path.";
      return false;
    }
    const char* pathUtf8 = reinterpret_cast<const char*>(pData + offset);
    offset += pathLen;

    if (dataSize - offset < sizeof(uint32_t)) {
      outError = L"Truncated installer payload while reading entry file size.";
      return false;
    }
    const uint32_t fileSize = ReadU32Le(pData + offset);
    offset += sizeof(uint32_t);
    if (dataSize - offset < fileSize) {
      outError = L"Truncated installer payload while reading entry file contents.";
      return false;
    }
    const BYTE* fileBytes = pData + offset;
    offset += fileSize;

    const int wlen = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                                         pathUtf8, static_cast<int>(pathLen),
                                         nullptr, 0);
    if (wlen <= 0) {
      outError = L"Installer payload contains an invalid UTF-8 file path.";
      return false;
    }
    std::wstring relW(static_cast<size_t>(wlen), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, pathUtf8,
                            static_cast<int>(pathLen), &relW[0], wlen) <= 0) {
      outError = L"Failed to decode installer payload UTF-8 file path.";
      return false;
    }

    std::wstring normalizedRel;
    if (!ValidateRelativePayloadPath(relW, normalizedRel, outError)) {
      return false;
    }
    if (onProgress) {
      onProgress(i, fileCount, normalizedRel);
    }

    std::wstring destFile;
    if (!ValidateAndResolvePayloadPath(stagingDir, normalizedRel, destFile,
                                       outError)) {
      return false;
    }
    const std::wstring parentDir = ParentDirectoryOf(destFile);
    if (parentDir.empty() || !CreateDirectoriesRecursiveSafe(parentDir, outError)) {
      if (outError.empty()) outError = L"Failed to prepare parent directory for: " + normalizedRel;
      return false;
    }
    if (IsReparsePointPath(destFile)) {
      outError = L"Refusing to overwrite symbolic link or reparse point: " + normalizedRel;
      return false;
    }

    const std::wstring extDest = ToExtendedPath(destFile);
    HANDLE hOut = CreateFileW(extDest.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hOut == INVALID_HANDLE_VALUE) {
      outError = L"Failed to open destination file for writing: " + normalizedRel;
      return false;
    }

    size_t totalWritten = 0;
    bool writeOk = true;
    while (totalWritten < fileSize) {
      const DWORD chunk = static_cast<DWORD>(
          std::min<size_t>(fileSize - totalWritten, 1024u * 1024u));
      DWORD written = 0;
      if (!WriteFile(hOut, fileBytes + totalWritten, chunk, &written, nullptr) ||
          written == 0) {
        writeOk = false;
        break;
      }
      totalWritten += written;
    }
    const BOOL closed = CloseHandle(hOut);
    if (!writeOk || !closed) {
      outError = L"Failed while writing extracted file: " + normalizedRel;
      return false;
    }
  }

  if (offset != dataSize) {
    outError = L"Installer payload contains unexpected trailing data.";
    return false;
  }

  const std::wstring extStaging = ToExtendedPath(stagingDir);
  const std::wstring extRoot = ToExtendedPath(canonicalRoot);
  if (!rootExists) {
    if (!MoveFileExW(extStaging.c_str(), extRoot.c_str(), 0)) {
      outError = L"Failed to move installed files into: " + canonicalRoot;
      return false;
    }
    guard.committed = true;
    return true;
  }

  // Existing (empty or previously installed) directory: move it aside, move
  // the staged tree into place, then delete the old tree without following
  // reparse points.
  std::wstring backupDir;
  for (int attempt = 0; attempt < 100; ++attempt) {
    const std::wstring candidate =
        parentPrefix + L".altair-old-" + std::to_wstring(pid) + L"-" +
        std::to_wstring(attempt);
    if (GetFileAttributesW(ToExtendedPath(candidate).c_str()) == INVALID_FILE_ATTRIBUTES) {
      backupDir = candidate;
      break;
    }
  }
  if (backupDir.empty()) {
    outError = L"Failed to allocate a backup path for replacing the existing installation.";
    return false;
  }

  const std::wstring extBackup = ToExtendedPath(backupDir);
  if (!MoveFileExW(extRoot.c_str(), extBackup.c_str(), 0)) {
    outError = L"Failed to move the existing installation aside: " + canonicalRoot;
    return false;
  }
  if (!MoveFileExW(extStaging.c_str(), extRoot.c_str(), 0)) {
    MoveFileExW(extBackup.c_str(), extRoot.c_str(), 0);
    outError = L"Failed to move installed files into: " + canonicalRoot;
    return false;
  }
  guard.committed = true;
  // The new installation is in place; a leftover backup is not fatal.
  DeleteDirectoryRecursiveNoReparse(backupDir);
  return true;
}

inline std::wstring NormalizePathEntry(std::wstring entry) {
  while (!entry.empty() && entry.front() == L' ') entry.erase(0, 1);
  while (!entry.empty() &&
         (entry.back() == L' ' || entry.back() == L'\\' || entry.back() == L'/')) {
    entry.pop_back();
  }
  return entry;
}

inline std::wstring ComputeAddedPath(const std::wstring& currentPath,
                                     const std::wstring& dirToAdd,
                                     bool& outChanged) {
  outChanged = false;
  const std::wstring normAdd = NormalizePathEntry(dirToAdd);
  if (normAdd.empty()) return currentPath;

  size_t start = 0;
  while (start < currentPath.size()) {
    size_t end = currentPath.find(L';', start);
    if (end == std::wstring::npos) end = currentPath.size();
    const std::wstring trimmed =
        NormalizePathEntry(currentPath.substr(start, end - start));
    if (!trimmed.empty() && _wcsicmp(trimmed.c_str(), normAdd.c_str()) == 0) {
      return currentPath;
    }
    start = end + 1;
  }

  outChanged = true;
  std::wstring newPath = currentPath;
  if (!newPath.empty() && newPath.back() != L';') {
    newPath.push_back(L';');
  }
  newPath += normAdd;
  return newPath;
}

inline std::wstring ComputeRemovedPath(const std::wstring& currentPath,
                                       const std::wstring& dirToRemove,
                                       bool& outChanged) {
  outChanged = false;
  const std::wstring normRemove = NormalizePathEntry(dirToRemove);
  if (normRemove.empty()) return currentPath;

  std::wstring newPath;
  size_t start = 0;
  while (start < currentPath.size()) {
    size_t end = currentPath.find(L';', start);
    if (end == std::wstring::npos) end = currentPath.size();
    const std::wstring part = currentPath.substr(start, end - start);
    const std::wstring trimmed = NormalizePathEntry(part);
    if (!trimmed.empty() && _wcsicmp(trimmed.c_str(), normRemove.c_str()) == 0) {
      outChanged = true;
    } else if (!trimmed.empty()) {
      if (!newPath.empty()) newPath.push_back(L';');
      newPath += part;
    }
    start = end + 1;
  }
  return outChanged ? newPath : currentPath;
}

// Safe registry string reader with ERROR_MORE_DATA retry and strict status
// validation. Never returns an empty string on a failed read (which would
// otherwise cause callers to overwrite/wipe the host PATH).
template <typename QueryFn>
inline bool ReadRegistryStringValueChecked(
    QueryFn&& queryFn, const std::vector<const wchar_t*>& candidateNames,
    std::wstring& outMatchedName, DWORD& outType, std::wstring& outValue,
    bool& outFound) {
  outMatchedName.clear();
  outType = REG_EXPAND_SZ;
  outValue.clear();
  outFound = false;

  const wchar_t* matched = nullptr;
  DWORD type = 0;
  DWORD cbData = 0;
  LSTATUS status = ERROR_FILE_NOT_FOUND;

  for (const wchar_t* name : candidateNames) {
    type = 0;
    cbData = 0;
    status = queryFn(name, &type, nullptr, &cbData);
    if (status == ERROR_SUCCESS || status == ERROR_MORE_DATA) {
      matched = name;
      break;
    }
    if (status != ERROR_FILE_NOT_FOUND) {
      return false;
    }
  }

  if (matched == nullptr) {
    outFound = false;
    return true;
  }

  outFound = true;
  outMatchedName = matched;

  if (type != REG_SZ && type != REG_EXPAND_SZ) {
    return false;
  }
  if (cbData == 0) {
    outType = type;
    outValue.clear();
    return true;
  }

  constexpr int kMaxRetries = 8;
  for (int attempt = 0; attempt < kMaxRetries; ++attempt) {
    const size_t wcharCap = (cbData / sizeof(wchar_t)) + 2;
    std::vector<wchar_t> buffer(wcharCap, L'\0');
    DWORD queryBytes = static_cast<DWORD>((wcharCap - 1) * sizeof(wchar_t));
    DWORD readType = 0;
    status = queryFn(matched, &readType, reinterpret_cast<LPBYTE>(buffer.data()),
                     &queryBytes);
    if (status == ERROR_MORE_DATA) {
      cbData = queryBytes > cbData ? queryBytes : (cbData * 2 + 64);
      continue;
    }
    if (status != ERROR_SUCCESS) {
      return false;
    }
    if (readType != REG_SZ && readType != REG_EXPAND_SZ) {
      return false;
    }
    const size_t maxChars =
        std::min<size_t>(queryBytes / sizeof(wchar_t), wcharCap - 1);
    buffer[maxChars] = L'\0';
    outType = readType;
    outValue = std::wstring(buffer.data(), wcsnlen(buffer.data(), maxChars));
    return true;
  }
  return false;
}

inline bool AddToPathRegistrySafe(const std::wstring& dirToAdd, bool perUser) {
  HKEY hRoot = perUser ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
  const wchar_t* subKey =
      perUser ? L"Environment"
              : L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment";

  HKEY hKey = nullptr;
  if (RegOpenKeyExW(hRoot, subKey, 0, KEY_READ | KEY_WRITE, &hKey) != ERROR_SUCCESS) {
    return false;
  }

  auto query = [&](const wchar_t* name, DWORD* type, LPBYTE data, DWORD* cb) -> LSTATUS {
    return RegQueryValueExW(hKey, name, nullptr, type, data, cb);
  };

  std::wstring matchedName;
  DWORD type = REG_EXPAND_SZ;
  std::wstring currentPath;
  bool found = false;
  if (!ReadRegistryStringValueChecked(query, {L"Path", L"PATH"}, matchedName,
                                      type, currentPath, found)) {
    RegCloseKey(hKey);
    return false;
  }

  bool changed = false;
  const std::wstring newPath = ComputeAddedPath(currentPath, dirToAdd, changed);
  bool ok = true;
  if (changed) {
    const wchar_t* writeName = found ? matchedName.c_str() : L"Path";
    const DWORD writeType = (found && type == REG_SZ) ? REG_SZ : REG_EXPAND_SZ;
    ok = (RegSetValueExW(hKey, writeName, 0, writeType,
                         reinterpret_cast<const BYTE*>(newPath.c_str()),
                         static_cast<DWORD>((newPath.size() + 1) * sizeof(wchar_t))) ==
          ERROR_SUCCESS);
  }
  RegCloseKey(hKey);

  if (ok && changed) {
    DWORD_PTR dwResult = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>(L"Environment"),
                        SMTO_ABORTIFHUNG, 5000, &dwResult);
  }
  return ok;
}

inline bool RemoveFromPathRegistrySafe(const std::wstring& dirToRemove,
                                       bool perUser) {
  HKEY hRoot = perUser ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
  const wchar_t* subKey =
      perUser ? L"Environment"
              : L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment";

  HKEY hKey = nullptr;
  if (RegOpenKeyExW(hRoot, subKey, 0, KEY_READ | KEY_WRITE, &hKey) != ERROR_SUCCESS) {
    return false;
  }

  auto query = [&](const wchar_t* name, DWORD* type, LPBYTE data, DWORD* cb) -> LSTATUS {
    return RegQueryValueExW(hKey, name, nullptr, type, data, cb);
  };

  std::wstring matchedName;
  DWORD type = REG_EXPAND_SZ;
  std::wstring currentPath;
  bool found = false;
  if (!ReadRegistryStringValueChecked(query, {L"Path", L"PATH"}, matchedName,
                                      type, currentPath, found)) {
    RegCloseKey(hKey);
    return false;
  }
  if (!found || currentPath.empty()) {
    RegCloseKey(hKey);
    return true;
  }

  bool changed = false;
  const std::wstring newPath =
      ComputeRemovedPath(currentPath, dirToRemove, changed);
  bool ok = true;
  if (changed) {
    const DWORD writeType = (type == REG_SZ) ? REG_SZ : REG_EXPAND_SZ;
    ok = (RegSetValueExW(hKey, matchedName.c_str(), 0, writeType,
                         reinterpret_cast<const BYTE*>(newPath.c_str()),
                         static_cast<DWORD>((newPath.size() + 1) * sizeof(wchar_t))) ==
          ERROR_SUCCESS);
  }
  RegCloseKey(hKey);

  if (ok && changed) {
    DWORD_PTR dwResult = 0;
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        reinterpret_cast<LPARAM>(L"Environment"),
                        SMTO_ABORTIFHUNG, 5000, &dwResult);
  }
  return ok;
}

}  // namespace altair::installer
