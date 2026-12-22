#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "TCModule.h"
#include "TCBioMarker.h"
#include "../VRCClassicTheme.h"
#include "../VRCClassicStorage.h"
#include <windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <wincrypt.h>
#include <string>
#include <vector>
#include <queue>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <thread>
#include <chrono>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <memory>
#include <new>
#include <map>
#include <set>
#include <iterator>
#include <cstdint>
#include <cctype>
#include <cwctype>
#include <cstring>
#include <ctime>

extern "C" void VRCClassicApplyThemeToControls(HWND root, int themeId);
extern "C" void VRCClassicPaintThemeBackground(HDC dc, const RECT* rc, int themeId);

#ifdef TC_WITH_TOXCORE
#ifdef TC_TOXCORE_SOURCE_TREE
#include <toxcore/tox.h>
#else
#include <tox/tox.h>
#endif
// ここでは上流の関数形式の互換マクロに頼らない。
// このプロジェクトでは、取得した v0.2.25 のヘッダーが正しくても
// MSVC が誤った判定を返したことがある。公開されているバージョン定数を直接比較し、
// 0.x 系 API に対する c-toxcore と同じルールで判定する。
#ifndef TOX_VERSION_MAJOR
#error "TC could not read TOX_VERSION_MAJOR; check that TC_TOXCORE_SOURCE_TREE points to the fetched c-toxcore headers."
#endif
#ifndef TOX_VERSION_MINOR
#error "TC could not read TOX_VERSION_MINOR; check that TC_TOXCORE_SOURCE_TREE points to the fetched c-toxcore headers."
#endif
#ifndef TOX_VERSION_PATCH
#error "TC could not read TOX_VERSION_PATCH; check that TC_TOXCORE_SOURCE_TREE points to the fetched c-toxcore headers."
#endif
#define VRC_TC_STRINGIFY_INNER(value) #value
#define VRC_TC_STRINGIFY(value) VRC_TC_STRINGIFY_INNER(value)
#pragma message("VRC Classic TC c-toxcore API: " VRC_TC_STRINGIFY(TOX_VERSION_MAJOR) "." VRC_TC_STRINGIFY(TOX_VERSION_MINOR) "." VRC_TC_STRINGIFY(TOX_VERSION_PATCH))
#if (TOX_VERSION_MAJOR != 0) || (TOX_VERSION_MINOR != 2) || (TOX_VERSION_PATCH < 25)
#error "VRC Classic TC requires c-toxcore API 0.2.25.x-compatible headers (expected major 0, minor 2, patch >= 25). Check the ToxCore include directory order."
#endif
#undef VRC_TC_STRINGIFY
#undef VRC_TC_STRINGIFY_INNER
#endif

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "winmm.lib")

namespace {
constexpr wchar_t kClassName[] = L"VRCClassicTCEmbeddedPage";
constexpr UINT WM_TC_EVENT = WM_APP + 41;
constexpr int IDC_TAB = 1001, IDC_LOG = 1002, IDC_INPUT = 1003, IDC_SEND = 1004;
constexpr int IDC_FRIEND_ID = 1005, IDC_ADD_FRIEND = 1006, IDC_FRIENDS = 1007;
constexpr int IDC_GROUP_ID = 1008, IDC_JOIN_GROUP = 1009, IDC_CREATE_GROUP = 1010, IDC_GROUPS = 1011;
constexpr int IDC_TC_T_ID = 1012, IDC_COPY_ID = 1013, IDC_STATUS = 1014, IDC_CALL = 1015, IDC_SOUND_SETTINGS = 1016;
constexpr int IDC_BIO_STATUS = 1017, IDC_BIO_PREVIEW = 1018, IDC_BIO_CHECK_ADD = 1019;
constexpr int IDC_BIO_OPEN = 1020, IDC_BIO_COPY = 1021, IDC_BIO_DISABLE = 1022;
constexpr int IDC_REMOVE_FRIEND = 1023, IDC_SCAN_NOW = 1026, IDC_CHAT_TITLE = 1027;
constexpr size_t kVrchatBioMaxLength = 512;
constexpr int kTabPrivate = 0, kTabPublic = 1;
constexpr UINT IDM_SOUND_MESSAGE = 1, IDM_SOUND_RINGTONE = 2, IDM_SOUND_RESET = 3;
constexpr UINT IDM_CONTACT_OPEN_VRCHAT = 1101, IDM_CONTACT_COPY_ID = 1102, IDM_CONTACT_SOUND = 1103, IDM_CONTACT_REMOVE = 1104;
constexpr UINT IDM_GROUP_LEAVE = 1121;

HWND gMain = nullptr, gTab = nullptr, gLog = nullptr, gInput = nullptr, gSend = nullptr;
HINSTANCE gModuleInstance = nullptr;
HWND gFriendId = nullptr, gAddFriend = nullptr, gFriends = nullptr;
HWND gGroupId = nullptr, gJoinGroup = nullptr, gCreateGroup = nullptr, gGroups = nullptr;
HWND gRemoveFriend = nullptr, gScanNow = nullptr, gChatTitle = nullptr;
HWND gContactsLabel = nullptr, gRoomsLabel = nullptr;
HWND gContactFrame = nullptr, gChatFrame = nullptr;
HWND gToxId = nullptr, gCopyId = nullptr, gStatus = nullptr, gCall = nullptr, gSoundSettings = nullptr;
HWND gBioStatus = nullptr, gBioPreview = nullptr, gBioCheckAdd = nullptr, gBioOpen = nullptr, gBioCopy = nullptr, gBioDisable = nullptr;
HFONT gFont = nullptr;
int gThemeId = VRC_THEME_CLASSIC;
HBRUSH gThemeWindowBrush = nullptr, gThemeSurfaceBrush = nullptr;
int gActiveTab = kTabPrivate;
std::wstring gAccountId, gUsername;
std::wstring gDataDirectory, gSavedataPath, gConsentPath, gSoundProfilePath, gGroupListPath, gBioSettingsPath, gTcSettingsPath, gFriendLinksPath;
std::mutex gFriendLinksMutex;
void clearPersistedVrchatDisplayNames();
std::map<std::wstring, std::vector<std::wstring>> gConversationHistory;
std::wstring gCurrentConversationKey;
std::map<uint32_t, std::wstring> gFriendLabels;
std::map<uint32_t, std::wstring> gGroupLabels;
std::map<uint32_t, unsigned int> gFriendUnread;
std::map<uint32_t, unsigned int> gGroupUnread;
std::wstring gToxIdHex, gBioMarker, gCurrentBio;
bool gBioLoaded = false;
bool gBioAutoDetectionDisabled = false;
bool gBioWarningShown = false;
bool gBioInitialAppendPromptShown = false;

struct UiEvent { int type = 0; std::wstring text; uint32_t id = 0; std::wstring extra; };
// UI スレッドと Tox ワーカーで共有する、子ページ HWND を保護する。
// PostMessage は非同期なので、このロックを保持するのは HWND の取得と
// キュー投入の間だけ。UI スレッドの処理待ちには使わない。
std::mutex gEventMutex;

void postEvent(int type, const std::wstring& text, uint32_t id = 0, const std::wstring& extra = L"") {
    std::unique_ptr<UiEvent> event(new UiEvent{type, text, id, extra});
    std::lock_guard<std::mutex> lock(gEventMutex);
    const HWND target = gMain;
    if (!target || !IsWindow(target)) return;
    if (PostMessageW(target, WM_TC_EVENT, 0, reinterpret_cast<LPARAM>(event.get())))
        event.release();
}

std::wstring widenUtf8(const std::string& value) {
    if (value.empty()) return L"";
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return L"[文字編碼錯誤]";
    std::wstring result(static_cast<size_t>(count), L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), &result[0], count);
    return result;
}

std::string narrowUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int count = WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (count <= 0) return {};
    std::string result(static_cast<size_t>(count), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), &result[0], count, nullptr, nullptr);
    return result;
}

std::wstring readControl(HWND control) {
    const int length = GetWindowTextLengthW(control);
    std::wstring result(static_cast<size_t>(std::max(0, length)) + 1, L'\0');
    if (length > 0) GetWindowTextW(control, &result[0], length + 1);
    result.resize(static_cast<size_t>(std::max(0, length)));
    return result;
}

std::wstring makeBioMarker(const std::wstring& toxId) {
    if (toxId.size() != 76) return L"";
    for (wchar_t c : toxId) {
        if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F'))) return L"";
    }
    return L"<MNATC/" + toxId + L"/USR>";
}

std::wstring toxIdFromBioMarker(const std::wstring& marker) {
    return VrcClassicTcBioMarker::idFromMarker(marker);
}

std::wstring findTcMarkerIdInBio(const std::wstring& bio) {
    std::wstring id;
    VrcClassicTcBioMarker::findId(bio, id);
    return id;
}

bool bioContainsAnyTcMarker(const std::wstring& bio) {
    return !findTcMarkerIdInBio(bio).empty();
}

bool endsWithBioMarkerLine(const std::wstring& bio, const std::wstring&) {
    // すでに有効なマーカーがあれば、現在のローカル Tox ID と一致するかに関係なく優先する。
    // 確認せずに2つ目を追加しない。
    return bioContainsAnyTcMarker(bio);
}

std::wstring bioMarkerCandidate(const std::wstring& bio, const std::wstring& marker) {
    if (bio.empty()) return marker;
    if (endsWithBioMarkerLine(bio, marker)) return bio;
    const bool alreadyHasLineBreak = bio.back() == L'\r' || bio.back() == L'\n';
    return bio + (alreadyHasLineBreak ? L"" : L"\r\n") + marker;
}

bool copyTextToClipboard(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    const size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (!memory) { CloseClipboard(); return false; }
    void* pointer = GlobalLock(memory);
    if (!pointer) { GlobalFree(memory); CloseClipboard(); return false; }
    memcpy(pointer, text.c_str(), bytes);
    GlobalUnlock(memory);
    if (!SetClipboardData(CF_UNICODETEXT, memory)) { GlobalFree(memory); CloseClipboard(); return false; }
    CloseClipboard();
    return true;
}

void updateBioPanel() {
    if (gBioPreview) SetWindowTextW(gBioPreview, gBioLoaded ? gCurrentBio.c_str() : L"尚未讀取 VRChat 個人簡介。");
    if (!gBioStatus) return;
    if (gBioAutoDetectionDisabled) {
        SetWindowTextW(gBioStatus, L"已停用本人 VRChat Bio 標記檢查與更新；好友 Bio 背景掃描由「程式設定 → TC 通訊」中的獨立開關管理。");
        if (gBioCheckAdd) EnableWindow(gBioCheckAdd, FALSE);
        return;
    }
    if (!gBioLoaded || gBioMarker.empty()) {
        SetWindowTextW(gBioStatus, L"VRChat 簡介：尚未檢查。TC 會先讀取目前簡介並計算追加空間，不會自行寫入。");
        if (gBioCheckAdd) EnableWindow(gBioCheckAdd, !gBioMarker.empty());
        return;
    }
    if (gBioCheckAdd) EnableWindow(gBioCheckAdd, TRUE);
    const size_t used = gCurrentBio.size(); // Windows / JavaScript の文字列長と同じく、UTF-16 のコード単位で数える。
    const std::wstring existingTcId = findTcMarkerIdInBio(gCurrentBio);
    if (!existingTcId.empty()) {
        const std::wstring note = existingTcId == toxIdFromBioMarker(gBioMarker)
            ? (L"簡介已包含目前 TC 身分的辨識碼。長度：" + std::to_wstring(used) + L" / 512；不會重複追加。")
            : (L"簡介已包含另一個有效 TC 辨識碼；為避免重複或身分衝突，不會再追加。長度：" + std::to_wstring(used) + L" / 512。" );
        SetWindowTextW(gBioStatus, note.c_str());
        return;
    }
    const bool endsWithBreak = !gCurrentBio.empty() && (gCurrentBio.back() == L'\r' || gCurrentBio.back() == L'\n');
    const size_t separatorLength = gCurrentBio.empty() || endsWithBreak ? 0 : 2;
    const size_t needed = gBioMarker.size() + separatorLength;
    const size_t total = used + needed;
    std::wstring text = L"VRChat 簡介：" + std::to_wstring(used) + L" / 512；TC 辨識碼需要 " +
        std::to_wstring(needed) + L" 個字元，追加後為 " + std::to_wstring(total) + L" / 512。";
    if (total <= kVrchatBioMaxLength) text += L" 空間足夠，可一鍵加入。";
    else text += L" 空間不足，請先修改簡介、複製標記後手動貼上，或停用本人 Bio 標記功能。";
    SetWindowTextW(gBioStatus, text.c_str());
}

void openOwnVrchatProfile(HWND owner) {
    if (gAccountId.empty()) return;
    const std::wstring url = L"https://vrchat.com/home/user/" + gAccountId;
    ShellExecuteW(owner, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

bool persistBioDetectionDisabled(bool disabled) {
    if (gBioSettingsPath.empty() || !WritePrivateProfileStringW(L"ProfileLink", L"DisableBioDetection", disabled ? L"1" : L"0", gBioSettingsPath.c_str())) {
        if (gBioStatus) SetWindowTextW(gBioStatus, L"無法保存 Bio 設定：TC 本機資料夾不可寫入。請檢查 LocalAppData\\VRCClassic\\TC 的權限；設定未變更。");
        return false;
    }
    if (!WritePrivateProfileStringW(nullptr, nullptr, nullptr, gBioSettingsPath.c_str())) {
        if (gBioStatus) SetWindowTextW(gBioStatus, L"Bio 設定已提交但無法確認寫入磁碟；為避免狀態不一致，請重新啟動後檢查。");
        return false;
    }
    wchar_t verify[8]{};
    GetPrivateProfileStringW(L"ProfileLink", L"DisableBioDetection", L"?", verify, static_cast<DWORD>(std::size(verify)), gBioSettingsPath.c_str());
    const bool stored = wcscmp(verify, disabled ? L"1" : L"0") == 0;
    if (!stored) {
        if (gBioStatus) SetWindowTextW(gBioStatus, L"Bio 設定寫入驗證失敗；設定未套用。");
        return false;
    }
    gBioAutoDetectionDisabled = disabled;
    updateBioPanel();
    return true;
}

void appendLog(const std::wstring& message) {
    // 動作上のメッセージはステータス行へ出す。
    // 会話ログに混ぜると、チャット本文と勘違いされてしまう。
    if (gStatus) SetWindowTextW(gStatus, message.c_str());
}

std::mutex gScanDiagnosticMutex;
std::atomic<bool> gScanDiagnosticFailureReported{ false };
void appendScanDiagnostic(const std::wstring& message) {
    if (gDataDirectory.empty() || message.empty()) return;
    std::lock_guard<std::mutex> lock(gScanDiagnosticMutex);
    SYSTEMTIME now{}; GetLocalTime(&now);
    auto twoDigits = [](WORD value) { return (value < 10 ? std::string("0") : std::string()) + std::to_string(value); };
    const std::string prefix = std::to_string(now.wYear) + "-" + twoDigits(now.wMonth) + "-" +
        twoDigits(now.wDay) + " " + twoDigits(now.wHour) + ":" + twoDigits(now.wMinute) + ":" +
        twoDigits(now.wSecond) + " ";
    const std::string body = narrowUtf8(message);
    const std::string line = prefix + body + "\r\n";
    const std::wstring path = gDataDirectory + L"\\friend-bio-diagnostics.log";
    HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        if (!gScanDiagnosticFailureReported.exchange(true))
            postEvent(2, L"掃描診斷檔無法建立／開啟：" + path + L"（Windows 錯誤 " + std::to_wstring(error) + L"）。請檢查資料夾權限。", 0);
        return;
    }
    DWORD written = 0;
    const BOOL writeOk = WriteFile(file, line.data(), static_cast<DWORD>(line.size()), &written, nullptr) &&
        written == line.size() && FlushFileBuffers(file);
    const DWORD error = writeOk ? ERROR_SUCCESS : GetLastError();
    CloseHandle(file);
    if (!writeOk && !gScanDiagnosticFailureReported.exchange(true))
        postEvent(2, L"掃描診斷檔寫入失敗：" + path + L"（Windows 錯誤 " + std::to_wstring(error) + L"）。", 0);
}

void showBioInsufficientSpaceChoice(HWND hwnd, const std::wstring& bio) {
    const std::wstring candidate = bioMarkerCandidate(bio, gBioMarker);
    const size_t used = bio.size();
    const size_t required = candidate.size() > used ? candidate.size() - used : 0;
    const size_t available = used >= kVrchatBioMaxLength ? 0 : kVrchatBioMaxLength - used;
    const std::wstring warning = L"VRChat 個人簡介空間不足。\n\n目前使用：" + std::to_wstring(used) + L" / 512\n" +
        L"追加 TC 辨識碼需要：" + std::to_wstring(required) + L" 個字元\n" +
        L"目前剩餘：" + std::to_wstring(available) + L" 個字元\n\n" +
        L"請先修改／縮短 VRChat 網站上的簡介，再返回 TC 按「檢查並自動加入」。\n\n" +
        L"選「是」開啟網站修改；選「否」複製辨識碼，之後可以手動貼到 VRChat 個人簡介；選「取消」則停用簡介自動辨識；TC 仍可透過好友 Bio 配對使用，手動 TC ID 入口則預設隱藏，需至程式設定啟用進階功能。";
    const int choice = MessageBoxW(hwnd, warning.c_str(), L"VRC Classic — TC 簡介空間不足",
        MB_YESNOCANCEL | MB_ICONWARNING | MB_DEFBUTTON1);
    gBioWarningShown = true;
    if (choice == IDYES) {
        openOwnVrchatProfile(hwnd);
        SetWindowTextW(gBioStatus, L"請在 VRChat 網站修改並儲存簡介；完成後返回 TC，按「檢查並自動加入」。按鈕會重新讀取最新簡介、檢查 512 字元限制，空間足夠時自動追加標記。");
    } else if (choice == IDNO) {
        if (copyTextToClipboard(hwnd, gBioMarker))
            MessageBoxW(hwnd, L"TC 辨識碼已複製。你可以之後手動貼到簡介尾端。", L"VRC Classic — TC", MB_OK | MB_ICONINFORMATION);
        else
            MessageBoxW(hwnd, L"複製失敗。請稍後再試，或使用 TC 頁面上方的「複製 TC 標記」按鈕。", L"VRC Classic — TC", MB_OK | MB_ICONWARNING);
    } else if (choice == IDCANCEL) {
        if (gBioDisable) SendMessageW(gBioDisable, BM_SETCHECK, BST_CHECKED, 0);
        if (persistBioDetectionDisabled(true))
            appendLog(L"使用者選擇不使用簡介自動辨識；TC 仍可透過手動 TC ID 聯絡人。");
    }
}

std::wstring formatPathError(const std::wstring& path, DWORD error) {
    wchar_t message[512]{};
    const DWORD length = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, error, 0, message, static_cast<DWORD>(std::size(message)), nullptr);
    std::wstring result = L"無法建立／存取資料夾：" + path + L"（Windows 錯誤 " + std::to_wstring(error) + L"）";
    if (length) { result += L"："; result += message; }
    return result;
}

void migrateLegacyTcFiles(const std::wstring& localAccountDir, const std::wstring& accountComponent) {
    wchar_t roaming[MAX_PATH]{};
    if (SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, roaming) != S_OK || !roaming[0]) return;
    const std::wstring legacyDir = std::wstring(roaming) + L"\\VRCClassic\\TC\\" + accountComponent;
    const std::wstring pattern = legacyDir + L"\\*";
    WIN32_FIND_DATAW findData{};
    HANDLE find = FindFirstFileW(pattern.c_str(), &findData);
    if (find == INVALID_HANDLE_VALUE) return; // 保存データがまだない、または古い Roaming 側へアクセスできない場合。
    do {
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (findData.cFileName[0] == L'.') continue;
        const std::wstring source = legacyDir + L"\\" + findData.cFileName;
        const std::wstring destination = localAccountDir + L"\\" + findData.cFileName;
        if (GetFileAttributesW(destination.c_str()) != INVALID_FILE_ATTRIBUTES) continue;
        // 新しいホスト側ですでに書かれた内容は上書きしない。
        // 古いファイルはロールバック用にそのまま残す。
        if (CopyFileW(source.c_str(), destination.c_str(), TRUE)) {
            const DWORD copiedAttributes = GetFileAttributesW(destination.c_str());
            if (copiedAttributes != INVALID_FILE_ATTRIBUTES && (copiedAttributes & FILE_ATTRIBUTE_READONLY))
                SetFileAttributesW(destination.c_str(), copiedAttributes & ~FILE_ATTRIBUTE_READONLY);
        }
    } while (FindNextFileW(find, &findData));
    FindClose(find);
}

bool initializePaths(std::wstring* errorOut = nullptr) {
    const std::wstring component = VrcClassicSafeStorageComponent(gAccountId);
    std::wstring accountDir;
    DWORD error = ERROR_SUCCESS;
    if (!VrcClassicGetWritableTcAccountDirectory(gAccountId, accountDir, &error)) {
        if (errorOut) *errorOut = formatPathError(L"LocalAppData／使用者設定檔根目錄\\VRCClassic\\TC\\" + component, error) +
            L"；LocalAppData 與使用者設定檔根目錄都無法通過實際寫入測試，TC 已停止初始化。為保護防重複紀錄，不會使用可能遭清理的 TEMP 資料夾。請檢查 Windows ACL、受控資料夾存取及安全軟體。";
        return false;
    }

    gDataDirectory = accountDir;
    gSavedataPath = gDataDirectory + L"\\tc-identity.dpapi";
    gConsentPath = gDataDirectory + L"\\tc-consent-v3.txt";
    gSoundProfilePath = gDataDirectory + L"\\sounds.ini";
    gBioSettingsPath = gDataDirectory + L"\\profile-link.ini";
    gGroupListPath = gDataDirectory + L"\\public-groups.txt";
    gTcSettingsPath = gDataDirectory + L"\\tc-settings.ini";
    gFriendLinksPath = gDataDirectory + L"\\friend-links.ini";

    // 移行先にデータがない場合だけ、既存データを取り込む。
    // 以前の Roaming AppData にあるファイルもここで移行する。
    migrateLegacyTcFiles(gDataDirectory, component);

    const DWORD attributes = GetFileAttributesW(gBioSettingsPath.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY))
        SetFileAttributesW(gBioSettingsPath.c_str(), attributes & ~FILE_ATTRIBUTE_READONLY);
    HANDLE guardProbe = CreateFileW(gBioSettingsPath.c_str(), GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (guardProbe == INVALID_HANDLE_VALUE) {
        const DWORD openError = GetLastError();
        if (errorOut) *errorOut = formatPathError(gBioSettingsPath, openError) + L"；profile-link.ini 無法以讀寫方式開啟。";
        return false;
    }
    CloseHandle(guardProbe);
#ifdef TC_WITH_TOXCORE
    clearPersistedVrchatDisplayNames();
#endif
    return true;
}

bool writeBytesAtomic(const std::wstring& path, const std::vector<uint8_t>& bytes) {
    const std::wstring temp = path + L".tmp";
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const BOOL ok = bytes.empty() ? TRUE : WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr);
    FlushFileBuffers(file); CloseHandle(file);
    if (!ok || written != bytes.size()) { DeleteFileW(temp.c_str()); return false; }
    if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp.c_str()); return false;
    }
    return true;
}

bool readBytes(const std::wstring& path, std::vector<uint8_t>& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !out.empty();
}

bool hasConsent() {
    const DWORD attributes = GetFileAttributesW(gConsentPath.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool grantConsent() {
    static const char consent[] = "VRC Classic TC consent v3\r\n";
    std::vector<uint8_t> bytes(consent, consent + sizeof(consent) - 1);
    return writeBytesAtomic(gConsentPath, bytes);
}

#ifdef TC_WITH_TOXCORE
struct Command {
    enum Kind { AddFriend, AcceptFriendRequest, RemoveFriend, SendPrivate, JoinGroup, CreateGroup, SendPublic, LeaveGroup, ReadBio, AppendBioMarker, ImportDiscoveredFriends, Stop } kind = Stop;
    std::string text;
    uint32_t number = 0;
};
std::mutex gCommandMutex;
std::condition_variable gCommandCv;
std::queue<Command> gCommands;
std::thread gToxThread;
std::thread gBioScanThread;
std::atomic<bool> gStopBioScan{false};
std::atomic<bool> gManualScanRequested{false};
std::atomic<bool> gTcSettingsChanged{false};
std::mutex gBioScanWaitMutex;
std::condition_variable gBioScanWaitCv;
std::map<uint32_t, std::string> gFriendPublicKeys;
std::mutex gFriendKeyMutex;
std::atomic<bool> gThreadStarted{false};

void enqueue(Command command) {
    {
        std::lock_guard<std::mutex> lock(gCommandMutex);
        gCommands.push(std::move(command));
    }
    gCommandCv.notify_one();
}

void queueBioRead(bool userRequested) {
    if (gBioAutoDetectionDisabled || gBioMarker.empty()) return;
    Command command; command.kind = Command::ReadBio; command.number = userRequested ? 1u : 0u;
    enqueue(std::move(command));
}

void queueBioAppend() {
    if (gBioAutoDetectionDisabled || gBioMarker.empty()) return;
    Command command; command.kind = Command::AppendBioMarker; command.text = narrowUtf8(gBioMarker);
    enqueue(std::move(command));
}

std::string bytesToHex(const uint8_t* data, size_t length) {
    static const char digits[] = "0123456789ABCDEF";
    std::string out; out.reserve(length * 2);
    for (size_t i = 0; i < length; ++i) { out.push_back(digits[data[i] >> 4]); out.push_back(digits[data[i] & 15]); }
    return out;
}

int hexValue(wchar_t c) {
    if (c >= L'0' && c <= L'9') return c - L'0';
    if (c >= L'a' && c <= L'f') return c - L'a' + 10;
    if (c >= L'A' && c <= L'F') return c - L'A' + 10;
    return -1;
}

template<size_t N>
bool parseHex(const std::string& hex, uint8_t (&out)[N]) {
    if (hex.size() != N * 2) return false;
    for (size_t i = 0; i < N; ++i) {
        const int hi = hexValue(static_cast<unsigned char>(hex[i]));
        const int lo = hexValue(static_cast<unsigned char>(hex[i + 1]));
        if (hi < 0 || lo < 0) return false;
        out[i] = static_cast<uint8_t>((hi << 4) | lo);
    }
    return true;
}

std::vector<std::string> readSavedGroupIds() {
    std::vector<std::string> ids;
    std::ifstream file(gGroupListPath, std::ios::binary);
    std::string line;
    while (std::getline(file, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) line.pop_back();
        size_t first = 0;
        while (first < line.size() && (line[first] == ' ' || line[first] == '\t')) ++first;
        if (first) line.erase(0, first);
        if (line.size() == TOX_GROUP_CHAT_ID_SIZE * 2) {
            std::transform(line.begin(), line.end(), line.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            if (std::find(ids.begin(), ids.end(), line) == ids.end()) ids.push_back(line);
        }
    }
    return ids;
}

bool persistGroupId(const std::string& id) {
    if (id.size() != TOX_GROUP_CHAT_ID_SIZE * 2) return false;
    std::vector<std::string> ids = readSavedGroupIds();
    if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
    std::string content;
    for (const std::string& entry : ids) content += entry + "\r\n";
    std::vector<uint8_t> bytes(content.begin(), content.end());
    return writeBytesAtomic(gGroupListPath, bytes);
}

bool removePersistedGroupId(const std::string& id) {
    if (id.size() != TOX_GROUP_CHAT_ID_SIZE * 2) return false;
    std::vector<std::string> ids = readSavedGroupIds();
    std::string normalized = id;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    const size_t before = ids.size();
    ids.erase(std::remove(ids.begin(), ids.end(), normalized), ids.end());
    std::string content;
    for (const std::string& entry : ids) content += entry + "\r\n";
    std::vector<uint8_t> bytes(content.begin(), content.end());
    return before != ids.size() ? writeBytesAtomic(gGroupListPath, bytes) : true;
}

bool protectSavedata(const std::vector<uint8_t>& plain) {
    if (plain.empty() || plain.size() > MAXDWORD) return false;
    DATA_BLOB input{}; input.cbData = static_cast<DWORD>(plain.size()); input.pbData = const_cast<BYTE*>(plain.data());
    DATA_BLOB output{};
    if (!CryptProtectData(&input, L"VRC Classic TC identity", nullptr, nullptr, nullptr,
            CRYPTPROTECT_UI_FORBIDDEN, &output)) return false;
    std::vector<uint8_t> encrypted(output.pbData, output.pbData + output.cbData);
    const BOOL freed = LocalFree(output.pbData) == nullptr;
    return freed && writeBytesAtomic(gSavedataPath, encrypted);
}

bool unprotectSavedata(std::vector<uint8_t>& plain, bool& exists) {
    std::vector<uint8_t> encrypted;
    exists = readBytes(gSavedataPath, encrypted);
    if (!exists) return true;
    if (encrypted.size() > MAXDWORD) return false;
    DATA_BLOB input{}; input.cbData = static_cast<DWORD>(encrypted.size()); input.pbData = encrypted.data();
    DATA_BLOB output{}; LPWSTR description = nullptr;
    if (!CryptUnprotectData(&input, &description, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN, &output)) {
        if (description) LocalFree(description);
        return false;
    }
    if (description) LocalFree(description);
    plain.assign(output.pbData, output.pbData + output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
    SecureZeroMemory(encrypted.data(), encrypted.size());
    return !plain.empty();
}

bool saveTox(Tox* tox) {
    if (!tox) return false;
    const size_t size = tox_get_savedata_size(tox);
    if (size == 0 || size > MAXDWORD) return false;
    std::vector<uint8_t> plain(size);
    tox_get_savedata(tox, plain.data());
    const bool ok = protectSavedata(plain);
    SecureZeroMemory(plain.data(), plain.size());
    return ok;
}

std::string getFriendName(Tox* tox, Tox_Friend_Number friendNumber) {
    Tox_Err_Friend_Query error{};
    const size_t length = tox_friend_get_name_size(tox, friendNumber, &error);
    if (error != TOX_ERR_FRIEND_QUERY_OK || length == 0 || length > TOX_MAX_NAME_LENGTH) return "";
    std::vector<uint8_t> name(length);
    if (!tox_friend_get_name(tox, friendNumber, name.data(), &error) || error != TOX_ERR_FRIEND_QUERY_OK) return "";
    return std::string(reinterpret_cast<const char*>(name.data()), name.size());
}

std::string getFriendPublicKeyHex(Tox* tox, Tox_Friend_Number friendNumber) {
    Tox_Public_Key publicKey{};
    Tox_Err_Friend_Get_Public_Key error{};
    if (!tox_friend_get_public_key(tox, friendNumber, publicKey, &error) || error != TOX_ERR_FRIEND_GET_PUBLIC_KEY_OK) return {};
    return bytesToHex(publicKey, sizeof(publicKey));
}

std::wstring tcSoundPath(int index) {
    static const wchar_t* keys[] = {L"MessageIn",L"MessageOut",L"CallOut",L"CallIn",L"CallError",L"MessageError"};
    static const wchar_t* files[] = {L"message_in.wav",L"message_out.wav",L"call_out.wav",L"call_in.wav",L"call_error.wav",L"message_error.wav"};
    if (index < 0 || index >= 6) return L"";
    wchar_t custom[MAX_PATH * 4]{};
    GetPrivateProfileStringW(L"Sounds", keys[index], L"", custom, static_cast<DWORD>(std::size(custom)), gTcSettingsPath.c_str());
    if (custom[0] && GetFileAttributesW(custom) != INVALID_FILE_ATTRIBUTES) return custom;
    wchar_t module[MAX_PATH]{}; DWORD length = GetModuleFileNameW(nullptr, module, MAX_PATH);
    if (!length || length >= MAX_PATH) return L"";
    std::wstring base(module, length); const size_t slash = base.find_last_of(L"\\/");
    if (slash != std::wstring::npos) base.resize(slash);
    return base + L"\\TC\\sounds\\" + files[index];
}

void playAudioFile(const std::wstring& path, const wchar_t* alias) {
    if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    const size_t dot = path.find_last_of(L'.');
    std::wstring extension = dot == std::wstring::npos ? L"" : path.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    std::wstring closeCommand = L"close "; closeCommand += alias;
    mciSendStringW(closeCommand.c_str(), nullptr, 0, nullptr);
    if (extension == L".wav") {
        if (!PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT))
            PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
    } else if (extension == L".mp3") {
        std::wstring openCommand = L"open \"" + path + L"\" type mpegvideo alias " + alias;
        if (mciSendStringW(openCommand.c_str(), nullptr, 0, nullptr) == 0) {
            std::wstring playCommand = L"play "; playCommand += alias;
            if (mciSendStringW(playCommand.c_str(), nullptr, 0, nullptr) != 0) {
                std::wstring closeAfterFailure = L"close "; closeAfterFailure += alias;
                mciSendStringW(closeAfterFailure.c_str(), nullptr, 0, nullptr);
                PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
            }
        } else PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
    }
}

void playTcSound(int index) { playAudioFile(tcSoundPath(index), L"VRCClassicTCMp3"); }

std::wstring friendLinkSection(const std::string& publicKey) {
    return L"Friend_" + widenUtf8(publicKey);
}
std::wstring vrchatFriendLabel(const std::string& publicKey) {
    if (GetPrivateProfileIntW(L"Privacy", L"ShowVrchatNames", 1, gTcSettingsPath.c_str()) == 0) return L"";
    wchar_t name[512]{};
    const std::wstring section = friendLinkSection(publicKey);
    {
        std::lock_guard<std::mutex> lock(gFriendLinksMutex);
        GetPrivateProfileStringW(section.c_str(), L"DisplayName", L"", name, static_cast<DWORD>(std::size(name)), gFriendLinksPath.c_str());
    }
    return name[0] ? std::wstring(L"VRChat：") + name : L"";
}
void storeFriendLink(const std::string& publicKey, const std::wstring& userId, const std::wstring& displayName, const wchar_t* source = L"VRChat") {
    if (publicKey.empty() || (userId.empty() && (!source || _wcsicmp(source, L"Manual") != 0))) return;
    const std::wstring section = friendLinkSection(publicKey);
    std::lock_guard<std::mutex> lock(gFriendLinksMutex);
    const bool keepVrchatNames = GetPrivateProfileIntW(L"Privacy", L"ShowVrchatNames", 1, gTcSettingsPath.c_str()) != 0;
    WritePrivateProfileStringW(section.c_str(), L"UserId", userId.c_str(), gFriendLinksPath.c_str());
    WritePrivateProfileStringW(section.c_str(), L"DisplayName", keepVrchatNames ? displayName.c_str() : L"", gFriendLinksPath.c_str());
    WritePrivateProfileStringW(section.c_str(), L"LastMatched", std::to_wstring(static_cast<unsigned long long>(time(nullptr))).c_str(), gFriendLinksPath.c_str());
    if (source && *source) WritePrivateProfileStringW(section.c_str(), L"Source", source, gFriendLinksPath.c_str());
}

bool isManualOnlyContact(const std::string& publicKey) {
    if (publicKey.empty()) return false;
    wchar_t source[32]{};
    const std::wstring section = friendLinkSection(publicKey);
    std::lock_guard<std::mutex> lock(gFriendLinksMutex);
    GetPrivateProfileStringW(section.c_str(), L"Source", L"", source,
        static_cast<DWORD>(std::size(source)), gFriendLinksPath.c_str());
    return _wcsicmp(source, L"Manual") == 0;
}

void setFriendRemovalAvailability() {
    if (!gRemoveFriend || !gFriends) return;
    const bool advanced = GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) != 0;
    std::string publicKey;
    bool manualOnly = false;
    if (advanced) {
        const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
        if (selected != LB_ERR) {
            const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
            { std::lock_guard<std::mutex> lock(gFriendKeyMutex); const auto it = gFriendPublicKeys.find(number); if (it != gFriendPublicKeys.end()) publicKey = it->second; }
            manualOnly = isManualOnlyContact(publicKey);
        }
    }
    ShowWindow(gRemoveFriend, advanced && manualOnly ? SW_SHOW : SW_HIDE);
    EnableWindow(gRemoveFriend, advanced && manualOnly ? TRUE : FALSE);
}

void clearPersistedVrchatDisplayNames() {
    if (GetPrivateProfileIntW(L"Privacy", L"ShowVrchatNames", 1, gTcSettingsPath.c_str()) != 0) return;
    std::vector<wchar_t> sections(32768, L'\0');
    const DWORD length = GetPrivateProfileSectionNamesW(sections.data(), static_cast<DWORD>(sections.size()), gFriendLinksPath.c_str());
    if (length == 0 || length >= sections.size() - 2) return;
    std::lock_guard<std::mutex> lock(gFriendLinksMutex);
    for (const wchar_t* section = sections.data(); *section; section += wcslen(section) + 1) {
        if (_wcsnicmp(section, L"Friend_", 7) == 0)
            WritePrivateProfileStringW(section, L"DisplayName", L"", gFriendLinksPath.c_str());
    }
}

std::wstring soundSectionForKey(const std::string& publicKeyHex) {
    return L"Contact_" + widenUtf8(publicKeyHex);
}

void playMessageSoundForFriend(Tox* tox, Tox_Friend_Number friendNumber) {
    (void)tox;
    std::string publicKey;
    {
        std::lock_guard<std::mutex> lock(gFriendKeyMutex);
        auto it = gFriendPublicKeys.find(friendNumber);
        if (it != gFriendPublicKeys.end()) publicKey = it->second;
    }
    if (!publicKey.empty()) {
        const std::wstring section = soundSectionForKey(publicKey);
        wchar_t custom[MAX_PATH * 4]{};
        GetPrivateProfileStringW(section.c_str(), L"MessageWav", L"", custom,
            static_cast<DWORD>(std::size(custom)), gSoundProfilePath.c_str());
        if (custom[0] && GetFileAttributesW(custom) != INVALID_FILE_ATTRIBUTES) {
            playAudioFile(custom, L"VRCClassicTCContactMp3");
            return;
        }
    }
    playTcSound(0);
}

void onFriendRequest(Tox*, const Tox_Public_Key publicKey, const uint8_t message[], size_t length, void*) {
    (void)message; (void)length;
    postEvent(7, L"收到新的 TC 聯絡人請求。要接受這個 TC ID 嗎？", 0,
        widenUtf8(bytesToHex(publicKey, TOX_PUBLIC_KEY_SIZE)));
}

void onFriendMessage(Tox* tox, Tox_Friend_Number friendNumber, Tox_Message_Type,
    const uint8_t message[], size_t length, void*) {
    const std::string body(reinterpret_cast<const char*>(message), length);
    std::string name = getFriendName(tox, friendNumber);
    if (name.empty()) name = "Friend #" + std::to_string(friendNumber);
    playMessageSoundForFriend(tox, friendNumber);
    postEvent(20, widenUtf8(body), friendNumber, L"IN|" + widenUtf8(name));
}

void onGroupMessage(Tox*, Tox_Group_Number groupNumber, Tox_Group_Peer_Number peerNumber,
    Tox_Message_Type, const uint8_t message[], size_t length, Tox_Group_Message_Id, void*) {
    const std::string body(reinterpret_cast<const char*>(message), length);
    playTcSound(0);
    postEvent(21, widenUtf8(body), groupNumber, L"IN|" + std::to_wstring(peerNumber));
}

void onSelfConnection(Tox*, Tox_Connection connection, void*) {
    if (connection == TOX_CONNECTION_NONE) postEvent(1, L"TC 網路：尚未連線／正在重新尋找節點。", 0);
    else if (connection == TOX_CONNECTION_UDP) postEvent(1, L"TC 網路：UDP 已連線。", 1);
    else if (connection == TOX_CONNECTION_TCP) postEvent(1, L"TC 網路：TCP 已連線。", 1);
}

void registerFriend(Tox* tox, Tox_Friend_Number number) {
    std::string name = getFriendName(tox, number);
    if (name.empty()) name = "Friend #" + std::to_string(number);
    const std::string publicKey = getFriendPublicKeyHex(tox, number);
    if (!publicKey.empty()) {
        std::lock_guard<std::mutex> lock(gFriendKeyMutex);
        gFriendPublicKeys[number] = publicKey;
    }
    const std::wstring linked = vrchatFriendLabel(publicKey);
    const std::wstring label = linked.empty() ? widenUtf8(name) : (linked + L" — " + widenUtf8(name));
    postEvent(3, label, number, widenUtf8(publicKey));
}

void registerGroup(Tox* tox, Tox_Group_Number number) {
    Tox_Err_Group_State_Query error{};
    const size_t length = tox_group_get_name_size(tox, number, &error);
    std::string name;
    if (error == TOX_ERR_GROUP_STATE_QUERY_OK && length > 0 && length <= TOX_GROUP_MAX_GROUP_NAME_LENGTH) {
        std::vector<uint8_t> buffer(length);
        if (tox_group_get_name(tox, number, buffer.data(), &error)) name.assign(reinterpret_cast<const char*>(buffer.data()), buffer.size());
    }
    if (name.empty()) name = "Public room #" + std::to_string(number);
    postEvent(4, widenUtf8(name), number);
}

void bioScanWorker() {
    // 定期スキャンは UI スレッドや Tox の反復処理とは別に動かす。
    // 自動検出を無効にしていても、手動要求が来たら同じワーカーを起こす。
    while (!gStopBioScan.load()) {
        gTcSettingsChanged.store(false);
        const bool manual = gManualScanRequested.exchange(false);
        const bool enabled = GetPrivateProfileIntW(L"Discovery", L"AutoScan", 1, gTcSettingsPath.c_str()) != 0;
        const int hoursRaw = GetPrivateProfileIntW(L"Discovery", L"IntervalHours", 12, gTcSettingsPath.c_str());
        const int hours = (std::max)(1, (std::min)(168, hoursRaw));
        bool retrySoon = false;
        if (manual || enabled) {
            postEvent(2, manual ? L"正在手動掃描 VRChat 好友的公開簡介……" : L"正在背景掃描 VRChat 好友的公開簡介……", 0);
            // 512 KiB の出力バッファはヒープへ置く。確保には nothrow を使い、
            // メモリ不足はワーカーからエラーとして返す。
            // 確保例外でプロセス全体を終了させないため。
            std::unique_ptr<wchar_t[]> records(new (std::nothrow) wchar_t[262144]{});
            if (!records) {
                retrySoon = true;
                postEvent(2, L"記憶體不足，無法配置好友 Bio 掃描緩衝區；稍後會自動重試。", 0);
            } else {
                wchar_t error[2048]{};
                const int count = VRCClassicHost_ScanFriendsForTc(gAccountId.c_str(), records.get(),
                    262144u, error, static_cast<unsigned int>(std::size(error)));
                if (count >= 0) {
                    const std::string payload = narrowUtf8(records.get());
                    size_t payloadRecords = 0;
                    if (!payload.empty()) {
                        payloadRecords = 1;
                        for (char c : payload) if (c == '\n') ++payloadRecords;
                    }
                    if (count > 0 && (payload.empty() || payloadRecords != static_cast<size_t>(count))) {
                        const std::wstring problem = L"好友 Bio 掃描找到 " + std::to_wstring(count) +
                            L" 筆配對，但匯入資料只有 " + std::to_wstring(payloadRecords) + L" 筆；未送入 Tox，避免靜默遺漏。";
                        appendScanDiagnostic(problem);
                        postEvent(2, problem + L" 請提供 friend-bio-diagnostics.log。", 0);
                    } else {
                        if (count > 0) {
                            Command command; command.kind = Command::ImportDiscoveredFriends; command.text = payload;
                            enqueue(std::move(command));
                        }
                        std::wstring summary = count == 0 ? L"VRChat 好友 Bio 掃描完成：沒有找到 TC 辨識碼。" :
                            L"VRChat 好友 Bio 掃描完成：找到 " + std::to_wstring(count) +
                            L" 筆候選，已排入 TC 核心實際新增；稍後會顯示新增／失敗數量。";
                        if (error[0]) summary += L" " + std::wstring(error);
                        const std::wstring diagnostic(error);
                        const size_t apiFailurePos = diagnostic.find(L"API 失敗 ");
                        bool apiFailures = false;
                        if (apiFailurePos != std::wstring::npos) {
                            const size_t digitPos = apiFailurePos + wcslen(L"API 失敗 ");
                            apiFailures = digitPos >= diagnostic.size() || diagnostic[digitPos] != L'0' ||
                                (digitPos + 1 < diagnostic.size() && diagnostic[digitPos + 1] >= L'0' && diagnostic[digitPos + 1] <= L'9');
                        }
                        if (apiFailures || diagnostic.find(L"端點有") != std::wstring::npos) retrySoon = true;
                        appendScanDiagnostic(L"掃描摘要：" + std::wstring(error) +
                            L"；候選=" + std::to_wstring(count) +
                            L"；轉交 Tox 的資料列=" + std::to_wstring(payloadRecords));
                        postEvent(2, summary, static_cast<uint32_t>(count));
                    }
                } else {
                    retrySoon = true;
                    const std::wstring problem = L"VRChat 好友簡介掃描失敗：" + std::wstring(error);
                    appendScanDiagnostic(L"VRChat 好友 Bio 掃描失敗；詳細錯誤僅顯示於程式狀態列。");
                    postEvent(2, problem, 0);
                }
            }
        } else {
            postEvent(2, L"好友 Bio 背景掃描已停用；仍可按「立即掃描」手動尋找 TC 聯絡人。", 0);
        }
        std::unique_lock<std::mutex> lock(gBioScanWaitMutex);
        const auto scanWakeRequested = [] {
            return gStopBioScan.load() || gManualScanRequested.load() || gTcSettingsChanged.load();
        };
        if (retrySoon) gBioScanWaitCv.wait_for(lock, std::chrono::minutes(5), scanWakeRequested);
        else gBioScanWaitCv.wait_for(lock, std::chrono::hours(hours), scanWakeRequested);
    }
}

void importDiscoveredFriends(Tox* tox, const std::string& payload) {
    bool toxListChanged = false;
    uint8_t selfAddress[TOX_ADDRESS_SIZE]{};
    tox_self_get_address(tox, selfAddress);
    std::set<std::string> processedPublicKeys;
    size_t recordsSeen = 0, addedRequests = 0, alreadyLinked = 0, alreadyPending = 0;
    size_t addFailures = 0, invalidRecords = 0, selfIdsSkipped = 0, duplicateIds = 0;
    std::map<int, size_t> addErrorCounts;
    size_t begin = 0;
    while (begin < payload.size()) {
        size_t end = payload.find('\n', begin);
        if (end == std::string::npos) end = payload.size();
        std::string line = payload.substr(begin, end - begin);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        begin = end + 1;
        const size_t a = line.find('\t');
        const size_t b = a == std::string::npos ? a : line.find('\t', a + 1);
        if (a == std::string::npos || b == std::string::npos) { ++invalidRecords; continue; }
        ++recordsSeen;
        const std::string address = line.substr(0, a);
        const std::wstring userId = widenUtf8(line.substr(a + 1, b - a - 1));
        std::wstring displayName = widenUtf8(line.substr(b + 1));
        if (GetPrivateProfileIntW(L"Privacy", L"ShowVrchatNames", 1, gTcSettingsPath.c_str()) == 0) displayName.clear();
        if (address.size() != TOX_ADDRESS_SIZE * 2) { ++invalidRecords; continue; }
        uint8_t addressBytes[TOX_ADDRESS_SIZE]{};
        if (!parseHex(address, addressBytes)) { ++invalidRecords; continue; }
        // 友達がコピーした Bio に自分の TC ID が入っている場合もある。
        // ローカル ID へフレンド申請したり、自分自身へのリンクを作ったりしない。
        if (memcmp(addressBytes, selfAddress, TOX_PUBLIC_KEY_SIZE) == 0) { ++selfIdsSkipped; continue; }
        const std::string publicKey = bytesToHex(addressBytes, TOX_PUBLIC_KEY_SIZE);
        if (!processedPublicKeys.insert(publicKey).second) { ++duplicateIds; continue; }

        Tox_Public_Key key{};
        memcpy(key, addressBytes, sizeof(key));
        Tox_Err_Friend_By_Public_Key lookupError{};
        const Tox_Friend_Number existing = tox_friend_by_public_key(tox, key, &lookupError);
        if (lookupError == TOX_ERR_FRIEND_BY_PUBLIC_KEY_OK && existing != UINT32_MAX) {
            storeFriendLink(publicKey, userId, displayName);
            registerFriend(tox, existing);
            ++alreadyLinked;
            postEvent(2, L"已自動配對現有 TC 聯絡人與 VRChat 好友：「" + displayName + L"」。", 0);
            continue;
        }

        // VRChat の Bio に有効な TC マーカーがあることを、利用開始の意思表示として扱う。
        // VRC のフレンドなら自動で追加対象にするが、チャットを始めるには
        // 通常の Tox フレンド申請を相手が承認する必要がある。
        const uint8_t request[] = "VRC Classic TC via VRChat Bio";
        Tox_Err_Friend_Add addError{};
        const Tox_Friend_Number added = tox_friend_add(tox, addressBytes, request, sizeof(request) - 1, &addError);
        if (addError == TOX_ERR_FRIEND_ADD_OK && added != UINT32_MAX) {
            storeFriendLink(publicKey, userId, displayName);
            registerFriend(tox, added);
            toxListChanged = true;
            ++addedRequests;
            const std::wstring who = displayName.empty() ? L"VRChat 好友" : L"VRChat 好友「" + displayName + L"」";
            postEvent(2, L"已找到有效 TC ID，並自動向" + who + L"送出 TC 好友請求；對方接受後即可聊天。", 0);
        } else if (addError == TOX_ERR_FRIEND_ADD_ALREADY_SENT) {
            Tox_Err_Friend_By_Public_Key pendingLookupError{};
            const Tox_Friend_Number pending = tox_friend_by_public_key(tox, key, &pendingLookupError);
            if (pendingLookupError == TOX_ERR_FRIEND_BY_PUBLIC_KEY_OK && pending != UINT32_MAX)
                registerFriend(tox, pending);
            storeFriendLink(publicKey, userId, displayName);
            ++alreadyPending;
            const std::wstring who = displayName.empty() ? L"VRChat 好友" : L"VRChat 好友「" + displayName + L"」";
            postEvent(2, L"已找到" + who + L"的 TC ID；先前的好友請求已存在，不會重複送出。", 0);
        } else {
            ++addFailures;
            const int errorCode = static_cast<int>(addError);
            ++addErrorCounts[errorCode];
            const std::wstring who = displayName.empty() ? L"VRChat 好友" : L"VRChat 好友「" + displayName + L"」";
            postEvent(2, L"已找到" + who + L"的 TC ID，但自動送出好友請求失敗（Tox 錯誤碼 " +
                std::to_wstring(errorCode) + L"）。下次掃描會再次檢查。", 0);
        }
    }
    bool saved = true;
    if (toxListChanged) saved = saveTox(tox);
    std::wstring summary = L"TC 自動配對處理完成：掃描候選 " + std::to_wstring(recordsSeen) +
        L"；新送出好友請求 " + std::to_wstring(addedRequests) +
        L"；已存在聯絡人 " + std::to_wstring(alreadyLinked) +
        L"；先前已送出請求 " + std::to_wstring(alreadyPending) +
        L"；加入失敗 " + std::to_wstring(addFailures) +
        L"；重複／無效資料 " + std::to_wstring(duplicateIds + invalidRecords) +
        L"；自身 ID 略過 " + std::to_wstring(selfIdsSkipped) + L"。";
    if (!saved) summary += L" 注意：TC 聯絡人資料寫入失敗，請檢查本機 TC 資料夾權限。";
    if (!addErrorCounts.empty()) {
        summary += L" Tox 錯誤碼統計：";
        for (const auto& item : addErrorCounts)
            summary += L" " + std::to_wstring(item.first) + L"=" + std::to_wstring(item.second);
    }
    appendScanDiagnostic(summary);
    postEvent(2, summary, 0);
}

void processCommand(Tox* tox, const Command& command) {
    if (!tox) return;
    switch (command.kind) {
    case Command::AddFriend: {
        if (GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) == 0) {
            postEvent(1, L"手動加入 TC 聯絡人是進階功能，請先在「程式設定 → TC 通訊」啟用。", 0);
            break;
        }
        Tox_Address address{};
        if (!parseHex(command.text, address)) { postEvent(1, L"TC ID 格式錯誤：必須是 76 位十六進位字元。", 0); break; }
        uint8_t selfAddress[TOX_ADDRESS_SIZE]{}; tox_self_get_address(tox, selfAddress);
        if (memcmp(address, selfAddress, TOX_PUBLIC_KEY_SIZE) == 0) {
            postEvent(1, L"不能將自己的 TC ID 加入為聯絡人。", 0); break;
        }
        Tox_Public_Key publicKey{}; memcpy(publicKey, address, sizeof(publicKey));
        Tox_Err_Friend_By_Public_Key lookupError{};
        const Tox_Friend_Number existing = tox_friend_by_public_key(tox, publicKey, &lookupError);
        if (lookupError == TOX_ERR_FRIEND_BY_PUBLIC_KEY_OK && existing != UINT32_MAX) {
            registerFriend(tox, existing);
            postEvent(1, L"這個 TC ID 已在聯絡人清單中，不會重複送出請求。", 0); break;
        }
        const uint8_t request[] = "VRC Classic TC";
        Tox_Err_Friend_Add error{};
        const Tox_Friend_Number number = tox_friend_add(tox, address, request, sizeof(request) - 1, &error);
        if (error != TOX_ERR_FRIEND_ADD_OK) {
            postEvent(1, L"加入聯絡人失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
        } else {
            postEvent(1, L"已送出 TC 聯絡人請求。對方接受後才能開始私人聊天。", 0);
            registerFriend(tox, number);
            storeFriendLink(bytesToHex(address, TOX_PUBLIC_KEY_SIZE), L"", L"", L"Manual");
            saveTox(tox);
        }
        break;
    }
    case Command::RemoveFriend: {
        const std::string removalKey = getFriendPublicKeyHex(tox, command.number);
        if (!GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) || !isManualOnlyContact(removalKey)) {
            postEvent(1, L"安全限制：只能解除透過進階手動加入的 TC 聯絡人；VRChat 好友配對的 TC 聯絡人不可在此解除。", 0);
            break;
        }
        Tox_Err_Friend_Delete error{};
        if (!tox_friend_delete(tox, command.number, &error) || error != TOX_ERR_FRIEND_DELETE_OK)
            postEvent(1, L"解除 TC 聯絡人失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
        else {
            { std::lock_guard<std::mutex> lock(gFriendKeyMutex); gFriendPublicKeys.erase(command.number); }
            if (!removalKey.empty()) WritePrivateProfileStringW(friendLinkSection(removalKey).c_str(), nullptr, nullptr, gFriendLinksPath.c_str());
            saveTox(tox);
            postEvent(12, L"已解除 TC 聯絡人。", command.number);
        }
        break;
    }
    case Command::ImportDiscoveredFriends:
        importDiscoveredFriends(tox, command.text);
        break;
    case Command::AcceptFriendRequest: {
        Tox_Public_Key publicKey{};
        if (!parseHex(command.text, publicKey)) { postEvent(1, L"聯絡人公鑰格式錯誤。", 0); break; }
        Tox_Err_Friend_Add error{};
        const Tox_Friend_Number number = tox_friend_add_norequest(tox, publicKey, &error);
        if (error != TOX_ERR_FRIEND_ADD_OK)
            postEvent(1, L"接受聯絡人請求失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
        else { registerFriend(tox, number); saveTox(tox); postEvent(1, L"已接受 TC 聯絡人請求。", 0); }
        break;
    }
    case Command::SendPrivate: {
        if (command.text.empty()) break;
        Tox_Err_Friend_Send_Message error{};
        tox_friend_send_message(tox, command.number, TOX_MESSAGE_TYPE_NORMAL,
            reinterpret_cast<const uint8_t*>(command.text.data()), command.text.size(), &error);
        if (error != TOX_ERR_FRIEND_SEND_MESSAGE_OK)
            { playTcSound(5); postEvent(1, L"私人訊息未能送出，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0); }
        else { playTcSound(1); postEvent(20, widenUtf8(command.text), command.number, L"OUT|我"); }
        break;
    }
    case Command::JoinGroup: {
        Tox_Group_Chat_Id chatId{};
        if (!parseHex(command.text, chatId)) { postEvent(1, L"公開群組 Chat ID 格式錯誤：必須是 64 位十六進位字元。", 0); break; }
        const std::string nick = narrowUtf8(gUsername.empty() ? L"VRC Classic TC" : gUsername);
        Tox_Err_Group_Join error{};
        const Tox_Group_Number group = tox_group_join(tox, chatId, reinterpret_cast<const uint8_t*>(nick.data()), nick.size(), nullptr, 0, &error);
        if (error != TOX_ERR_GROUP_JOIN_OK) postEvent(1, L"加入公開群組失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
        else {
            persistGroupId(command.text);
            registerGroup(tox, group);
            postEvent(1, L"已送出加入公開群組的請求。", 0);
            saveTox(tox);
        }
        break;
    }
    case Command::CreateGroup: {
        const std::string groupName = command.text.empty() ? "TC Public Room" : command.text;
        const std::string nick = narrowUtf8(gUsername.empty() ? L"VRC Classic TC" : gUsername);
        Tox_Err_Group_New error{};
        const Tox_Group_Number group = tox_group_new(tox, TOX_GROUP_PRIVACY_STATE_PUBLIC,
            reinterpret_cast<const uint8_t*>(groupName.data()), groupName.size(),
            reinterpret_cast<const uint8_t*>(nick.data()), nick.size(), &error);
        if (error != TOX_ERR_GROUP_NEW_OK) postEvent(1, L"建立公開群組失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
        else {
            Tox_Group_Chat_Id id{}; Tox_Err_Group_State_Query stateError{};
            if (tox_group_get_chat_id(tox, group, id, &stateError) && stateError == TOX_ERR_GROUP_STATE_QUERY_OK) {
                const std::string chatId = bytesToHex(id, sizeof(id));
                persistGroupId(chatId);
                postEvent(5, widenUtf8(chatId), group);
            }
            registerGroup(tox, group); saveTox(tox);
        }
        break;
    }
    case Command::LeaveGroup: {
        Tox_Group_Chat_Id chatId{};
        Tox_Err_Group_State_Query stateError{};
        if (!tox_group_get_chat_id(tox, command.number, chatId, &stateError) || stateError != TOX_ERR_GROUP_STATE_QUERY_OK) {
            postEvent(1, L"無法取得聊天室 ID，沒有離開聊天室。", 0);
            break;
        }
        const std::string chatIdHex = bytesToHex(chatId, sizeof(chatId));
        Tox_Err_Group_Leave error{};
        const bool left = tox_group_leave(tox, command.number, nullptr, 0, &error);
        if (!left) {
            postEvent(1, L"離開公開聊天室失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
            break;
        }
        removePersistedGroupId(chatIdHex);
        saveTox(tox);
        postEvent(14, L"已離開公開聊天室。", command.number);
        break;
    }
    case Command::SendPublic: {
        if (command.text.empty()) break;
        Tox_Err_Group_Send_Message error{};
        tox_group_send_message(tox, command.number, TOX_MESSAGE_TYPE_NORMAL,
            reinterpret_cast<const uint8_t*>(command.text.data()), command.text.size(), &error);
        if (error != TOX_ERR_GROUP_SEND_MESSAGE_OK)
            { playTcSound(5); postEvent(1, L"公開群組訊息未能送出，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0); }
        else { playTcSound(1); postEvent(21, widenUtf8(command.text), command.number, L"OUT|我"); }
        break;
    }
    case Command::ReadBio: {
        std::vector<wchar_t> bio(8192, L'\0');
        std::vector<wchar_t> error(1024, L'\0');
        const int ok = VRCClassicHost_ReadCurrentBio(gAccountId.c_str(), bio.data(),
            static_cast<unsigned int>(bio.size()), error.data(), static_cast<unsigned int>(error.size()));
        if (ok == 1) postEvent(8, bio.data(), command.number);
        else if (ok == 2) postEvent(8, bio.data(), command.number | 0x40000000u, error.data());
        else postEvent(8, L"", command.number | 0x80000000u, error.data());
        break;
    }
    case Command::AppendBioMarker: {
        std::vector<wchar_t> bio(8192, L'\0');
        std::vector<wchar_t> error(1024, L'\0');
        const std::wstring marker = widenUtf8(command.text);
        const int result = VRCClassicHost_AppendBioMarker(gAccountId.c_str(), marker.c_str(), bio.data(),
            static_cast<unsigned int>(bio.size()), error.data(), static_cast<unsigned int>(error.size()));
        const uint32_t eventCode = result == 1 ? 1u : (result == 2 ? 2u : (result == 0 ? 0u : 3u));
        postEvent(9, bio.data(), eventCode, error.data());
        break;
    }
    case Command::Stop: break;
    }
}

void toxWorker() {
    std::vector<uint8_t> savedata;
    bool exists = false;
    if (!unprotectSavedata(savedata, exists)) {
        postEvent(1, L"TC 身分資料無法解密。為避免覆蓋舊身分，TC 已停止初始化；請保留 tc-identity.dpapi。", 0);
        return;
    }
    Tox_Err_Options_New optionError{};
    Tox_Options* options = tox_options_new(&optionError);
    if (!options || optionError != TOX_ERR_OPTIONS_NEW_OK) {
        if (options) tox_options_free(options);
        postEvent(1, L"TC 啟動選項配置失敗。", 0); return;
    }
    tox_options_set_ipv6_enabled(options, true);
    const bool proxyEnabled = GetPrivateProfileIntW(L"Proxy", L"Enabled", 0, gTcSettingsPath.c_str()) != 0;
    if (proxyEnabled) {
        wchar_t host[256]{}; wchar_t type[32]{};
        GetPrivateProfileStringW(L"Proxy", L"Host", L"127.0.0.1", host, static_cast<DWORD>(std::size(host)), gTcSettingsPath.c_str());
        GetPrivateProfileStringW(L"Proxy", L"Type", L"socks5", type, static_cast<DWORD>(std::size(type)), gTcSettingsPath.c_str());
        const int portValue = GetPrivateProfileIntW(L"Proxy", L"Port", 9050, gTcSettingsPath.c_str());
        if (host[0] && portValue > 0 && portValue <= 65535) {
            const std::string hostUtf8 = narrowUtf8(host);
            const Tox_Proxy_Type proxyType = (_wcsicmp(type, L"http") == 0) ? TOX_PROXY_TYPE_HTTP : TOX_PROXY_TYPE_SOCKS5;
            tox_options_set_proxy_type(options, proxyType);
            tox_options_set_proxy_host(options, hostUtf8.c_str());
            tox_options_set_proxy_port(options, static_cast<uint16_t>(portValue));
            tox_options_set_udp_enabled(options, proxyType != TOX_PROXY_TYPE_HTTP);
        } else {
            tox_options_set_udp_enabled(options, true);
            postEvent(1, L"TC Proxy 設定不完整，暫時以直接連線啟動。", 0);
        }
    } else tox_options_set_udp_enabled(options, true);
    if (exists) {
        tox_options_set_savedata_type(options, TOX_SAVEDATA_TYPE_TOX_SAVE);
        if (!tox_options_set_savedata_data(options, savedata.data(), savedata.size())) {
            tox_options_free(options); SecureZeroMemory(savedata.data(), savedata.size());
            postEvent(1, L"讀取 TC 身分資料失敗。", 0); return;
        }
    }
    Tox_Err_New newError{};
    Tox* tox = tox_new(options, &newError);
    tox_options_free(options);
    if (!savedata.empty()) SecureZeroMemory(savedata.data(), savedata.size());
    if (!tox || newError != TOX_ERR_NEW_OK) {
        postEvent(1, L"TC 通訊核心初始化失敗，錯誤碼：" + std::to_wstring(static_cast<int>(newError)), 0);
        if (tox) tox_kill(tox); return;
    }
    if (!exists && !gUsername.empty()) {
        const std::string nick = narrowUtf8(gUsername);
        Tox_Err_Set_Info nameError{};
        if (!tox_self_set_name(tox, reinterpret_cast<const uint8_t*>(nick.data()), nick.size(), &nameError) || nameError != TOX_ERR_SET_INFO_OK)
            postEvent(1, L"設定初始顯示名稱失敗。", 0);
    }
    tox_callback_friend_message(tox, onFriendMessage);
    tox_callback_friend_request(tox, onFriendRequest);
    tox_callback_group_message(tox, onGroupMessage);
    tox_callback_self_connection_status(tox, onSelfConnection);

    Tox_Address address{}; tox_self_get_address(tox, address);
    postEvent(6, widenUtf8(bytesToHex(address, sizeof(address))));
    postEvent(1, exists ? L"已載入本機加密 TC 身分。" : L"已建立新的 TC 身分；請妥善備份 Windows 使用者設定檔。", 0);

    // ブートストラップ用ノードはコミュニティが運営する公開ノード。
    // 複数のノードを使い、TC が特定の運営者ひとりに依存しないようにする。
    struct Node { const char* host; uint16_t port; const char* key; };
    const Node nodes[] = {
        {"tox.abilinski.com", 33445, "10C00EB250C3233E343E2AEBA07115A5C28920E9C8D29492F6D00B29049EDC7E"},
        {"tox.initramfs.io", 33445, "3F0A45A268367C1BEA652F258C85F4A66DA76BCAA667A49E770BCC4917AB6A25"},
        {"tox1.mf-net.eu", 33445, "B3E5FA80DC8EBD1149AD2AB35ED8B85BD546DEDE261CA593234C619249419506"}
    };
    for (const Node& node : nodes) {
        Tox_Dht_Id key{};
        if (!parseHex(std::string(node.key), key)) continue;
        Tox_Err_Bootstrap error{};
        tox_bootstrap(tox, node.host, node.port, key, &error);
    }

    const size_t friendCount = tox_self_get_friend_list_size(tox);
    if (friendCount > 0 && friendCount < 100000) {
        std::vector<Tox_Friend_Number> friends(friendCount);
        tox_self_get_friend_list(tox, friends.data());
        for (Tox_Friend_Number number : friends) registerFriend(tox, number);
    }
    std::vector<std::string> activeGroupIds;
    const uint32_t groupCount = tox_group_get_group_list_size(tox);
    if (groupCount > 0 && groupCount < 10000) {
        std::vector<Tox_Group_Number> groups(groupCount);
        tox_group_get_group_list(tox, groups.data());
        for (Tox_Group_Number number : groups) {
            registerGroup(tox, number);
            Tox_Group_Chat_Id activeId{}; Tox_Err_Group_State_Query stateError{};
            if (tox_group_get_chat_id(tox, number, activeId, &stateError) && stateError == TOX_ERR_GROUP_STATE_QUERY_OK)
                activeGroupIds.push_back(bytesToHex(activeId, sizeof(activeId)));
        }
    }
    // グループ情報の保存は TC 側で行う。c-toxcore の
    // 実験的な group-savedata 形式には頼らず、ID から参加し直す。
    const std::string nick = narrowUtf8(gUsername.empty() ? L"VRC Classic TC" : gUsername);
    for (const std::string& savedId : readSavedGroupIds()) {
        if (std::find(activeGroupIds.begin(), activeGroupIds.end(), savedId) != activeGroupIds.end()) continue;
        Tox_Group_Chat_Id chatId{};
        if (!parseHex(savedId, chatId)) continue;
        Tox_Err_Group_Join error{};
        const Tox_Group_Number number = tox_group_join(tox, chatId,
            reinterpret_cast<const uint8_t*>(nick.data()), nick.size(), nullptr, 0, &error);
        if (error == TOX_ERR_GROUP_JOIN_OK) registerGroup(tox, number);
        else postEvent(1, L"重新加入公開群組失敗，錯誤碼：" + std::to_wstring(static_cast<int>(error)), 0);
    }
    saveTox(tox);
    postEvent(1, L"TC 通訊核心已啟動。私人訊息及公開群組可用；語音電話尚未啟用。", 0);
    postEvent(2, L"TC 本機資料夾（身分、Bio 防重複紀錄及掃描診斷）：" + gDataDirectory, 0);
    gStopBioScan.store(false);
    if (!gBioScanThread.joinable()) {
        try { gBioScanThread = std::thread(bioScanWorker); }
        catch (...) { postEvent(1, L"無法建立好友 Bio 背景掃描執行緒。", 0); }
    }

    auto lastSave = std::chrono::steady_clock::now();
    bool stop = false;
    while (!stop) {
        std::queue<Command> pending;
        const uint32_t requestedWait = tox_iteration_interval(tox);
        const uint32_t waitMs = (std::max)(20u, (std::min)(requestedWait, 1000u));
        {
            std::unique_lock<std::mutex> lock(gCommandMutex);
            if (gCommands.empty()) {
                // UI コマンドや終了要求が来たらすぐ起こす。それ以外はライブラリが指定した
                // 間隔で Tox をポーリングする。
                gCommandCv.wait_for(lock, std::chrono::milliseconds(waitMs), [] { return !gCommands.empty(); });
            }
            pending.swap(gCommands);
        }
        while (!pending.empty()) {
            Command command = std::move(pending.front()); pending.pop();
            if (command.kind == Command::Stop) { stop = true; break; }
            processCommand(tox, command);
        }
        if (stop) break;
        tox_iterate(tox, nullptr);
        const auto now = std::chrono::steady_clock::now();
        if (now - lastSave >= std::chrono::seconds(60)) { saveTox(tox); lastSave = now; }
    }
    saveTox(tox);
    tox_kill(tox);
    postEvent(1, L"TC 通訊核心已安全停止。", 0);
}

#ifdef _MSC_VER
// SEH 処理は、スタック巻き戻しが必要な C++ オブジェクトを持たない末端関数に置く。
// MSVC C2712 を避けるため。C++ 例外はここで握りつぶさず、
// 下にある toxWorkerEntry の通常の例外処理へ渡す。
int toxStructuredExceptionFilter(unsigned int code) {
    constexpr unsigned int kCppExceptionCode = 0xE06D7363u;
    return code == kCppExceptionCode ? EXCEPTION_CONTINUE_SEARCH : EXCEPTION_EXECUTE_HANDLER;
}

bool runToxWorkerWithSehBoundary() {
    __try {
        toxWorker();
        return true;
    } __except (toxStructuredExceptionFilter(GetExceptionCode())) {
        return false;
    }
}
#endif

void toxWorkerEntry() {
    try {
#ifdef _MSC_VER
        if (!runToxWorkerWithSehBoundary())
            postEvent(1, L"TC 通訊核心在背景執行緒發生原生例外，已停止 TC 網路功能；主程式其他頁面仍可繼續使用。", 0);
#else
        toxWorker();
#endif
    } catch (...) {
        postEvent(1, L"TC 通訊核心在背景執行緒發生 C++ 例外，已停止 TC 網路功能；主程式其他頁面仍可繼續使用。", 0);
    }
}

void startToxWorker() {
    if (gThreadStarted.load()) return;
    gThreadStarted.store(true);
    try {
        gToxThread = std::thread(toxWorkerEntry);
    } catch (...) {
        gThreadStarted.store(false);
        postEvent(1, L"無法建立 TC 背景通訊執行緒。", 0);
    }
}

void stopToxWorker() {
    gStopBioScan.store(true); gBioScanWaitCv.notify_all();
    if (gBioScanThread.joinable()) gBioScanThread.join();
    if (!gThreadStarted.load() && !gToxThread.joinable()) return;
    if (gThreadStarted.load()) enqueue(Command{Command::Stop});
    gCommandCv.notify_all();
    if (gToxThread.joinable()) gToxThread.join();
    gThreadStarted.store(false);
    // VRChat の別アカウントへ、コマンドやフレンド番号の対応表を持ち越さない。
    // Tox のフレンド番号は、ひとつの ID の中だけで有効。
    {
        std::lock_guard<std::mutex> lock(gCommandMutex);
        std::queue<Command> empty;
        gCommands.swap(empty);
    }
    {
        std::lock_guard<std::mutex> lock(gFriendKeyMutex);
        gFriendPublicKeys.clear();
    }
}
#endif

#ifndef TC_WITH_TOXCORE
// Keep the TC page shell buildable when the TC-T transport is excluded.
// The removal action must remain unavailable without a live friend-key map.
void setFriendRemovalAvailability() {
    if (!gRemoveFriend) return;
    ShowWindow(gRemoveFriend, SW_HIDE);
    EnableWindow(gRemoveFriend, FALSE);
}

// Bio append events are produced by the TC-T worker. This fallback keeps the
// shared UI handler linkable and reports the feature boundary if called.
void queueBioAppend() {
    appendLog(L"此建置未包含 ToxCore，無法更新 VRChat 個人簡介。");
    if (gBioCheckAdd) EnableWindow(gBioCheckAdd, FALSE);
}
#endif

void applyFont(HWND control) { if (control && gFont) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); }

std::wstring friendRowText(uint32_t number) {
    const auto label = gFriendLabels.find(number);
    std::wstring text = label == gFriendLabels.end() ? L"TC 聯絡人" : label->second;
    const auto unread = gFriendUnread.find(number);
    if (unread != gFriendUnread.end() && unread->second) text += L"  [未讀 " + std::to_wstring(unread->second) + L"]";
    return text;
}
void refreshFriendRow(uint32_t number) {
    if (!gFriends) return;
    const LRESULT count = SendMessageW(gFriends, LB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i) {
        if (static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, i, 0)) != number) continue;
        const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
        const std::wstring text = friendRowText(number);
        SendMessageW(gFriends, LB_DELETESTRING, i, 0);
        const LRESULT inserted = SendMessageW(gFriends, LB_INSERTSTRING, i, reinterpret_cast<LPARAM>(text.c_str()));
        if (inserted != LB_ERR && inserted != LB_ERRSPACE) {
            SendMessageW(gFriends, LB_SETITEMDATA, inserted, number);
            if (selected == i) SendMessageW(gFriends, LB_SETCURSEL, inserted, 0);
        }
        break;
    }
}
std::wstring groupRowText(uint32_t number) {
    const auto label = gGroupLabels.find(number);
    std::wstring text = label == gGroupLabels.end() ? L"公開聊天室" : label->second;
    const auto unread = gGroupUnread.find(number);
    if (unread != gGroupUnread.end() && unread->second) text += L"  [未讀 " + std::to_wstring(unread->second) + L"]";
    return text;
}
void refreshGroupRow(uint32_t number) {
    if (!gGroups) return;
    const LRESULT count = SendMessageW(gGroups, LB_GETCOUNT, 0, 0);
    for (LRESULT i = 0; i < count; ++i) {
        if (static_cast<uint32_t>(SendMessageW(gGroups, LB_GETITEMDATA, i, 0)) != number) continue;
        const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
        const std::wstring text = groupRowText(number);
        SendMessageW(gGroups, LB_DELETESTRING, i, 0);
        const LRESULT inserted = SendMessageW(gGroups, LB_INSERTSTRING, i, reinterpret_cast<LPARAM>(text.c_str()));
        if (inserted != LB_ERR && inserted != LB_ERRSPACE) {
            SendMessageW(gGroups, LB_SETITEMDATA, inserted, number);
            if (selected == i) SendMessageW(gGroups, LB_SETCURSEL, inserted, 0);
        }
        break;
    }
}

bool isConversationVisible(const std::wstring& key) {
    if (gCurrentConversationKey != key || !gMain || !IsWindowVisible(gMain)) return false;
    const HWND root = GetAncestor(gMain, GA_ROOT);
    return root && GetForegroundWindow() == root;
}

void renderConversation() {
    if (!gLog) return;
    std::wstring key;
    if (gActiveTab == kTabPrivate) {
        const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
        if (selected != LB_ERR) key = L"P:" + std::to_wstring(static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0)));
    } else {
        const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
        if (selected != LB_ERR) key = L"G:" + std::to_wstring(static_cast<uint32_t>(SendMessageW(gGroups, LB_GETITEMDATA, selected, 0)));
    }
    gCurrentConversationKey = key;
    std::wstring title = L"尚未選擇對話";
    if (!key.empty()) {
        if (gActiveTab == kTabPrivate) {
            const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
            wchar_t label[512]{}; if (selected != LB_ERR) SendMessageW(gFriends, LB_GETTEXT, selected, reinterpret_cast<LPARAM>(label));
            title = std::wstring(L"私人對話 · ") + label;
        } else {
            const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
            wchar_t label[512]{}; if (selected != LB_ERR) SendMessageW(gGroups, LB_GETTEXT, selected, reinterpret_cast<LPARAM>(label));
            title = std::wstring(L"公開聊天室 · ") + label;
        }
    }
    if (gChatTitle) SetWindowTextW(gChatTitle, title.c_str());
    std::wstring transcript;
    if (key.empty()) transcript = L"歡迎使用 TC。\r\n\r\n請從左側選擇聯絡人或聊天室。\r\n\r\n私人聯絡人可右鍵開啟 VRChat 個人頁、複製 TC ID、設定個別音效或解除聯絡人；VRChat 好友 Bio 命中有效 TC 標記後會自動送出好友請求。\r\n\r\nTC 私人訊息及公開群組使用 Tox 加密傳輸。對話內容預設只保存在目前工作階段記憶體。";
    else {
        const auto it = gConversationHistory.find(key);
        if (it != gConversationHistory.end()) for (const std::wstring& line : it->second) transcript += line + L"\r\n";
        if (transcript.empty()) transcript = L"對話已建立。\r\n訊息只保存在目前程式工作階段的記憶體中；預設不寫入聊天紀錄。";
    }
    SetWindowTextW(gLog, transcript.c_str());
    SendMessageW(gLog, EM_SETSEL, static_cast<WPARAM>(transcript.size()), static_cast<LPARAM>(transcript.size()));
    SendMessageW(gLog, EM_SCROLLCARET, 0, 0);
}

void addConversationLine(const std::wstring& key, const std::wstring& author, const std::wstring& body) {
    SYSTEMTIME now{}; GetLocalTime(&now);
    wchar_t timeText[32]{}; swprintf_s(timeText, L"%02u:%02u", now.wHour, now.wMinute);
    const std::wstring line = std::wstring(L"[") + timeText + L"] " + author + L"\r\n" + body;
    auto& messages = gConversationHistory[key];
    messages.push_back(line);
    if (messages.size() > 300) messages.erase(messages.begin(), messages.begin() + (messages.size() - 300));
    if (gCurrentConversationKey == key) renderConversation();
}

void layoutControls(HWND hwnd) {
    RECT rc{}; GetClientRect(hwnd, &rc);
    // RECT の座標は LONG。幅と高さを明示的に int へ変換してから
    // std::max に渡し、MSVC に異なる型の推論をさせない。
    const int width = (std::max)(0, static_cast<int>(rc.right - rc.left));
    const int height = (std::max)(0, static_cast<int>(rc.bottom - rc.top));
    const int margin = 10;
    const int available = (std::max)(1, width - margin * 2);
    const bool narrow = available < 660;

    // ID と Bio プレビューは別々の行に置く。コントロールの矩形は共有しない。
    const int copyW = 66, soundW = 88, gap = 6;
    if (available >= 540) {
        const int idW = (std::max)(120, available - copyW - soundW - gap * 2);
        MoveWindow(gToxId, margin, 6, idW, 22, TRUE);
        MoveWindow(gSoundSettings, margin + idW + gap, 6, soundW, 22, TRUE);
        MoveWindow(gCopyId, width - margin - copyW, 6, copyW, 22, TRUE);
        MoveWindow(gBioStatus, margin, 31, available, 20, TRUE);
        MoveWindow(gBioPreview, margin, 53, available, 38, TRUE);
    } else {
        const int idW = (std::max)(90, available - copyW - gap);
        MoveWindow(gToxId, margin, 6, idW, 22, TRUE);
        MoveWindow(gCopyId, margin + idW + gap, 6, copyW, 22, TRUE);
        MoveWindow(gSoundSettings, margin, 31, soundW, 22, TRUE);
        MoveWindow(gBioStatus, margin + soundW + gap, 31, (std::max)(1, available - soundW - gap), 20, TRUE);
        MoveWindow(gBioPreview, margin, 54, available, 38, TRUE);
    }

    const int bioActionsY = 96;
    int tabY = 126;
    if (!narrow) {
        const int w1 = 142, w2 = 142, w3 = 116, g = 7;
        MoveWindow(gBioCheckAdd, margin, bioActionsY, w1, 23, TRUE);
        MoveWindow(gBioOpen, margin + w1 + g, bioActionsY, w2, 23, TRUE);
        MoveWindow(gBioCopy, margin + (w1 + g) * 2, bioActionsY, w3, 23, TRUE);
        const int x = margin + (w1 + g) * 2 + w3 + g;
        MoveWindow(gBioDisable, x, bioActionsY, (std::max)(1, width - margin - x), 23, TRUE);
    } else {
        const int g = 5;
        const int w = (std::max)(1, (available - 2 * g) / 3);
        MoveWindow(gBioCheckAdd, margin, bioActionsY, w, 23, TRUE);
        MoveWindow(gBioOpen, margin + w + g, bioActionsY, w, 23, TRUE);
        MoveWindow(gBioCopy, margin + (w + g) * 2, bioActionsY, w, 23, TRUE);
        MoveWindow(gBioDisable, margin, 122, available, 22, TRUE);
        tabY = 149;
    }
    MoveWindow(gTab, margin, tabY, available, 27, TRUE);
    const int contentTop = tabY + 31;

    // 下部の操作部品は一覧／会話枠の外へ置く。
    // 立体枠や GroupBox の見出しがラベル、ボタン、入力欄にかぶらないようにする。
    const int actionY = height - 91;
    const int entryY = height - 61;
    const int scanY = height - 29;
    const int statusY = height - 22;
    int sideWidth = (std::max)(142, (std::min)(236, width / 4));
    const int minChatWidth = 168;
    if (width - margin * 2 - sideWidth - 12 < minChatWidth)
        sideWidth = (std::max)(130, width - margin * 2 - 12 - minChatWidth);
    const int sideX = margin;
    const int chatX = sideX + sideWidth + 12;
    const int chatW = (std::max)(1, width - chatX - margin);
    const int frameTop = contentTop;
    const int listTop = contentTop + 24;
    const int listBottom = (std::max)(listTop + 54, actionY - 7);
    MoveWindow(gContactFrame, sideX - 4, frameTop - 5, sideWidth + 8,
        (std::max)(78, listBottom - frameTop + 9), TRUE);
    const int inputY = height - 55;
    MoveWindow(gChatFrame, chatX - 5, frameTop - 5, chatW + 10,
        (std::max)(78, inputY - frameTop + 4), TRUE);

    if (gActiveTab == kTabPrivate) {
        const int labelH = 18;
        MoveWindow(gContactsLabel, sideX + 3, listTop, sideWidth - 6, labelH, TRUE);
        MoveWindow(gFriends, sideX, listTop + labelH + 3, sideWidth,
            (std::max)(18, listBottom - (listTop + labelH + 3)), TRUE);
        MoveWindow(gRemoveFriend, sideX, actionY, sideWidth, 23, TRUE);
        MoveWindow(gFriendId, sideX, entryY, (std::max)(55, sideWidth - 76), 23, TRUE);
        MoveWindow(gAddFriend, sideX + sideWidth - 70, entryY, 70, 23, TRUE);
        MoveWindow(gScanNow, sideX, scanY, sideWidth, 22, TRUE);
    } else {
        MoveWindow(gRoomsLabel, sideX + 3, listTop, sideWidth - 6, 18, TRUE);
        MoveWindow(gGroups, sideX, listTop + 22, sideWidth, (std::max)(18, listBottom - listTop - 22), TRUE);
        const int groupIdW = (std::max)(48, sideWidth - 184);
        MoveWindow(gGroupId, sideX, actionY, groupIdW, 23, TRUE);
        MoveWindow(gJoinGroup, sideX + sideWidth - 178, actionY, 82, 23, TRUE);
        MoveWindow(gCreateGroup, sideX + sideWidth - 90, actionY, 90, 23, TRUE);
    }

    MoveWindow(gChatTitle, chatX + 4, frameTop + 3, (std::max)(1, chatW - 8), 22, TRUE);
    const int logY = frameTop + 29;
    MoveWindow(gLog, chatX, logY, chatW, (std::max)(48, inputY - logY - 7), TRUE);
    const int sendW = 68, gapInput = 5;
    const bool showCall = chatW >= 280;
    const int callW = showCall ? 72 : 0;
    ShowWindow(gCall, showCall ? SW_SHOW : SW_HIDE);
    const int callGap = showCall ? gapInput : 0;
    const int inputW = (std::max)(45, chatW - sendW - callW - gapInput - callGap);
    MoveWindow(gInput, chatX, inputY, inputW, 27, TRUE);
    MoveWindow(gSend, chatX + inputW + gapInput, inputY, sendW, 27, TRUE);
    if (showCall) MoveWindow(gCall, chatX + inputW + gapInput + sendW + callGap, inputY, callW, 27, TRUE);
    MoveWindow(gStatus, chatX, statusY, chatW, 18, TRUE);
    renderConversation();
}
void switchTab(int tab) {
    gActiveTab = tab;
    // 会話タブへ戻ったときは、選択中の会話も既読にする。
    // 別タブを開いている間に選択自体が変わっていなかった場合も、
    // 未読表示が残らないようにする。
    if (tab == kTabPrivate && gFriends) {
        const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
        if (selected != LB_ERR) {
            const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
            gFriendUnread[number] = 0;
            refreshFriendRow(number);
        }
    } else if (tab == kTabPublic && gGroups) {
        const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
        if (selected != LB_ERR) {
            const uint32_t number = static_cast<uint32_t>(SendMessageW(gGroups, LB_GETITEMDATA, selected, 0));
            gGroupUnread[number] = 0;
            refreshGroupRow(number);
        }
    }
    const bool priv = tab == kTabPrivate;
    const bool manualAddEnabled = GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) != 0;
    ShowWindow(gFriendId, priv && manualAddEnabled ? SW_SHOW : SW_HIDE);
    ShowWindow(gAddFriend, priv && manualAddEnabled ? SW_SHOW : SW_HIDE);
    if (gFriends) ShowWindow(gFriends, priv ? SW_SHOW : SW_HIDE);
    ShowWindow(gContactsLabel, priv ? SW_SHOW : SW_HIDE);
    ShowWindow(gRoomsLabel, priv ? SW_HIDE : SW_SHOW);
    setFriendRemovalAvailability();
    ShowWindow(gScanNow, priv ? SW_SHOW : SW_HIDE);
    ShowWindow(gSoundSettings, priv ? SW_SHOW : SW_HIDE);
    ShowWindow(gGroupId, priv ? SW_HIDE : SW_SHOW);
    ShowWindow(gJoinGroup, priv ? SW_HIDE : SW_SHOW);
    ShowWindow(gCreateGroup, priv ? SW_HIDE : SW_SHOW);
    if (gGroups) ShowWindow(gGroups, priv ? SW_HIDE : SW_SHOW);
    renderConversation();
}

bool chooseWavFile(HWND owner, std::wstring& path) {
    wchar_t fileName[MAX_PATH * 4]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = owner;
    dialog.lpstrFilter = L"音效檔案 (*.wav;*.mp3)\0*.wav;*.mp3\0WAV (*.wav)\0*.wav\0MP3 (*.mp3)\0*.mp3\0所有檔案 (*.*)\0*.*\0\0";
    dialog.lpstrFile = fileName;
    dialog.nMaxFile = static_cast<DWORD>(std::size(fileName));
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    dialog.lpstrDefExt = L"wav";
    if (!GetOpenFileNameW(&dialog)) return false;
    path = fileName;
    return true;
}

void manageSelectedFriendSounds(HWND owner) {
#ifdef TC_WITH_TOXCORE

    const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
    if (selected == CB_ERR) { appendLog(L"請先選擇一位私人聯絡人，再管理他的提示音。 "); return; }
    const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
    std::string publicKey;
    {
        std::lock_guard<std::mutex> lock(gFriendKeyMutex);
        auto it = gFriendPublicKeys.find(number);
        if (it != gFriendPublicKeys.end()) publicKey = it->second;
    }
    if (publicKey.empty()) { appendLog(L"尚未取得這位聯絡人的 TC 公鑰，請重新啟動 TC 或等待聯絡人清單載入。 "); return; }
    HMENU menu = CreatePopupMenu();
    if (!menu) return;
    AppendMenuW(menu, MF_STRING, IDM_SOUND_MESSAGE, L"設定訊息提示音（WAV／MP3）……");
    AppendMenuW(menu, MF_STRING, IDM_SOUND_RINGTONE, L"設定來電鈴音（WAV／MP3；通話功能尚未啟用）……");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_SOUND_RESET, L"清除此聯絡人的自訂音效");
    POINT point{}; GetCursorPos(&point);
    const UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0, owner, nullptr);
    DestroyMenu(menu);
    if (!command) return;
    const std::wstring section = soundSectionForKey(publicKey);
    if (command == IDM_SOUND_RESET) {
        WritePrivateProfileStringW(section.c_str(), nullptr, nullptr, gSoundProfilePath.c_str());
        appendLog(L"已清除此聯絡人的自訂提示音與鈴音。訊息將恢復使用 TC/sounds/message.wav。 ");
        return;
    }
    std::wstring selectedPath;
    if (!chooseWavFile(owner, selectedPath)) return;
    const wchar_t* key = command == IDM_SOUND_MESSAGE ? L"MessageWav" : L"RingtoneWav";
    if (!WritePrivateProfileStringW(section.c_str(), key, selectedPath.c_str(), gSoundProfilePath.c_str())) {
        appendLog(L"無法儲存音效設定。 "); return;
    }
    appendLog(command == IDM_SOUND_MESSAGE
        ? L"已儲存這位聯絡人的訊息提示音。 "
        : L"已儲存這位聯絡人的來電鈴音；待語音通話功能加入後才會使用。 ");

#else
    (void)owner;
    appendLog(L"目前這個主程式建置未包含 ToxCore 網路核心，沒有可管理的聯絡人音效。 ");
#endif
}

#ifdef TC_WITH_TOXCORE
bool getSelectedFriendPublicKey(std::string& publicKey) {
    publicKey.clear();
    if (!gFriends) return false;
    const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
    if (selected == LB_ERR) return false;
    const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
    std::lock_guard<std::mutex> lock(gFriendKeyMutex);
    const auto it = gFriendPublicKeys.find(number);
    if (it == gFriendPublicKeys.end()) return false;
    publicKey = it->second;
    return !publicKey.empty();
}

void showContactContextMenu(HWND owner, LPARAM screenPoint) {
    if (!gFriends) return;
    POINT point{static_cast<short>(LOWORD(screenPoint)), static_cast<short>(HIWORD(screenPoint))};
    if (screenPoint == static_cast<LPARAM>(-1)) {
        const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
        if (selected == LB_ERR) return;
        RECT item{};
        if (SendMessageW(gFriends, LB_GETITEMRECT, selected, reinterpret_cast<LPARAM>(&item)) == LB_ERR) return;
        point = {item.left + 12, item.top + 8}; ClientToScreen(gFriends, &point);
    } else {
        POINT client = point; ScreenToClient(gFriends, &client);
        const DWORD hit = static_cast<DWORD>(SendMessageW(gFriends, LB_ITEMFROMPOINT, 0, MAKELPARAM(client.x, client.y)));
        if (HIWORD(hit) != 0) return;
        SendMessageW(gFriends, LB_SETCURSEL, LOWORD(hit), 0);
    }
    std::string publicKey;
    if (!getSelectedFriendPublicKey(publicKey)) return;
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    AppendMenuW(menu, MF_STRING, IDM_CONTACT_OPEN_VRCHAT, L"在 VRChat 開啟個人頁…");
    AppendMenuW(menu, MF_STRING, IDM_CONTACT_COPY_ID, L"複製 TC 公鑰／ID");
    AppendMenuW(menu, MF_STRING, IDM_CONTACT_SOUND, L"設定此聯絡人提示音…");
    if (GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) != 0 && isManualOnlyContact(publicKey)) {
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, IDM_CONTACT_REMOVE, L"解除手動加入的 TC 聯絡人…");
    }
    const UINT action = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0, owner, nullptr);
    DestroyMenu(menu);
    if (action == IDM_CONTACT_COPY_ID) copyTextToClipboard(owner, widenUtf8(publicKey));
    else if (action == IDM_CONTACT_SOUND) manageSelectedFriendSounds(owner);
    else if (action == IDM_CONTACT_REMOVE) SendMessageW(owner, WM_COMMAND, IDC_REMOVE_FRIEND, 0);
    else if (action == IDM_CONTACT_OPEN_VRCHAT) {
        const std::wstring section = friendLinkSection(publicKey);
        wchar_t userId[128]{};
        GetPrivateProfileStringW(section.c_str(), L"UserId", L"", userId, static_cast<DWORD>(std::size(userId)), gFriendLinksPath.c_str());
        if (userId[0]) {
            const std::wstring url = L"https://vrchat.com/home/user/" + std::wstring(userId);
            ShellExecuteW(owner, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else appendLog(L"這位 TC 聯絡人尚未配對 VRChat 好友帳戶。 ");
    }
}


void showGroupContextMenu(HWND owner, LPARAM screenPoint) {
    if (!gGroups) return;
    POINT point{static_cast<short>(LOWORD(screenPoint)), static_cast<short>(HIWORD(screenPoint))};
    if (screenPoint == static_cast<LPARAM>(-1)) {
        const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
        if (selected == LB_ERR) return;
        RECT item{};
        if (SendMessageW(gGroups, LB_GETITEMRECT, selected, reinterpret_cast<LPARAM>(&item)) == LB_ERR) return;
        point = {item.left + 12, item.top + 8}; ClientToScreen(gGroups, &point);
    } else {
        POINT client = point; ScreenToClient(gGroups, &client);
        const DWORD hit = static_cast<DWORD>(SendMessageW(gGroups, LB_ITEMFROMPOINT, 0, MAKELPARAM(client.x, client.y)));
        if (HIWORD(hit) != 0) return;
        SendMessageW(gGroups, LB_SETCURSEL, LOWORD(hit), 0);
    }
    const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
    if (selected == LB_ERR) return;
    const uint32_t number = static_cast<uint32_t>(SendMessageW(gGroups, LB_GETITEMDATA, selected, 0));
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    AppendMenuW(menu, MF_STRING, IDM_GROUP_LEAVE, L"離開這個公開聊天室…");
    const UINT action = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0, owner, nullptr);
    DestroyMenu(menu);
    if (action == IDM_GROUP_LEAVE && MessageBoxW(owner, L"確定離開這個公開聊天室？你之後仍可使用 Chat ID 重新加入。", L"VRC Classic — TC 聊天室管理", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
        Command command; command.kind = Command::LeaveGroup; command.number = number; enqueue(std::move(command));
    }
}
#endif // TC_WITH_TOXCORE の設定範囲。

void sendMessageFromUi() {
    const std::wstring text = readControl(gInput);
    if (text.empty()) return;
#ifdef TC_WITH_TOXCORE
    if (gActiveTab == kTabPrivate) {
        const int selected = static_cast<int>(SendMessageW(gFriends, LB_GETCURSEL, 0, 0));
        if (selected == CB_ERR) { appendLog(L"請先選擇私人聯絡人。"); return; }
        const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
        Command command; command.kind = Command::SendPrivate; command.number = number; command.text = narrowUtf8(text); enqueue(std::move(command));
    } else {
        const int selected = static_cast<int>(SendMessageW(gGroups, LB_GETCURSEL, 0, 0));
        if (selected == CB_ERR) { appendLog(L"請先選擇或加入公開群組。"); return; }
        const uint32_t number = static_cast<uint32_t>(SendMessageW(gGroups, LB_GETITEMDATA, selected, 0));
        Command command; command.kind = Command::SendPublic; command.number = number; command.text = narrowUtf8(text); enqueue(std::move(command));
    }
    SetWindowTextW(gInput, L"");
#else
    appendLog(L"目前這個主程式建置未包含 ToxCore 網路核心，無法傳送訊息。請使用完整建置設定重新建置 VRC Classic。 ");
#endif
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_ERASEBKGND: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        RECT rc{}; GetClientRect(hwnd, &rc);
        VRCClassicPaintThemeBackground(dc, &rc, gThemeId);
        return 1;
    }
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gThemeId);
        const bool content = message == WM_CTLCOLOREDIT || message == WM_CTLCOLORLISTBOX ||
            message == WM_CTLCOLORBTN || message == WM_CTLCOLORSCROLLBAR;
        SetTextColor(dc, palette.text);
        SetBkColor(dc, content ? palette.surface : palette.window);
        SetBkMode(dc, message == WM_CTLCOLORSTATIC ? TRANSPARENT : OPAQUE);
        HBRUSH brush = content ? gThemeSurfaceBrush : gThemeWindowBrush;
        if (brush) return reinterpret_cast<LRESULT>(brush);
        return reinterpret_cast<LRESULT>(GetSysColorBrush(COLOR_BTNFACE));
    }
    case WM_CREATE: {
        { std::lock_guard<std::mutex> lock(gEventMutex); gMain = hwnd; }
        gFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        gToxId = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"TC ID：等待模組啟動……", WS_CHILD | WS_VISIBLE | ES_READONLY | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TC_T_ID)), nullptr, nullptr);
        gCopyId = CreateWindowW(L"BUTTON", L"複製 ID", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_COPY_ID)), nullptr, nullptr);
        gSoundSettings = CreateWindowW(L"BUTTON", L"音效管理…", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SOUND_SETTINGS)), nullptr, nullptr);
        gTab = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TAB)), nullptr, nullptr);
        TCITEMW item{}; item.mask = TCIF_TEXT; item.pszText = const_cast<LPWSTR>(L"私人聊天室"); TabCtrl_InsertItem(gTab, 0, &item);
        item.pszText = const_cast<LPWSTR>(L"公開聊天室／群組"); TabCtrl_InsertItem(gTab, 1, &item);
        gContactFrame = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ETCHEDFRAME, 0,0,0,0, hwnd, nullptr, nullptr, nullptr);
        gChatFrame = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ETCHEDFRAME, 0,0,0,0, hwnd, nullptr, nullptr, nullptr);
        gLog = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_LOG)), nullptr, nullptr);
        gFriendId = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_FRIEND_ID)), nullptr, nullptr);
        gAddFriend = CreateWindowW(L"BUTTON", L"手動加入", WS_CHILD | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_ADD_FRIEND)), nullptr, nullptr);
        gFriends = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LBS_NOTIFY | LBS_HASSTRINGS | WS_VSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_FRIENDS)), nullptr, nullptr);
        gRemoveFriend = CreateWindowW(L"BUTTON", L"解除好友", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_REMOVE_FRIEND)), nullptr, nullptr);
        gScanNow = CreateWindowW(L"BUTTON", L"立即掃描 VRChat 好友 Bio", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SCAN_NOW)), nullptr, nullptr);
        gChatTitle = CreateWindowW(L"STATIC", L"尚未選擇對話", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CHAT_TITLE)), nullptr, nullptr);
        gContactsLabel = CreateWindowW(L"STATIC", L"聯絡人／私人對話（右鍵管理）", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, nullptr, nullptr, nullptr);
        gRoomsLabel = CreateWindowW(L"STATIC", L"公開聊天室／群組", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, nullptr, nullptr, nullptr);
        gGroupId = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GROUP_ID)), nullptr, nullptr);
        gJoinGroup = CreateWindowW(L"BUTTON", L"加入群組", WS_CHILD | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_JOIN_GROUP)), nullptr, nullptr);
        gCreateGroup = CreateWindowW(L"BUTTON", L"建立公開群組", WS_CHILD | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CREATE_GROUP)), nullptr, nullptr);
        gGroups = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_TABSTOP | LBS_NOTIFY | LBS_HASSTRINGS | WS_VSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GROUPS)), nullptr, nullptr);
        gInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_INPUT)), nullptr, nullptr);
        gSend = CreateWindowW(L"BUTTON", L"傳送", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SEND)), nullptr, nullptr);
        gCall = CreateWindowW(L"BUTTON", L"電話功能尚未啟用", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_CALL)), nullptr, nullptr);
        EnableWindow(gCall, FALSE);
        gStatus = CreateWindowW(L"STATIC", L"TC 正在初始化……", WS_CHILD | WS_VISIBLE | SS_LEFT, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_STATUS)), nullptr, nullptr);
        gBioStatus = CreateWindowW(L"STATIC", L"VRChat 簡介：等待 TC ID 建立後檢查。", WS_CHILD | WS_VISIBLE | SS_LEFT, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BIO_STATUS)), nullptr, nullptr);
        gBioPreview = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"尚未讀取 VRChat 個人簡介。", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BIO_PREVIEW)), nullptr, nullptr);
        gBioCheckAdd = CreateWindowW(L"BUTTON", L"檢查並自動加入", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BIO_CHECK_ADD)), nullptr, nullptr);
        gBioOpen = CreateWindowW(L"BUTTON", L"開啟 VRChat 簡介", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BIO_OPEN)), nullptr, nullptr);
        gBioCopy = CreateWindowW(L"BUTTON", L"複製 TC 標記", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BIO_COPY)), nullptr, nullptr);
        gBioDisable = CreateWindowW(L"BUTTON", L"停用簡介自動辨識（手動 TC ID 模式）", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_BIO_DISABLE)), nullptr, nullptr);
        gBioAutoDetectionDisabled = GetPrivateProfileIntW(L"ProfileLink", L"DisableBioDetection", 0, gBioSettingsPath.c_str()) != 0;
        SendMessageW(gBioDisable, BM_SETCHECK, gBioAutoDetectionDisabled ? BST_CHECKED : BST_UNCHECKED, 0);
        HWND controls[] = {gToxId,gCopyId,gSoundSettings,gTab,gLog,gFriendId,gAddFriend,gFriends,gGroupId,gJoinGroup,gCreateGroup,gGroups,gInput,gSend,gCall,gStatus,gBioStatus,gBioPreview,gBioCheckAdd,gBioOpen,gBioCopy,gBioDisable,gRemoveFriend,gScanNow,gChatTitle,gContactsLabel,gRoomsLabel,gContactFrame,gChatFrame};
        for (HWND control : controls) applyFont(control);
        layoutControls(hwnd); switchTab(kTabPrivate);
#ifdef TC_WITH_TOXCORE
        appendLog(L"TC 已在 VRC Classic 主視窗內啟動。TC 身分資料與 VRChat 帳戶分開保存，並由 Windows DPAPI 加密。");
        startToxWorker();
#else
        SetWindowTextW(gStatus, L"此建置未包含 ToxCore 網路核心；TC 頁面仍已整合在主程式內。");
        appendLog(L"TC 頁面已整合進主程式，但此建置沒有啟用 ToxCore，因此私人訊息與公開群組暫不可用。語音功能尚未整合。");
        EnableWindow(gSend, FALSE); EnableWindow(gAddFriend, FALSE); EnableWindow(gJoinGroup, FALSE); EnableWindow(gCreateGroup, FALSE);
        EnableWindow(gBioCheckAdd, FALSE); EnableWindow(gBioOpen, FALSE); EnableWindow(gBioCopy, FALSE); EnableWindow(gBioDisable, FALSE);
#endif
        return 0;
    }
    case WM_SIZE: layoutControls(hwnd); return 0;
    case WM_NOTIFY:
        if (reinterpret_cast<NMHDR*>(lParam)->hwndFrom == gTab && reinterpret_cast<NMHDR*>(lParam)->code == TCN_SELCHANGE) {
            switchTab(TabCtrl_GetCurSel(gTab)); return 0;
        }
        break;
    case WM_CONTEXTMENU:
#ifdef TC_WITH_TOXCORE
        if (reinterpret_cast<HWND>(wParam) == gFriends) { showContactContextMenu(hwnd, lParam); return 0; }
        if (reinterpret_cast<HWND>(wParam) == gGroups) { showGroupContextMenu(hwnd, lParam); return 0; }
#endif
        break;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BIO_CHECK_ADD:
#ifdef TC_WITH_TOXCORE
            if (!gBioAutoDetectionDisabled) {
                SetWindowTextW(gBioStatus, L"正在從 VRChat 重新讀取最新簡介……");
                EnableWindow(gBioCheckAdd, FALSE);
                queueBioRead(true);
            }
#else
            appendLog(L"此建置未包含 ToxCore；Bio 聯動不可用。");
#endif
            return 0;
        case IDC_BIO_OPEN:
            openOwnVrchatProfile(hwnd);
            appendLog(L"已開啟 VRChat 個人頁面。修改並儲存簡介後，返回 TC 按「檢查並自動加入」；按鈕會重新檢查空間並在足夠時追加標記。");
            return 0;
        case IDC_BIO_COPY:
            if (!gBioMarker.empty() && copyTextToClipboard(hwnd, gBioMarker))
                MessageBoxW(hwnd, L"TC 辨識碼已複製。你可以稍後手動貼到 VRChat 個人簡介尾端。", L"VRC Classic — TC", MB_OK | MB_ICONINFORMATION);
            else MessageBoxW(hwnd, L"尚未取得 TC ID，暫時無法產生辨識碼。", L"VRC Classic — TC", MB_OK | MB_ICONWARNING);
            return 0;
        case IDC_BIO_DISABLE:
            if (HIWORD(wParam) == BN_CLICKED) {
                const bool disabled = SendMessageW(gBioDisable, BM_GETCHECK, 0, 0) == BST_CHECKED;
                if (!persistBioDetectionDisabled(disabled)) {
                    SendMessageW(gBioDisable, BM_SETCHECK, gBioAutoDetectionDisabled ? BST_CHECKED : BST_UNCHECKED, 0);
                    appendLog(L"Bio 設定未變更：無法完成本機持久化寫入。");
                    return 0;
                }
                if (disabled) {
                    appendLog(L"已停用本人 VRChat Bio 標記檢查與更新。TC 私人／公開聊天室仍可使用；好友 Bio 背景掃描可在「程式設定 → TC 通訊」獨立管理。");
                } else {
#ifdef TC_WITH_TOXCORE
                    appendLog(L"已重新啟用簡介辨識；正在重新讀取目前帳戶的個人簡介。");
                    queueBioRead(false);
#endif
                }
            }
            return 0;
        case IDC_FRIENDS:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                const LRESULT selected = SendMessageW(gFriends, LB_GETCURSEL, 0, 0);
                if (selected != LB_ERR) {
                    const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
                    gFriendUnread[number] = 0; refreshFriendRow(number);
                }
                setFriendRemovalAvailability();
                renderConversation();
            }
            return 0;
        case IDC_GROUPS:
            if (HIWORD(wParam) == LBN_SELCHANGE) {
                const LRESULT selected = SendMessageW(gGroups, LB_GETCURSEL, 0, 0);
                if (selected != LB_ERR) {
                    const uint32_t number = static_cast<uint32_t>(SendMessageW(gGroups, LB_GETITEMDATA, selected, 0));
                    gGroupUnread[number] = 0; refreshGroupRow(number);
                }
                renderConversation();
            }
            return 0;
        case IDC_SEND: sendMessageFromUi(); return 0;
        case IDC_SOUND_SETTINGS: manageSelectedFriendSounds(hwnd); return 0;
        case IDC_COPY_ID: {
            const std::wstring text = readControl(gToxId);
            const size_t colon = text.find(L'：');
            if (colon != std::wstring::npos) {
                const std::wstring id = text.substr(colon + 1);
                if (OpenClipboard(hwnd)) {
                    EmptyClipboard(); const size_t bytes = (id.size() + 1) * sizeof(wchar_t);
                    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
                    if (memory) { void* ptr = GlobalLock(memory); if (ptr) { memcpy(ptr, id.c_str(), bytes); GlobalUnlock(memory); SetClipboardData(CF_UNICODETEXT, memory); } else GlobalFree(memory); }
                    CloseClipboard();
                }
            }
            return 0;
        }
        case IDC_ADD_FRIEND: {
#ifdef TC_WITH_TOXCORE
            if (GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) == 0) {
                appendLog(L"手動加入功能目前隱藏；請先到「程式設定 → TC 通訊」啟用進階功能。"); return 0;
            }
            Command command; command.kind = Command::AddFriend; command.text = narrowUtf8(readControl(gFriendId)); enqueue(std::move(command));
#else
            appendLog(L"TC 通訊核心尚未載入。");
#endif
            return 0;
        }
        case IDC_REMOVE_FRIEND: {
#ifdef TC_WITH_TOXCORE
            const int selected = static_cast<int>(SendMessageW(gFriends, LB_GETCURSEL, 0, 0));
            if (selected == LB_ERR) { appendLog(L"請先選擇要解除的 TC 聯絡人。"); return 0; }
            const uint32_t number = static_cast<uint32_t>(SendMessageW(gFriends, LB_GETITEMDATA, selected, 0));
            std::string selectedKey;
            { std::lock_guard<std::mutex> lock(gFriendKeyMutex); const auto it = gFriendPublicKeys.find(number); if (it != gFriendPublicKeys.end()) selectedKey = it->second; }
            if (GetPrivateProfileIntW(L"Advanced", L"ShowManualAdd", 0, gTcSettingsPath.c_str()) == 0 || !isManualOnlyContact(selectedKey)) {
                appendLog(L"解除好友僅適用於已啟用進階功能後自行手動加入的 TC 聯絡人；VRChat 好友配對的聯絡人不可解除。"); return 0;
            }
            if (MessageBoxW(hwnd, L"確定解除這位自行手動加入的 TC 聯絡人？VRChat 好友配對的 TC 聯絡人不可解除。", L"VRC Classic — TC 聯絡人管理", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                Command command; command.kind = Command::RemoveFriend; command.number = number; enqueue(std::move(command));
            }
#endif
            return 0;
        }
        case IDC_SCAN_NOW: {
#ifdef TC_WITH_TOXCORE
            gManualScanRequested.store(true);
            gBioScanWaitCv.notify_all();
            appendLog(L"已排入手動好友 Bio 掃描；不會阻塞聊天室或 TC 網路迴圈。" );
#endif
            return 0;
        }
        case IDC_JOIN_GROUP: {
#ifdef TC_WITH_TOXCORE
            Command command; command.kind = Command::JoinGroup; command.text = narrowUtf8(readControl(gGroupId)); enqueue(std::move(command));
#else
            appendLog(L"TC 通訊核心尚未載入。");
#endif
            return 0;
        }
        case IDC_CREATE_GROUP: {
#ifdef TC_WITH_TOXCORE
            Command command; command.kind = Command::CreateGroup; command.text = "VRC Classic TC Public"; enqueue(std::move(command));
#else
            appendLog(L"TC 通訊核心尚未載入。");
#endif
            return 0;
        }
        }
        break;
    case WM_TC_EVENT: {
        std::unique_ptr<UiEvent> event(reinterpret_cast<UiEvent*>(lParam));
        if (!event) return 0;
        if (event->type == 1) SetWindowTextW(gStatus, event->text.c_str());
        else if (event->type == 2) appendLog(event->text);
        else if (event->type == 3) {
            gFriendLabels[event->id] = event->text;
            bool already = false;
            const LRESULT count = SendMessageW(gFriends, LB_GETCOUNT, 0, 0);
            for (LRESULT i = 0; i < count; ++i) {
                if (SendMessageW(gFriends, LB_GETITEMDATA, i, 0) == event->id) { already = true; break; }
            }
            if (!already) {
                const std::wstring label = friendRowText(event->id);
                const LRESULT index = SendMessageW(gFriends, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
                if (index != LB_ERR && index != LB_ERRSPACE) {
                    SendMessageW(gFriends, LB_SETITEMDATA, index, event->id);
                    if (SendMessageW(gFriends, LB_GETCURSEL, 0, 0) == LB_ERR) SendMessageW(gFriends, LB_SETCURSEL, index, 0);
                }
            } else refreshFriendRow(event->id);
        }
        else if (event->type == 4) {
            gGroupLabels[event->id] = event->text;
            bool already = false;
            const LRESULT count = SendMessageW(gGroups, LB_GETCOUNT, 0, 0);
            for (LRESULT i = 0; i < count; ++i) if (SendMessageW(gGroups, LB_GETITEMDATA, i, 0) == event->id) { already = true; break; }
            if (!already) {
                const std::wstring label = groupRowText(event->id);
                const LRESULT index = SendMessageW(gGroups, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
                if (index != LB_ERR && index != LB_ERRSPACE) { SendMessageW(gGroups, LB_SETITEMDATA, index, event->id); if (SendMessageW(gGroups, LB_GETCURSEL, 0, 0) == LB_ERR) SendMessageW(gGroups, LB_SETCURSEL, index, 0); }
            } else refreshGroupRow(event->id);
        }
        else if (event->type == 12) {
            const LRESULT count = SendMessageW(gFriends, LB_GETCOUNT, 0, 0);
            for (LRESULT i = count - 1; i >= 0; --i) {
                if (SendMessageW(gFriends, LB_GETITEMDATA, i, 0) == event->id) { SendMessageW(gFriends, LB_DELETESTRING, i, 0); break; }
            }
            gConversationHistory.erase(L"P:" + std::to_wstring(event->id));
            gFriendLabels.erase(event->id); gFriendUnread.erase(event->id);
            renderConversation();
        }
        else if (event->type == 15) {
            switchTab(gActiveTab);
            layoutControls(hwnd);
        }
        else if (event->type == 14) {
            const LRESULT count = SendMessageW(gGroups, LB_GETCOUNT, 0, 0);
            for (LRESULT i = count - 1; i >= 0; --i) {
                if (SendMessageW(gGroups, LB_GETITEMDATA, i, 0) == event->id) { SendMessageW(gGroups, LB_DELETESTRING, i, 0); break; }
            }
            gGroupLabels.erase(event->id); gGroupUnread.erase(event->id);
            gConversationHistory.erase(L"G:" + std::to_wstring(event->id));
            renderConversation(); appendLog(event->text);
        }
        else if (event->type == 20) {
            const bool outgoing = event->extra.rfind(L"OUT|", 0) == 0;
            const std::wstring key = L"P:" + std::to_wstring(event->id);
            const std::wstring author = outgoing ? L"我" : (event->extra.rfind(L"IN|", 0) == 0 ? event->extra.substr(3) : L"好友");
            if (!outgoing && !isConversationVisible(key)) ++gFriendUnread[event->id];
            addConversationLine(key, author, event->text);
            refreshFriendRow(event->id);
        }
        else if (event->type == 21) {
            const bool outgoing = event->extra.rfind(L"OUT|", 0) == 0;
            const std::wstring key = L"G:" + std::to_wstring(event->id);
            const std::wstring author = outgoing ? L"我" : (event->extra.rfind(L"IN|", 0) == 0 ? L"成員 " + event->extra.substr(3) : L"群組成員");
            if (!outgoing && !isConversationVisible(key)) ++gGroupUnread[event->id];
            addConversationLine(key, author, event->text);
            refreshGroupRow(event->id);
        }
        else if (event->type == 5) {
            SetWindowTextW(gGroupId, event->text.c_str()); appendLog(L"已建立公開群組。請將上方 Chat ID 分享給要加入的人。");
        }
        else if (event->type == 6) {
            gToxIdHex = event->text;
            gBioMarker = makeBioMarker(gToxIdHex);
            SetWindowTextW(gToxId, (L"TC ID：" + event->text).c_str());
            updateBioPanel();
#ifdef TC_WITH_TOXCORE
            if (!gBioAutoDetectionDisabled) {
                appendLog(L"TC ID 已建立。正在讀取目前帳戶的 VRChat 簡介並檢查 512 字元空間；不會自動修改。");
                queueBioRead(false);
            }
#endif
        }
        else if (event->type == 8) {
            // Bio 検出を無効にした後で読み取りが完了しても、
            // 古い警告を表示したり、その後の処理を始めたりしない。
            if (gBioAutoDetectionDisabled) { updateBioPanel(); return 0; }
            EnableWindow(gBioCheckAdd, !gBioMarker.empty());
            if (event->id & 0x80000000u) {
                gBioLoaded = false;
                SetWindowTextW(gBioStatus, (L"無法讀取 VRChat 簡介：" + event->extra).c_str());
                appendLog(L"讀取 VRChat 個人簡介失敗：" + event->extra);
                return 0;
            }
            if (event->id & 0x40000000u) {
                gCurrentBio = event->text;
                gBioLoaded = true;
                updateBioPanel();
                SetWindowTextW(gBioStatus, event->extra.c_str());
                appendLog(event->extra);
                return 0; // 古い GET 応答を見て、もう一度確認を出したり追記したりしない。
            }
            gCurrentBio = event->text;
            gBioLoaded = true;
            updateBioPanel();
            const std::wstring existingBioTcId = findTcMarkerIdInBio(gCurrentBio);
            if (!existingBioTcId.empty()) {
                if (existingBioTcId == toxIdFromBioMarker(gBioMarker))
                    appendLog(L"目前 VRChat 簡介已包含目前 TC 身分的辨識碼，不需要重複加入。");
                else {
                    const std::wstring note = L"目前 VRChat 簡介已包含另一個有效 TC 辨識碼（" + existingBioTcId + L"），為避免重複或意外更換身分，不會自動追加第二個標記。";
                    SetWindowTextW(gBioStatus, note.c_str()); appendLog(note);
                }
            } else {
                const std::wstring candidate = bioMarkerCandidate(gCurrentBio, gBioMarker);
                if (candidate.size() > kVrchatBioMaxLength) {
                    if (!gBioWarningShown || event->id == 1u)
                        showBioInsufficientSpaceChoice(hwnd, gCurrentBio);
                } else if (event->id == 1u) {
                    // ユーザーが押した操作を明示的な追記要求として扱う。
                    // サーバーをもう一度読み直し、まだ条件に合う場合だけ反映する。
                    SetWindowTextW(gBioStatus, L"空間足夠。正在再次讀取伺服器上的最新簡介，確認後自動追加 TC 辨識碼……");
                    EnableWindow(gBioCheckAdd, FALSE);
                    queueBioAppend();
                } else if (!gBioInitialAppendPromptShown) {
                    gBioInitialAppendPromptShown = true;
                    const std::wstring prompt = L"TC ID 已建立，VRChat 個人簡介空間足夠。\n\n目前長度：" + std::to_wstring(gCurrentBio.size()) +
                        L" / 512\n追加 TC 標記後：" + std::to_wstring(candidate.size()) + L" / 512\n\n要現在將辨識碼追加到簡介尾端嗎？原有內容會完整保留。";
                    if (MessageBoxW(hwnd, prompt.c_str(), L"VRC Classic — 加入 TC 辨識碼", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
                        SetWindowTextW(gBioStatus, L"空間足夠。正在再次讀取伺服器上的最新簡介，確認後自動追加 TC 辨識碼……");
                        EnableWindow(gBioCheckAdd, FALSE);
                        queueBioAppend();
                    }
                }
            }
        }
        else if (event->type == 9) {
            EnableWindow(gBioCheckAdd, !gBioAutoDetectionDisabled && !gBioMarker.empty());
            if (event->id == 1u) {
                gCurrentBio = event->text; gBioLoaded = true; updateBioPanel();
                appendLog(L"VRChat 個人簡介已成功加入 TC 辨識碼。");
                if (!event->extra.empty()) appendLog(event->extra);
                MessageBoxW(hwnd, L"已成功將 TC 辨識碼提交至 VRChat 個人簡介。原有簡介內容已保留，並已保存本機防重複紀錄。", L"VRC Classic — TC", MB_OK | MB_ICONINFORMATION);
            } else if (event->id == 2u) {
                gCurrentBio = event->text; gBioLoaded = true; updateBioPanel();
                const std::wstring statusMessage = event->extra.empty() ? L"VRChat 個人簡介原本已包含有效 TC 辨識碼，沒有重複寫入。" : event->extra;
                SetWindowTextW(gBioStatus, statusMessage.c_str());
                appendLog(statusMessage);
            } else if (event->id == 0u) {
                gCurrentBio = event->text; gBioLoaded = true; updateBioPanel();
                appendLog(L"再次寫入前發現簡介空間已不足，未修改任何內容。");
                showBioInsufficientSpaceChoice(hwnd, gCurrentBio);
            } else {
                SetWindowTextW(gBioStatus, (L"更新 VRChat 簡介失敗：" + event->extra).c_str());
                appendLog(L"更新 VRChat 個人簡介失敗：" + event->extra);
                MessageBoxW(hwnd, event->extra.c_str(), L"VRC Classic — TC 更新失敗", MB_OK | MB_ICONERROR);
            }
        }
        else if (event->type == 7) {
            std::wstring prompt = event->text + L"\n\nTC 公開識別碼：\n" + event->extra + L"\n\n接受並加入聯絡人清單嗎？";
            if (MessageBoxW(hwnd, prompt.c_str(), L"VRC Classic — TC", MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) {
#ifdef TC_WITH_TOXCORE
                Command command; command.kind = Command::AcceptFriendRequest; command.text = narrowUtf8(event->extra); enqueue(std::move(command));
#endif
            }
        }
        return 0;
    }
    case WM_CLOSE: ShowWindow(hwnd, SW_HIDE); return 0;
    case WM_DESTROY: {
        // TC 画面は VRC Classic が所有する子ページ。
        // 埋め込みモジュールから WM_QUIT を送ったり、2つ目のメッセージループを作ったりしない。
        HWND destroyedPage = nullptr;
        {
            std::lock_guard<std::mutex> lock(gEventMutex);
            destroyedPage = gMain;
            gMain = nullptr; // ワーカーから新しいイベントを送らないようにする。
        }
#ifdef TC_WITH_TOXCORE
        stopToxWorker();
#endif
        if (gThemeWindowBrush) { DeleteObject(gThemeWindowBrush); gThemeWindowBrush = nullptr; }
        if (gThemeSurfaceBrush) { DeleteObject(gThemeSurfaceBrush); gThemeSurfaceBrush = nullptr; }
        if (destroyedPage) {
            MSG pending{};
            while (PeekMessageW(&pending, destroyedPage, WM_TC_EVENT, WM_TC_EVENT, PM_REMOVE))
                delete reinterpret_cast<UiEvent*>(pending.lParam);
        }
        gToxId = gCopyId = gSoundSettings = gTab = gLog = gFriendId = nullptr;
        gAddFriend = gFriends = gGroupId = gJoinGroup = gCreateGroup = gGroups = nullptr;
        gRemoveFriend = gScanNow = gChatTitle = nullptr;
        gContactsLabel = gRoomsLabel = nullptr;
        gContactFrame = gChatFrame = nullptr;
        gInput = gSend = gCall = gStatus = nullptr;
        gConversationHistory.clear(); gFriendLabels.clear(); gGroupLabels.clear(); gFriendUnread.clear(); gGroupUnread.clear(); gCurrentConversationKey.clear();
        gBioStatus = gBioPreview = gBioCheckAdd = gBioOpen = gBioCopy = gBioDisable = nullptr;
        gToxIdHex.clear(); gBioMarker.clear(); gCurrentBio.clear(); gBioLoaded = false; gBioWarningShown = false; gBioInitialAppendPromptShown = false;
        return 0;
    }
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

} // 名前空間の終わり。

extern "C" void VRCClassicTC_SetTheme(int themeId) {
    gThemeId = VrcClassicIsThemeIdValid(themeId) ? themeId : VRC_THEME_CLASSIC;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gThemeId);
    if (gThemeWindowBrush) DeleteObject(gThemeWindowBrush);
    if (gThemeSurfaceBrush) DeleteObject(gThemeSurfaceBrush);
    gThemeWindowBrush = CreateSolidBrush(palette.window);
    gThemeSurfaceBrush = CreateSolidBrush(palette.surface);
    if (gMain && IsWindow(gMain)) {
        InvalidateRect(gMain, nullptr, TRUE);
        EnumChildWindows(gMain, [](HWND child, LPARAM enable) -> BOOL {
            SetWindowTheme(child, enable ? L"" : nullptr, enable ? L"" : nullptr);
            InvalidateRect(child, nullptr, TRUE);
            return TRUE;
        }, VrcClassicIsCustomTheme(gThemeId) ? TRUE : FALSE);
        VRCClassicApplyThemeToControls(gMain, gThemeId);
    }
}

extern "C" HWND VRCClassicTC_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont,
    const wchar_t* accountId, const wchar_t* username) {
    if (!parent || !IsWindow(parent) || !accountId || !*accountId) return nullptr;
    {
        std::lock_guard<std::mutex> lock(gEventMutex);
        if (gMain && IsWindow(gMain)) return nullptr;
    }
    gModuleInstance = instance ? instance : GetModuleHandleW(nullptr);
    gAccountId = accountId;
    gUsername = username ? username : L"";
    gFont = hostFont ? hostFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    try {
        std::wstring pathError;
        if (!initializePaths(&pathError)) {
            MessageBoxW(parent, pathError.c_str(), L"VRC Classic — TC 儲存位置錯誤", MB_OK | MB_ICONERROR);
            return nullptr;
        }
#ifdef TC_WITH_TOXCORE
        if (!hasConsent()) {
            const wchar_t* warning =
                L"即將初次啟用 TC 通訊模組。\n\n"
                L"TC 會在本機建立獨立 TC 身分，並將金鑰／聯絡資料保存於本 Windows 使用者的 DPAPI 加密檔案。\n"
                L"TC 使用公開 DHT 節點協助尋找節點，之後可與聯絡人進行點對點加密通訊；網路節點仍可能觀察到連線中繼資料。\n\n"
                L"TC ID 建立後，若未停用簡介辨識，TC 會讀取你自己的 VRChat 個人簡介並計算 512 字元剩餘空間；不會自行修改。空間足夠時，TC 會先詢問是否追加；你也可以主動按「檢查並自動加入」。空間不足時可先開啟個人頁修改，回到 TC 後再按一次該按鈕；每次寫入前都會重新檢查最新簡介與 512 字元限制。\n"
                L"TC 會在啟動後立即掃描你目前 VRChat 好友的公開個人簡介，之後依設定定期掃描。找到有效的 TC 標記時，會自動向該 TC ID 送出一般 Tox 好友請求；對方仍須接受請求才能聊天。掃描只保存必要的 TC ID、VRChat User ID 與可選顯示名稱，不保存 Bio 原文。\n"
                L"TC 頁面預設隱藏手動加入聯絡人。若要手動加入非 VRChat 好友或一般 Tox 使用者，可在「程式設定 → TC 通訊」啟用進階功能；首次啟用前會另行顯示風險警告。\n"
                L"訊息可能因對方離線、NAT、防火牆或網路狀況而無法即時傳達；電話功能尚未啟用。\n\n"
                L"請遵守所在地法律與網路服務規範。是否啟用由你自行決定。\n\n"
                L"同意並建立 TC 身分嗎？";
            if (MessageBoxW(parent, warning, L"VRC Classic — TC 初次啟用警告",
                    MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
                return nullptr;
            }
            if (!grantConsent()) {
                MessageBoxW(parent, L"無法保存 TC 同意記錄，因此不會建立 TC 身分。",
                    L"VRC Classic — TC", MB_OK | MB_ICONERROR);
                return nullptr;
            }
        }
#endif
        INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_TAB_CLASSES};
        InitCommonControlsEx(&controls);
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = windowProc;
        wc.hInstance = gModuleInstance;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = kClassName;
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return nullptr;
        HWND page = CreateWindowExW(WS_EX_CONTROLPARENT, kClassName, L"",
            WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            0, 0, 0, 0, parent, nullptr, gModuleInstance, nullptr);
        if (page && VrcClassicIsCustomTheme(gThemeId)) VRCClassicApplyThemeToControls(page, gThemeId);
        return page;
    } catch (...) {
        return nullptr;
    }
}

extern "C" int VRCClassicTC_GetIdentityId(wchar_t* idOut, unsigned int idCapacity) {
    if (!idOut || idCapacity == 0 || gToxIdHex.empty() || gToxIdHex.size() + 1 > idCapacity) { if (idOut && idCapacity) idOut[0] = L'\0'; return 0; }
    memcpy(idOut, gToxIdHex.c_str(), (gToxIdHex.size() + 1) * sizeof(wchar_t));
    return 1;
}

extern "C" void VRCClassicTC_NotifySettingsChanged() {
#ifdef TC_WITH_TOXCORE
    // VRChat の表示名を保存しない設定は、プライバシーに関わる操作。
    // 以前保存した名前はすぐ消し、フレンド照合とプロフィールを開くために必要な
    // UserId / 公開鍵の対応だけを残す。
    clearPersistedVrchatDisplayNames();
    setFriendRemovalAvailability();
    gTcSettingsChanged.store(true);
    gBioScanWaitCv.notify_all();
    postEvent(15, L"TC 設定已更新。", 0);
#endif
}

extern "C" void VRCClassicTC_ResizePage(HWND page, int x, int y, int width, int height) {
    if (page && IsWindow(page)) MoveWindow(page, x, y, (std::max)(0, width), (std::max)(0, height), FALSE);
}

extern "C" void VRCClassicTC_ShowPage(HWND page, BOOL show) {
    if (page && IsWindow(page)) ShowWindow(page, show ? SW_SHOWNA : SW_HIDE);
}

extern "C" void VRCClassicTC_DestroyPage(HWND page) {
    if (page && IsWindow(page)) DestroyWindow(page);
}
