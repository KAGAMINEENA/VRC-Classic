#pragma once
#ifndef VRC_CLASSIC_STORAGE_H
#define VRC_CLASSIC_STORAGE_H

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <shlobj.h>
#include <string>

inline std::wstring VrcClassicSafeStorageComponent(std::wstring value) {
    if (value.empty()) value = L"default";
    for (wchar_t& c : value) {
        if (c < 32 || c == L'<' || c == L'>' || c == L':' || c == L'"' ||
            c == L'/' || c == L'\\' || c == L'|' || c == L'?' || c == L'*') c = L'_';
    }
    if (value == L"." || value == L"..") value = L"default";
    return value;
}

inline bool VrcClassicEnsureStorageDirectory(const std::wstring& path, DWORD* errorOut = nullptr) {
    if (CreateDirectoryW(path.c_str(), nullptr)) return true;
    const DWORD error = GetLastError();
    if (error == ERROR_ALREADY_EXISTS) {
        const DWORD attributes = GetFileAttributesW(path.c_str());
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)) return true;
    }
    if (errorOut) *errorOut = error;
    return false;
}

inline bool VrcClassicProbeStorageDirectory(const std::wstring& path, DWORD* errorOut = nullptr) {
    const std::wstring probe = path + L"\\.vrcclassic-write-test-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetCurrentThreadId()) + L"-" + std::to_wstring(GetTickCount()) + L".tmp";
    HANDLE file = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
        FILE_ATTRIBUTE_TEMPORARY | FILE_ATTRIBUTE_HIDDEN, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        if (errorOut) *errorOut = GetLastError();
        return false;
    }
    static const char bytes[] = "VRC Classic TC storage test";
    DWORD written = 0;
    const BOOL ok = WriteFile(file, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr) &&
        written == sizeof(bytes) - 1 && FlushFileBuffers(file);
    const DWORD writeError = ok ? ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    DeleteFileW(probe.c_str());
    if (!ok && errorOut) *errorOut = writeError ? writeError : ERROR_WRITE_FAULT;
    return ok != FALSE;
}

inline bool VrcClassicTryStorageRoot(const std::wstring& base, const std::wstring& account,
    std::wstring& accountDirectory, DWORD* errorOut) {
    const std::wstring app = base + L"\\VRCClassic";
    const std::wstring tc = app + L"\\TC";
    const std::wstring accountDir = tc + L"\\" + VrcClassicSafeStorageComponent(account);
    DWORD error = ERROR_SUCCESS;
    if (!VrcClassicEnsureStorageDirectory(app, &error) ||
        !VrcClassicEnsureStorageDirectory(tc, &error) ||
        !VrcClassicEnsureStorageDirectory(accountDir, &error) ||
        !VrcClassicProbeStorageDirectory(accountDir, &error)) {
        if (errorOut) *errorOut = error;
        return false;
    }
    accountDirectory = accountDir;
    return true;
}

// Host and TC module must always resolve the same persistent writable account
// folder. Never use TEMP for the Bio write guard: cleanup could erase it and
// permit a duplicate Bio marker after a restart.
inline bool VrcClassicGetWritableTcAccountDirectory(const std::wstring& account,
    std::wstring& accountDirectory, DWORD* errorOut = nullptr) {
    DWORD localError = ERROR_PATH_NOT_FOUND;
    wchar_t localAppData[MAX_PATH]{};
    if (SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, localAppData) == S_OK && localAppData[0]) {
        if (VrcClassicTryStorageRoot(localAppData, account, accountDirectory, &localError)) return true;
    }
    // A persistent profile-root fallback is preferable to TEMP because the
    // Bio duplicate guard must survive restarts and disk cleanup.
    DWORD profileError = ERROR_PATH_NOT_FOUND;
    wchar_t profilePath[MAX_PATH]{};
    if (SHGetFolderPathW(nullptr, CSIDL_PROFILE, nullptr, SHGFP_TYPE_CURRENT, profilePath) == S_OK && profilePath[0]) {
        if (VrcClassicTryStorageRoot(profilePath, account, accountDirectory, &profileError)) return true;
    }
    if (errorOut) *errorOut = profileError != ERROR_PATH_NOT_FOUND ? profileError : localError;
    return false;
}

#endif
