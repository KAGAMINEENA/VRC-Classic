#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#ifndef _WIN32_IE
#define _WIN32_IE 0x0600
#endif

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#ifndef LVSIL_GROUPHEADER
#define LVSIL_GROUPHEADER 3
#endif
#include <winhttp.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wincred.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <objidl.h>
// GDI+ headers in the Windows 10 SDK use the Win32 min/max macros internally.
// Keep NOMINMAX disabled while including Windows/GDI+ headers, then remove the
// macros before any C++ standard headers or std::min/std::max calls are parsed.
#include <gdiplus.h>
#include "../TC/TCModule.h"
#include "../TC/TCBioMarker.h"
#include "../VRCClassicTheme.h"
#include "../resource.h"
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cwchar>
#include <cwctype>
#include <memory>
#include <new>
#include <stdexcept>
#include <functional>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <iterator>
#include <cmath>
#include <set>
#include <mutex>
#include <string>
#include <thread>
#include <variant>
#include <utility>
#include <vector>
#include "../VRCClassicStorage.h"
#include <deque>
#include <random>
#include <ctime>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

constexpr wchar_t kAppName[] = L"VRC Classic";
constexpr wchar_t kApiHost[] = L"api.vrchat.cloud";
constexpr wchar_t kApiPrefix[] = L"/api/1/";
constexpr UINT WM_APP_RESULT = WM_APP + 10;
constexpr UINT WM_APP_STATUS = WM_APP + 11;
constexpr UINT WM_APP_RESULT_APPLY = WM_APP + 12;
constexpr UINT WM_APP_BACKGROUND_RESULT = WM_APP + 13;
constexpr UINT_PTR IDT_TRANSFER_FLOW = 20;
constexpr UINT_PTR IDT_AUTO_REFRESH = 21;
constexpr UINT_PTR IDT_THEME_DISCOVERY = 26;
constexpr UINT_PTR IDT_NOTIFICATION_POPUP = 22;
constexpr UINT WM_APP_TRAY_CALLBACK = WM_APP + 14;
constexpr UINT WM_APP_SAVE_COLUMNS = WM_APP + 15;
constexpr UINT WM_APP_PROFILE_IMAGE_READY = WM_APP + 16;
constexpr UINT WM_APP_PROFILE_MUTUALS_READY = WM_APP + 17;
constexpr UINT WM_APP_PROFILE_REPRESENTED_READY = WM_APP + 18;
constexpr UINT WM_APP_PROFILE_GROUPS_READY = WM_APP + 19;
constexpr UINT WM_APP_PROFILE_ENTITY_READY = WM_APP + 20;
constexpr UINT WM_APP_PROFILE_SETTINGS_CHANGED = WM_APP + 21;
constexpr UINT WM_APP_TC_BIO_UPDATED = WM_APP + 27;
constexpr UINT WM_APP_BIRTHDAY_FRIENDS_READY = WM_APP + 28;
struct TcBioUpdatedNotice { std::string accountId; std::string bioUtf8; };
constexpr UINT WM_APP_ROOM_IMAGE_READY = WM_APP + 22;
constexpr UINT WM_APP_OVERVIEW_BANNER_READY = WM_APP + 23;
constexpr UINT WM_APP_RESOURCE_IMAGE_READY = WM_APP + 24;
constexpr UINT WM_APP_FRIEND_BANNER_READY = WM_APP + 25;
constexpr UINT WM_APP_ACTIVITY_WORLD_NAMES_READY = WM_APP + 26;
constexpr UINT_PTR IDT_PROFILE_LOADING = 23;
constexpr UINT_PTR IDT_PROFILE_IMAGE_BATCH = 24;
constexpr UINT_PTR IDT_ACTIVITY_DELETE_ARM = 25;
constexpr UINT_PTR IDT_BIRTHDAY_CHECK = 27;
constexpr LPARAM kFavoriteFolderDataBase = 10000;

std::wstring makeUserAgent() {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring path = (n > 0 && n < MAX_PATH) ? appData : L".";
    path += L"\\VRCClassic\\settings.ini";
    wchar_t contact[256]{};
    GetPrivateProfileStringW(L"Program", L"ContactInfo", L"", contact, 256, path.c_str());
    std::wstring agent = L"VRCClassic/0.6.4";
    if (contact[0]) { agent += L" "; agent += contact; }
    return agent;
}

enum ControlId {
    IDC_USERNAME = 1001,
    IDC_PASSWORD,
    IDC_LOGIN,
    IDC_ACCOUNT,
    IDC_SEARCH,
    IDC_SEARCH_BUTTON,
    IDC_SEARCH_CLEAR,
    IDC_OVERVIEW_BANNER = 1500,
    IDC_REFRESH,
    IDC_TREE,
    IDC_LIST,
    IDC_OTP_LABEL,
    IDC_OTP_CODE,
    IDC_OTP_VERIFY,
    IDC_OTP_CANCEL,
    IDC_SORT,
    IDC_MOVE_UP,
    IDC_MOVE_DOWN,
    IDC_SORT_LABEL,
    IDC_REMEMBER_ACCOUNT,
    IDC_REMEMBER_PASSWORD,
    IDC_PAGE_SIZE,
    IDC_PAGE_PREVIOUS,
    IDC_PAGE_NEXT,
    IDC_PAGE_LABEL,
    IDC_PAGE_SIZE_LABEL,
    IDC_PAGE_JUMP,
    IDC_PAGE_JUMP_BUTTON,
    IDC_PAGE_JUMP_BACK_BUTTON,
    IDC_PAGE_PREVIOUS_FIRST,
    IDC_PAGE_NEXT_LAST,
    IDC_SETTINGS_TAB = 8100,
    IDC_CFG_AUTO_REFRESH,
    IDC_CFG_MINIMIZE_TRAY,
    IDC_CFG_CLOSE_TRAY,
    IDC_CFG_STARTUP,
    IDC_CFG_PROXY,
    IDC_CFG_SOUND,
    IDC_CFG_WORLD_IMAGES,
    IDC_CFG_GROUP_IMAGES,
    IDC_CFG_ROOM_IMAGES,
    IDC_CFG_IMAGE_CACHE,
    IDC_CFG_IMAGE_LIMIT,
    IDC_CFG_UNFRIEND,
    IDC_CFG_BLOCK,
    IDC_CFG_COL_FRIEND_ADDED,
    IDC_CFG_COL_DATE_JOINED,
    IDC_CFG_COL_VRCPLUS,
    IDC_CFG_COL_FAVORITE,
    IDC_CFG_COL_FAVORITE_FOLDERS,
    IDC_CFG_COL_LAST_LOGIN,
    IDC_CFG_COL_DISCORD,
    IDC_CFG_CLEAR_ACTIVITY,
    IDC_CFG_PRINT_PREVIEWS,
    IDC_CFG_RESOURCE_PREVIEWS,
    IDC_CFG_FRIEND_IMAGES,
    IDC_CFG_LANGUAGE,
    IDC_RESOURCE_UPLOAD = 8200,
    IDC_CFG_TC_AUTO_SCAN = 8300, IDC_CFG_TC_INTERVAL, IDC_CFG_TC_PROXY_ENABLED,
    IDC_CFG_TC_PROXY_TYPE, IDC_CFG_TC_PROXY_HOST, IDC_CFG_TC_PROXY_PORT,
    IDC_CFG_TC_SHOW_VRCHAT_NAMES, IDC_CFG_TC_ID, IDC_CFG_TC_COPY_ID, IDC_CFG_TC_SAVE,
    IDC_CFG_TC_SOUND_PATH_BASE = 8400, IDC_CFG_TC_SOUND_BROWSE_BASE = 8410,
    IDC_CFG_TC_SOUND_PREVIEW_BASE = 8420, IDC_CFG_TC_MANUAL_ADD = 8430, IDC_SOUND_PREVIEW_BASE = 5400,
    IDC_CFG_BIRTHDAY_ENABLE = 8500, IDC_CFG_BIRTHDAY_SOUND_PATH, IDC_CFG_BIRTHDAY_SOUND_BROWSE, IDC_CFG_BIRTHDAY_SOUND_PREVIEW
};

enum MenuCommand {
    IDM_SHOW_UNFRIEND = 3001,
    IDM_SHOW_BLOCK,
    IDM_AUTO_REFRESH,
    IDM_NOTIFICATION_SOUND_SETTINGS,
    IDM_PROXY_SETTINGS = 3201,
    IDM_USER_PROFILE = 3101,
    IDM_USER_FRIEND_REQUEST,
    IDM_USER_REQUEST_INVITE,
    IDM_USER_SEND_INVITE,
    IDM_USER_BOOP,
    IDM_USER_UNFRIEND,
    IDM_USER_BLOCK,
    IDM_USER_COPY_ID = 3110,
    IDM_COLUMN_FRIEND_ADDED = 3301,
    IDM_COLUMN_DATE_JOINED,
    IDM_COLUMN_VRCPLUS,
    IDM_COLUMN_FAVORITE,
    IDM_COLUMN_FAVORITE_FOLDERS,
    IDM_COLUMN_LAST_LOGIN,
    IDM_COLUMN_DISCORD,
    IDM_MINIMIZE_TASKBAR = 3701,
    IDM_MINIMIZE_TRAY,
    IDM_CLOSE_EXIT,
    IDM_CLOSE_TRAY,
    IDM_RUN_AT_STARTUP,
    IDM_TRAY_RESTORE = 3710,
    IDM_TRAY_EXIT,
    IDM_SHOW_WORLD_IMAGES = 3801,
    IDM_SHOW_GROUP_IMAGES,
    IDM_SHOW_ROOM_IMAGES,
    IDM_USER_FAVORITES = 3810,
    IDM_IMAGE_CACHE_ENABLE = 3901,
    IDM_IMAGE_CACHE_500M,
    IDM_IMAGE_CACHE_1G,
    IDM_IMAGE_CACHE_2G,
    IDM_IMAGE_CACHE_5G,
    IDM_IMAGE_CACHE_10G,
    IDM_IMAGE_CACHE_UNLIMITED,
    IDM_ROOM_OPEN = 3920,
    IDM_ROOM_COPY,
    IDM_ROOM_WORLD,
    IDM_ROOM_FAVORITE,
    IDM_ROOM_INVITE_SELF,
    IDM_ROOM_LAUNCH,
    IDM_ROOM_COPY_WORLD_ID,
    IDM_ROOM_COPY_ROOM_ID,
    IDM_ROOM_INVITE_FRIEND_BASE = 4000,
    IDM_RESOURCE_COPY_URL = 4180,
    IDM_RESOURCE_SAVE_IMAGE,
    IDM_RESOURCE_OPEN_IMAGE,
    IDM_SHOW_PRINT_PREVIEWS = 3820,
    IDM_SHOW_RESOURCE_PREVIEWS,
    IDM_CLEAR_ACTIVITY = 3960,
    IDM_OPEN_SETTINGS = 3961,
    IDM_SHOW_FRIEND_IMAGES = 3962,
    IDM_FAVORITE_MOVE_BASE = 7960,
    IDM_FAVORITE_REMOVE = 7990,
    IDM_FAVORITE_SHARE = 7991,
    IDM_AVATAR_PUBLIC = 8000,
    IDM_AVATAR_PRIVATE = 8001,
    IDM_AVATAR_SHARE = 8002,
    IDM_AVATAR_DELETE = 8003
};
enum NotificationActionCode {
    IDM_NOTIFICATION_DETAILS = 3401,
    IDM_NOTIFICATION_ACCEPT,
    IDM_NOTIFICATION_REJECT,
    IDM_NOTIFICATION_HIDE,
    IDM_NOTIFICATION_SEE,
    IDM_NOTIFICATION_JOIN,
    IDM_NOTIFICATION_SEND_INVITE,
    IDM_NOTIFICATION_RESPONSE = 3408,
    IDM_NOTIFICATION_LEGACY_RESPONSE = 3409,
    IDM_NOTIFICATION_RESPONSE_BASE = 3500,
    IDM_NOTIFICATION_LEGACY_RESPONSE_BASE = 3600,
    IDM_NOTIFICATION_SENDER_PROFILE = 3410,
    IDM_NOTIFICATION_WORLD_DETAILS = 3411
};

enum class ViewKind { Overview, Friends, OnlineFriends, WebOnlineFriends, FavoriteFriends, FavoriteWorlds, FavoriteAvatars, Users, Worlds, Notifications, FriendLocations, Activity, UploadedAvatars, UploadedWorlds, PrintsStickers };
enum class ResultKind { Login, NeedTwoFactor, Overview, Rows, FavoriteGroups, Detail, Error, UserAction, NotificationAction, SessionExpired };
enum class TransferPhase { Idle, Preparing, Sending, Waiting, Receiving, Applying };

// Small self-contained JSON reader. Keeps the project dependency-free.
struct Json {
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json>;
    std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value{nullptr};

    const Json* get(const std::string& key) const {
        const auto* o = std::get_if<Object>(&value);
        if (!o) return nullptr;
        auto it = o->find(key);
        return it == o->end() ? nullptr : &it->second;
    }
    std::string str(const std::string& key, const std::string& fallback = "") const {
        const Json* v = get(key);
        if (!v) return fallback;
        if (auto p = std::get_if<std::string>(&v->value)) return *p;
        if (auto p = std::get_if<double>(&v->value)) return std::to_string(*p);
        if (auto p = std::get_if<bool>(&v->value)) return *p ? "true" : "false";
        return fallback;
    }
    bool has(const std::string& key) const { return get(key) != nullptr; }
    const Array* array() const { return std::get_if<Array>(&value); }
    const Object* object() const { return std::get_if<Object>(&value); }
    bool isNull() const { return std::holds_alternative<std::nullptr_t>(value); }
};

// Detail windows are opened from profile/list callbacks defined before showDetail.
void showDetail(const Json& item, ViewKind view);

void appendUtf8(std::string& out, uint32_t cp) {
    if (cp <= 0x7F) out.push_back(static_cast<char>(cp));
    else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

class JsonParser {
public:
    explicit JsonParser(const std::string& s) : s_(s) {}
    bool parse(Json& out, std::string& error) {
        try {
            skip(); out = parseValue(); skip();
            if (pos_ != s_.size()) throw std::runtime_error("Unexpected characters after JSON value");
            return true;
        } catch (const std::exception& e) { error = e.what(); return false; }
    }
private:
    const std::string& s_;
    size_t pos_ = 0;
    void skip() { while (pos_ < s_.size() && (s_[pos_] == ' ' || s_[pos_] == '\t' || s_[pos_] == '\r' || s_[pos_] == '\n')) ++pos_; }
    char take() { if (pos_ >= s_.size()) throw std::runtime_error("Unexpected end of JSON"); return s_[pos_++]; }
    bool eat(char c) { skip(); if (pos_ < s_.size() && s_[pos_] == c) { ++pos_; return true; } return false; }
    uint32_t hex4() {
        uint32_t n = 0;
        for (int i = 0; i < 4; ++i) {
            char c = take(); n <<= 4;
            if (c >= '0' && c <= '9') n |= c - '0';
            else if (c >= 'a' && c <= 'f') n |= c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') n |= c - 'A' + 10;
            else throw std::runtime_error("Invalid unicode escape");
        }
        return n;
    }
    std::string parseString() {
        if (take() != '"') throw std::runtime_error("Expected string");
        std::string out;
        while (pos_ < s_.size()) {
            char c = take();
            if (c == '"') return out;
            if (static_cast<unsigned char>(c) < 0x20) throw std::runtime_error("Control character in string");
            if (c != '\\') { out.push_back(c); continue; }
            char e = take();
            switch (e) {
            case '"': out.push_back('"'); break; case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break; case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break; case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break; case 't': out.push_back('\t'); break;
            case 'u': {
                uint32_t cp = hex4();
                if (cp >= 0xD800 && cp <= 0xDBFF && pos_ + 2 <= s_.size() && s_[pos_] == '\\' && s_[pos_ + 1] == 'u') {
                    pos_ += 2; uint32_t low = hex4();
                    if (low >= 0xDC00 && low <= 0xDFFF) cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                }
                appendUtf8(out, cp); break;
            }
            default: throw std::runtime_error("Invalid string escape");
            }
        }
        throw std::runtime_error("Unterminated string");
    }
    Json parseValue() {
        skip(); if (pos_ >= s_.size()) throw std::runtime_error("Missing JSON value");
        char c = s_[pos_]; Json j;
        if (c == '"') { j.value = parseString(); return j; }
        if (c == '{') {
            ++pos_; Json::Object o; skip();
            if (eat('}')) { j.value = std::move(o); return j; }
            for (;;) {
                skip(); if (pos_ >= s_.size() || s_[pos_] != '"') throw std::runtime_error("Expected object key");
                std::string key = parseString(); if (!eat(':')) throw std::runtime_error("Expected colon");
                o.emplace(std::move(key), parseValue());
                if (eat('}')) break; if (!eat(',')) throw std::runtime_error("Expected comma");
            }
            j.value = std::move(o); return j;
        }
        if (c == '[') {
            ++pos_; Json::Array a; skip();
            if (eat(']')) { j.value = std::move(a); return j; }
            for (;;) { a.push_back(parseValue()); if (eat(']')) break; if (!eat(',')) throw std::runtime_error("Expected comma in array"); }
            j.value = std::move(a); return j;
        }
        if (s_.compare(pos_, 4, "true") == 0) { pos_ += 4; j.value = true; return j; }
        if (s_.compare(pos_, 5, "false") == 0) { pos_ += 5; j.value = false; return j; }
        if (s_.compare(pos_, 4, "null") == 0) { pos_ += 4; j.value = nullptr; return j; }
        size_t begin = pos_;
        if (c == '-') ++pos_;
        while (pos_ < s_.size() && (std::isdigit(static_cast<unsigned char>(s_[pos_])) || s_[pos_] == '.' || s_[pos_] == 'e' || s_[pos_] == 'E' || s_[pos_] == '+' || s_[pos_] == '-')) ++pos_;
        if (begin == pos_) throw std::runtime_error("Invalid JSON value");
        try { j.value = std::stod(s_.substr(begin, pos_ - begin)); } catch (...) { throw std::runtime_error("Invalid JSON number"); }
        return j;
    }
};

std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return L"";
    std::wstring w(n, L'\0'); MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n); return w;
}
std::string wideToUtf8(const std::wstring& s) {
    if (s.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return "";
    std::string out(n, '\0'); WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], n, nullptr, nullptr); return out;
}
std::wstring jsonText(const Json& j, const std::string& key, const std::wstring& fallback = L"") {
    auto v = j.str(key); return v.empty() ? fallback : utf8ToWide(v);
}
std::string jsonEscape(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        switch (c) { case '"': o += "\\\""; break; case '\\': o += "\\\\"; break; case '\n': o += "\\n"; break; case '\r': o += "\\r"; break; case '\t': o += "\\t"; break; default: if (c < 0x20) o += ' '; else o += static_cast<char>(c); }
    }
    o += '"'; return o;
}
std::string urlEncode(const std::string& s) {
    static const char* hex = "0123456789ABCDEF"; std::string out;
    for (unsigned char c : s) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') out.push_back(static_cast<char>(c));
        else { out.push_back('%'); out.push_back(hex[c >> 4]); out.push_back(hex[c & 15]); }
    }
    return out;
}
std::string base64(const std::string& in) {
    static const char* table = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out; unsigned val = 0; int valb = -6;
    for (unsigned char c : in) { val = (val << 8) + c; valb += 8; while (valb >= 0) { out.push_back(table[(val >> valb) & 0x3F]); valb -= 6; } }
    if (valb > -6) out.push_back(table[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('='); return out;
}

std::string serializeJson(const Json& value) {
    if (std::holds_alternative<std::nullptr_t>(value.value)) return "null";
    if (const auto* b = std::get_if<bool>(&value.value)) return *b ? "true" : "false";
    if (const auto* n = std::get_if<double>(&value.value)) {
        std::ostringstream out; out << std::setprecision(17) << *n; return out.str();
    }
    if (const auto* text = std::get_if<std::string>(&value.value)) return jsonEscape(*text);
    if (const auto* array = std::get_if<Json::Array>(&value.value)) {
        std::string out = "[";
        for (size_t i = 0; i < array->size(); ++i) { if (i) out += ','; out += serializeJson((*array)[i]); }
        out += ']'; return out;
    }
    const auto* object = std::get_if<Json::Object>(&value.value);
    if (!object) return "null";
    std::string out = "{"; bool first = true;
    for (const auto& item : *object) {
        if (!first) out += ','; first = false;
        out += jsonEscape(item.first); out += ':'; out += serializeJson(item.second);
    }
    out += '}'; return out;
}
Json jsonString(const std::string& value) { Json j; j.value = value; return j; }
Json jsonNumber(int value) { Json j; j.value = static_cast<double>(value); return j; }
Json jsonDouble(double value) { Json j; j.value = value; return j; }
Json jsonBool(bool value) { Json j; j.value = value; return j; }

enum class HttpProxyMode { Direct = 0, System = 1, Manual = 2 };
struct HttpProxySettings {
    HttpProxyMode mode = HttpProxyMode::System;
    std::wstring server;
    std::wstring bypass;
    std::wstring username;
};
std::mutex gHttpProxyMutex;
HttpProxySettings gHttpProxySettings;

HttpProxySettings httpProxySettingsSnapshot() {
    std::lock_guard<std::mutex> guard(gHttpProxyMutex);
    return gHttpProxySettings;
}

HINTERNET openConfiguredHttpSession(const wchar_t* userAgent, DWORD& errorCode) {
    errorCode = ERROR_SUCCESS;
    const HttpProxySettings settings = httpProxySettingsSnapshot();
    DWORD accessType = WINHTTP_ACCESS_TYPE_DEFAULT_PROXY;
    LPCWSTR proxyServer = WINHTTP_NO_PROXY_NAME;
    LPCWSTR proxyBypass = WINHTTP_NO_PROXY_BYPASS;
    if (settings.mode == HttpProxyMode::Direct) {
        accessType = WINHTTP_ACCESS_TYPE_NO_PROXY;
    } else if (settings.mode == HttpProxyMode::Manual) {
        if (settings.server.empty()) { errorCode = ERROR_INVALID_PARAMETER; return nullptr; }
        accessType = WINHTTP_ACCESS_TYPE_NAMED_PROXY;
        proxyServer = settings.server.c_str();
        proxyBypass = settings.bypass.empty() ? WINHTTP_NO_PROXY_BYPASS : settings.bypass.c_str();
    }
    HINTERNET session = WinHttpOpen(userAgent, accessType, proxyServer, proxyBypass, 0);
    if (!session) errorCode = GetLastError();
    return session;
}

bool readStoredProxyPassword(std::wstring& password) {
    password.clear();
    PCREDENTIALW credential = nullptr;
    if (!CredReadW(L"VRCClassic/ProxyAuth", CRED_TYPE_GENERIC, 0, &credential) || !credential) return false;
    bool ok = false;
    if (credential->CredentialBlob && credential->CredentialBlobSize > 0 &&
        credential->CredentialBlobSize % sizeof(wchar_t) == 0) {
        const wchar_t* chars = reinterpret_cast<const wchar_t*>(credential->CredentialBlob);
        password.assign(chars, credential->CredentialBlobSize / sizeof(wchar_t));
        while (!password.empty() && password.back() == L'\0') password.pop_back();
        ok = !password.empty();
    }
    CredFree(credential);
    return ok;
}

bool writeStoredProxyPassword(const std::wstring& password) {
    if (password.empty() || password.size() * sizeof(wchar_t) > CRED_MAX_CREDENTIAL_BLOB_SIZE) return false;
    CREDENTIALW credential{};
    credential.Type = CRED_TYPE_GENERIC;
    credential.TargetName = const_cast<LPWSTR>(L"VRCClassic/ProxyAuth");
    credential.Comment = const_cast<LPWSTR>(L"VRC Classic HTTP proxy authentication");
    credential.CredentialBlobSize = static_cast<DWORD>(password.size() * sizeof(wchar_t));
    credential.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(password.data()));
    credential.Persist = CRED_PERSIST_LOCAL_MACHINE;
    credential.UserName = const_cast<LPWSTR>(L"VRCClassic Proxy");
    return CredWriteW(&credential, 0) == TRUE;
}
void deleteStoredProxyPassword() {
    CredDeleteW(L"VRCClassic/ProxyAuth", CRED_TYPE_GENERIC, 0);
}

DWORD chooseProxyAuthScheme(DWORD supported) {
    if (supported & WINHTTP_AUTH_SCHEME_NEGOTIATE) return WINHTTP_AUTH_SCHEME_NEGOTIATE;
    if (supported & WINHTTP_AUTH_SCHEME_NTLM) return WINHTTP_AUTH_SCHEME_NTLM;
    if (supported & WINHTTP_AUTH_SCHEME_DIGEST) return WINHTTP_AUTH_SCHEME_DIGEST;
    if (supported & WINHTTP_AUTH_SCHEME_BASIC) return WINHTTP_AUTH_SCHEME_BASIC;
    return 0;
}

// Sends one request and handles standard 407 proxy challenges. Credentials are
// read from Windows Credential Manager; no proxy password is written to INI.
bool sendHttpRequestWithProxyAuth(HINTERNET request, const void* data, DWORD dataLength,
                                  DWORD& statusCode, DWORD& errorCode) {
    statusCode = 0;
    errorCode = ERROR_SUCCESS;
    const HttpProxySettings settings = httpProxySettingsSnapshot();
    std::wstring password;
    const bool haveCredentials = !settings.username.empty() && readStoredProxyPassword(password);
    DWORD authScheme = 0;
    bool completed = false;
    for (int attempt = 0; attempt < 5 && !completed; ++attempt) {
        if (authScheme && haveCredentials) {
            if (!WinHttpSetCredentials(request, WINHTTP_AUTH_TARGET_PROXY, authScheme,
                                       settings.username.c_str(), password.c_str(), nullptr)) {
                errorCode = GetLastError();
                break;
            }
        }
        BOOL sent = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
            dataLength ? const_cast<void*>(data) : WINHTTP_NO_REQUEST_DATA,
            dataLength, dataLength, 0);
        if (!sent) {
            errorCode = GetLastError();
            if (errorCode == ERROR_WINHTTP_RESEND_REQUEST) continue;
            break;
        }
        if (!WinHttpReceiveResponse(request, nullptr)) {
            errorCode = GetLastError();
            if (errorCode == ERROR_WINHTTP_RESEND_REQUEST) continue;
            break;
        }
        DWORD size = sizeof(statusCode);
        if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &size, WINHTTP_NO_HEADER_INDEX)) {
            errorCode = GetLastError();
            break;
        }
        if (statusCode != 407 || !haveCredentials) {
            completed = true;
            break;
        }
        DWORD supported = 0, firstScheme = 0, target = 0;
        if (!WinHttpQueryAuthSchemes(request, &supported, &firstScheme, &target) ||
            target != WINHTTP_AUTH_TARGET_PROXY) {
            completed = true; // Leave the 407 status for the caller to report.
            break;
        }
        authScheme = chooseProxyAuthScheme(supported);
        if (!authScheme) {
            completed = true;
            break;
        }
    }
    if (!completed && errorCode == ERROR_SUCCESS) errorCode = ERROR_WINHTTP_LOGIN_FAILURE;
    if (!password.empty()) SecureZeroMemory(&password[0], password.size() * sizeof(wchar_t));
    return completed;
}

std::atomic<bool> gApiNetworkConnected{false};
std::atomic<DWORD> gApiNetworkLatencyMs{0xFFFFFFFFu};
// The indicator describes a recent, fully-read API response, not merely a
// successful TCP/TLS handshake. A stale success must not survive a link drop.
std::atomic<DWORD> gApiNetworkLastSuccessTick{0};

struct HttpResult { DWORD status = 0; std::string body; };
class VrchatApi {
public:
    HttpResult request(const std::wstring& method, const std::wstring& endpoint, const std::string& body = "", const std::wstring& basicAuth = L"") {
        std::lock_guard<std::mutex> guard(lock_);
        const DWORD requestStarted = GetTickCount();
        const std::wstring userAgent = makeUserAgent();
        DWORD sessionError = ERROR_SUCCESS;
        HINTERNET session = openConfiguredHttpSession(userAgent.c_str(), sessionError);
        if (!session) { gApiNetworkConnected.store(false); gApiNetworkLastSuccessTick.store(0); gApiNetworkLatencyMs.store(0xFFFFFFFFu); throw std::runtime_error("WinHttpOpen failed (Win32 " + std::to_string(sessionError) + ")"); }
        DWORD timeout = 15000;
        WinHttpSetTimeouts(session, timeout, timeout, timeout, timeout);
#ifdef WINHTTP_OPTION_SECURE_PROTOCOLS
        DWORD tls = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
        WinHttpSetOption(session, WINHTTP_OPTION_SECURE_PROTOCOLS, &tls, sizeof(tls));
#endif
        HINTERNET connect = WinHttpConnect(session, kApiHost, INTERNET_DEFAULT_HTTPS_PORT, 0);
        if (!connect) { gApiNetworkConnected.store(false); gApiNetworkLastSuccessTick.store(0); gApiNetworkLatencyMs.store(0xFFFFFFFFu); WinHttpCloseHandle(session); throw std::runtime_error("Could not connect to api.vrchat.cloud"); }
        std::wstring path = kApiPrefix + endpoint;
        HINTERNET req = WinHttpOpenRequest(connect, method.c_str(), path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
        if (!req) { gApiNetworkConnected.store(false); gApiNetworkLastSuccessTick.store(0); gApiNetworkLatencyMs.store(0xFFFFFFFFu); WinHttpCloseHandle(connect); WinHttpCloseHandle(session); throw std::runtime_error("WinHttpOpenRequest failed"); }
        std::wstring headers = L"Accept: application/json\r\n";
        if (!cookie_.empty()) headers += L"Cookie: " + cookie_ + L"\r\n";
        if (!basicAuth.empty()) headers += L"Authorization: Basic " + basicAuth + L"\r\n";
        if (method != L"GET") headers += L"Content-Type: application/json; charset=utf-8\r\n";
        BOOL ok = WinHttpAddRequestHeaders(req, headers.c_str(), static_cast<DWORD>(headers.size()), WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
        if (!ok) { gApiNetworkConnected.store(false); gApiNetworkLastSuccessTick.store(0); gApiNetworkLatencyMs.store(0xFFFFFFFFu); WinHttpCloseHandle(req); WinHttpCloseHandle(connect); WinHttpCloseHandle(session); throw std::runtime_error("Could not set HTTP headers"); }
        const void* data = body.empty() ? WINHTTP_NO_REQUEST_DATA : body.data();
        DWORD dataLen = static_cast<DWORD>(body.size());
        DWORD requestError = ERROR_SUCCESS;
        HttpResult result;
        ok = sendHttpRequestWithProxyAuth(req, data, dataLen, result.status, requestError) ? TRUE : FALSE;
        if (!ok) {
            gApiNetworkConnected.store(false); gApiNetworkLastSuccessTick.store(0); gApiNetworkLatencyMs.store(0xFFFFFFFFu);
            WinHttpCloseHandle(req); WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
            throw std::runtime_error("HTTP request failed (Win32 " + std::to_string(requestError) + ")");
        }
        saveCookies(req);
        bool responseReadOk = true;
        DWORD responseReadError = ERROR_SUCCESS;
        for (;;) {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(req, &available)) {
                responseReadOk = false; responseReadError = GetLastError(); break;
            }
            if (available == 0) break; // A zero-byte read is the normal end of the response.
            std::string chunk(available, '\0'); DWORD read = 0;
            if (!WinHttpReadData(req, &chunk[0], available, &read)) {
                responseReadOk = false; responseReadError = GetLastError(); break;
            }
            if (read == 0) break;
            chunk.resize(read); result.body += chunk;
        }
        WinHttpCloseHandle(req); WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
        if (!responseReadOk) {
            gApiNetworkConnected.store(false);
            gApiNetworkLastSuccessTick.store(0);
            gApiNetworkLatencyMs.store(0xFFFFFFFFu);
            throw std::runtime_error("HTTP response read failed (Win32 " + std::to_string(responseReadError) + ")");
        }
        // HTTP 4xx/5xx still prove the API server answered. The signal means
        // transport reachability, not authentication or application success.
        gApiNetworkConnected.store(true);
        gApiNetworkLastSuccessTick.store(GetTickCount());
        gApiNetworkLatencyMs.store(GetTickCount() - requestStarted);
        return result;
    }
    Json get(const std::wstring& endpoint) { return parseResponse(request(L"GET", endpoint)); }
    Json post(const std::wstring& endpoint, const std::string& body = "{}") { return parseResponse(request(L"POST", endpoint, body)); }
    Json del(const std::wstring& endpoint) { return parseResponse(request(L"DELETE", endpoint)); }
    void command(const std::wstring& method, const std::wstring& endpoint, const std::string& body = "") {
        const HttpResult result = request(method, endpoint, body);
        if (result.status < 200 || result.status >= 300) {
            std::string message = "VRChat API returned HTTP " + std::to_string(result.status);
            if (!result.body.empty()) message += ": " + result.body.substr(0, 240);
            throw std::runtime_error(message);
        }
    }

    Json login(const std::wstring& username, const std::wstring& password) {
        const std::string u = urlEncode(wideToUtf8(username));
        const std::string p = urlEncode(wideToUtf8(password));
        const std::wstring auth = utf8ToWide(base64(u + ":" + p));
        return parseResponse(request(L"GET", L"auth/user", "", auth));
    }
    Json verify2fa(bool email, const std::wstring& code) {
        std::string payload = "{\"code\":" + jsonEscape(wideToUtf8(code)) + "}";
        return post(email ? L"auth/twofactorauth/emailotp/verify" : L"auth/twofactorauth/totp/verify", payload);
    }
    void clearCookies() { std::lock_guard<std::mutex> guard(lock_); cookie_.clear(); }
    std::wstring cookieString() { std::lock_guard<std::mutex> guard(lock_); return cookie_; }
    void setCookieString(const std::wstring& value) { std::lock_guard<std::mutex> guard(lock_); cookie_ = value; }
private:
    std::mutex lock_;
    std::wstring cookie_;
    void saveCookies(HINTERNET req) {
        DWORD bytes = 0;
        WinHttpQueryHeaders(req, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, nullptr, &bytes, WINHTTP_NO_HEADER_INDEX);
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || bytes == 0) return;
        std::wstring raw(bytes / sizeof(wchar_t), L'\0');
        if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_RAW_HEADERS_CRLF, WINHTTP_HEADER_NAME_BY_INDEX, &raw[0], &bytes, WINHTTP_NO_HEADER_INDEX)) return;
        raw.resize(wcslen(raw.c_str()));
        size_t at = 0;
        while (at < raw.size()) {
            size_t end = raw.find(L"\r\n", at); if (end == std::wstring::npos) end = raw.size();
            std::wstring line = raw.substr(at, end - at); at = end + 2;
            const std::wstring prefix = L"Set-Cookie:";
            if (_wcsnicmp(line.c_str(), prefix.c_str(), prefix.size()) == 0) {
                std::wstring v = line.substr(prefix.size());
                while (!v.empty() && iswspace(v.front())) v.erase(v.begin());
                size_t semi = v.find(L';'); if (semi != std::wstring::npos) v.resize(semi);
                const size_t eq = v.find(L'=');
                if (eq != std::wstring::npos && eq > 0) {
                    const std::wstring cookieName = v.substr(0, eq);
                    std::wstring rebuilt;
                    size_t pos = 0;
                    while (pos < cookie_.size()) {
                        size_t end = cookie_.find(L';', pos);
                        if (end == std::wstring::npos) end = cookie_.size();
                        std::wstring existing = cookie_.substr(pos, end - pos);
                        while (!existing.empty() && iswspace(existing.front())) existing.erase(existing.begin());
                        const size_t existingEq = existing.find(L'=');
                        const std::wstring existingName = existingEq == std::wstring::npos ? L"" : existing.substr(0, existingEq);
                        if (!existing.empty() && _wcsicmp(existingName.c_str(), cookieName.c_str()) != 0) {
                            if (!rebuilt.empty()) rebuilt += L"; ";
                            rebuilt += existing;
                        }
                        pos = end + 1;
                    }
                    if (!rebuilt.empty()) rebuilt += L"; ";
                    rebuilt += v;
                    cookie_.swap(rebuilt);
                }
            }
        }
    }
    Json parseResponse(const HttpResult& r) {
        Json j; std::string error;
        if (!r.body.empty() && JsonParser(r.body).parse(j, error)) {
            if (r.status >= 200 && r.status < 300) return j;
            std::string message = "VRChat API returned HTTP " + std::to_string(r.status);
            if (j.has("error")) {
                const Json* e = j.get("error");
                if (e) { auto m = e->str("message"); if (!m.empty()) message += ": " + m; }
            }
            throw std::runtime_error(message);
        }
        if (r.status >= 200 && r.status < 300) throw std::runtime_error("Invalid JSON response from VRChat API");
        throw std::runtime_error("VRChat API returned HTTP " + std::to_string(r.status) + (r.body.empty() ? "" : ": " + r.body.substr(0, 180)));
    }
};

struct UiResult {
    ResultKind kind;
    Json json;
    std::wstring message;
    bool emailOtp = false;
    bool restoredSession = false;
    bool hasNextPage = false;
    int pageIndex = 0;
    int pageSize = 50;
    int totalPages = -1;
    int totalRecords = -1;
    std::string cacheKey;
    unsigned long long generation = 0;
    bool background = false;
    int actionCode = 0;
    std::string actionTargetId;
    HWND closeWindowOnSuccess = nullptr;
    std::vector<Json> newNotifications;
};

struct FavoriteFolder {
    ViewKind view = ViewKind::FavoriteFriends;
    std::string type;
    std::string name;
    std::wstring displayName;
    int count = 0;
};

struct CacheTask {
    ViewKind view = ViewKind::Overview;
    std::string query;
    int pageIndex = 0;
    int pageSize = 50;
    std::string favoriteGroupName;
    bool detail = false;
    std::string detailId;
};

enum NotificationSoundCategory {
    NS_FRIEND_REQUEST = 0,
    NS_INVITE,
    NS_INVITE_RESPONSE,
    NS_REQUEST_INVITE,
    NS_REQUEST_INVITE_RESPONSE,
    NS_BOOP,
    NS_OTHER,
    NS_COUNT
};

struct NotificationPopup {
    std::wstring title;
    std::wstring body;
    int soundCategory = NS_OTHER;
    bool birthday = false;
};

struct FriendBirthday {
    std::string userId;
    std::wstring displayName;
    int month = 1;
    int day = 1;
    int birthYear = 0;
    std::wstring note;
    int lastRemindedYear = 0;
};

struct BirthdayFriendContact { std::string userId; std::wstring displayName; };
struct BirthdayFriendLoadResult { std::string accountId; std::vector<BirthdayFriendContact> contacts; std::wstring error; };
struct BirthdayEditorState { bool done = false; bool saved = false; int editIndex = -1; int defaultMonth = 0; int defaultDay = 0; HWND window = nullptr; };

int gUiLanguage = 0; // 0=Traditional Chinese, 1=Japanese, 2=Korean, 3=English
int gLanguageMode = 0; // 0=Windows system, 1=zh-TW, 2=ja, 3=ko, 4=en
HIMAGELIST gCompactListImageList = nullptr;
HWND gMain = nullptr, gTree = nullptr, gList = nullptr, gUser = nullptr, gPass = nullptr, gLogin = nullptr;
HHOOK gThemeCbtHook = nullptr;
HWND gTcPage = nullptr;
bool gTcPageActive = false;
HWND gCalendarPage = nullptr;
bool gCalendarPageActive = false;
HICON gBirthdayCakeIcon = nullptr;
SYSTEMTIME gCalendarMonth{};
SYSTEMTIME gCalendarSelectedDate{};
int gCalendarSelectedBirthday = -1;
std::wstring gCalendarFriendLoadStatus;
std::vector<FriendBirthday> gFriendBirthdays;
std::vector<BirthdayFriendContact> gBirthdayFriendContacts;
std::string gBirthdayAccountId;
bool gBirthdayContactsLoaded = false;
std::atomic<bool> gBirthdayFriendLoadInFlight{false};
bool gBirthdayReminderEnabled = true;
std::wstring gBirthdayReminderSoundPath;
std::string gTcPageAccountId;
HTREEITEM gOverviewTreeItem = nullptr;
HWND gAccount = nullptr, gSearch = nullptr, gSearchButton = nullptr, gSearchClear = nullptr, gRefresh = nullptr, gStatus = nullptr;
HWND gSignalIndicator = nullptr;
HWND gResourceUploadButton = nullptr;
HWND gOverviewBannerControl = nullptr;
std::unique_ptr<Gdiplus::Bitmap> gOverviewBannerBitmap;
std::string gOverviewBannerUrl;
bool gOverviewBannerPending = false;
std::wstring gOverviewBannerError;
HWND gRememberAccount = nullptr, gRememberPassword = nullptr;
HWND gOtpLabel = nullptr, gOtpCode = nullptr, gOtpVerify = nullptr, gOtpCancel = nullptr;
HWND gSortLabel = nullptr, gSort = nullptr, gMoveUp = nullptr, gMoveDown = nullptr;
HWND gPageSizeCombo = nullptr, gPagePrevious = nullptr, gPageNext = nullptr, gPageLabel = nullptr, gPageSizeLabel = nullptr;
HWND gPageJumpEdit = nullptr, gPageJumpButton = nullptr, gPageJumpBackButton = nullptr;
int gJumpReturnPage = -1;
bool gPendingPageJump = false;
int gPendingJumpReturnPage = -1;
HWND gTransferPanel = nullptr;
HFONT gFont = nullptr;
std::wstring gUiFontFace = L"MS Shell Dlg";
HICON gComputerIcon = nullptr, gServerIcon = nullptr;
HICON gAppIconLarge = nullptr, gAppIconSmall = nullptr;
HICON gAppIconValentineLarge = nullptr, gAppIconValentineSmall = nullptr;
HICON gAppIconLegacyLarge = nullptr, gAppIconLegacySmall = nullptr;
int gAppIconStyle = 1; // 0 = icon used in 0.5.56, 1 = current red-heart icon
unsigned gTransferFrame = 0;
TransferPhase gTransferPhase = TransferPhase::Idle;
DWORD gTransferPhaseTick = 0;
bool gTransferResultReady = false;
bool gTransferLongLocalWait = false;
bool gTransferOneWayRequest = false;
bool gFriendDragActive = false;
int gFriendDragSource = -1;
int gFriendDragTarget = -1;
std::string gFriendDragSourceId;
HIMAGELIST gFriendDragImage = nullptr;
UiResult* gPendingUiResult = nullptr;
bool gChangingAccountUi = false;
std::wstring gLoadedCredentialAccount;
std::wstring gPendingLoginUser, gPendingLoginPassword;
std::vector<std::wstring> gSavedAccounts;
VrchatApi gApi;

namespace {
void copyHostWideOutput(const std::wstring& value, wchar_t* output, unsigned int capacity) {
    if (!output || capacity == 0) return;
    if (value.size() + 1 > capacity) { output[0] = L'\0'; return; }
    memcpy(output, value.c_str(), (value.size() + 1) * sizeof(wchar_t));
}

void copyHostError(const std::wstring& value, wchar_t* output, unsigned int capacity) {
    if (!output || capacity == 0) return;
    const size_t count = (std::min)(value.size(), static_cast<size_t>(capacity - 1));
    if (count) memcpy(output, value.data(), count * sizeof(wchar_t));
    output[count] = L'\0';
}

std::wstring extractBioText(const Json& object, bool& found, unsigned int depth = 0) {
    if (depth > 10) return L"";
    if (const Json* value = object.get("bio")) {
        if (const auto* text = std::get_if<std::string>(&value->value)) {
            found = true;
            const std::wstring decoded = utf8ToWide(*text);
            if (!decoded.empty()) return decoded;
        }
    }

    // API responses vary between the friends feed, User, and Profile shapes.
    // Search common wrappers first, then all other descendants. Empty Bio
    // placeholders do not prevent a later nested non-empty Bio from winning.
    const char* priority[] = {"profile", "userProfile", "user", "data", "result", "friends", "results", "users"};
    std::set<std::string> visited;
    for (const char* key : priority) {
        const Json* nested = object.get(key);
        if (!nested) continue;
        visited.insert(key);
        bool nestedFound = false;
        const std::wstring candidate = extractBioText(*nested, nestedFound, depth + 1);
        if (nestedFound) found = true;
        if (!candidate.empty()) return candidate;
    }
    if (const auto* values = object.object()) {
        for (const auto& item : *values) {
            if (visited.count(item.first) || item.first == "bio") continue;
            bool nestedFound = false;
            const std::wstring candidate = extractBioText(item.second, nestedFound, depth + 1);
            if (nestedFound) found = true;
            if (!candidate.empty()) return candidate;
        }
    } else if (const auto* values = object.array()) {
        for (const Json& item : *values) {
            bool nestedFound = false;
            const std::wstring candidate = extractBioText(item, nestedFound, depth + 1);
            if (nestedFound) found = true;
            if (!candidate.empty()) return candidate;
        }
    }
    return L"";
}

const Json::Array* findFriendRows(const Json& value, unsigned int depth = 0) {
    if (const Json::Array* rows = value.array()) return rows;
    if (depth >= 8) return nullptr;
    const char* priority[] = {"friends", "results", "data", "users", "result", "items"};
    std::set<std::string> visited;
    const Json::Array* emptyCandidate = nullptr;
    for (const char* key : priority) {
        const Json* nested = value.get(key);
        if (!nested) continue;
        visited.insert(key);
        if (const Json::Array* rows = findFriendRows(*nested, depth + 1)) {
            if (!rows->empty()) return rows;
            if (!emptyCandidate) emptyCandidate = rows;
        }
    }
    if (const auto* object = value.object()) {
        for (const auto& item : *object) {
            if (visited.count(item.first)) continue;
            if (const Json::Array* rows = findFriendRows(item.second, depth + 1)) {
                if (!rows->empty()) return rows;
                if (!emptyCandidate) emptyCandidate = rows;
            }
        }
    }
    return emptyCandidate;
}

std::string extractFriendUserId(const Json& value, unsigned int depth = 0) {
    if (depth > 8) return {};
    // V2 friend responses may wrap the User object in a relationship/result
    // object whose own `id` is NOT a VRChat user ID. Only accept usr_* IDs at
    // this level; otherwise continue searching nested user/profile objects.
    std::string id = value.str("id");
    if (id.rfind("usr_", 0) != 0 || id.size() != 40) {
        id = value.str("userId");
        if (id.rfind("usr_", 0) != 0 || id.size() != 40) id.clear();
    }
    if (!id.empty()) return id;

    // Some API wrappers place the user object under `friend`, `user`, or
    // `content`; search the known wrappers first, then other nested values.
    const char* priority[] = {"friend", "user", "profile", "userProfile", "data", "result", "content"};
    std::set<std::string> visited;
    for (const char* key : priority) {
        if (const Json* nested = value.get(key)) {
            visited.insert(key);
            id = extractFriendUserId(*nested, depth + 1);
            if (!id.empty()) return id;
        }
    }
    if (const auto* object = value.object()) {
        for (const auto& item : *object) {
            if (visited.count(item.first) || item.first == "id" || item.first == "userId") continue;
            id = extractFriendUserId(item.second, depth + 1);
            if (!id.empty()) return id;
        }
    } else if (const auto* array = value.array()) {
        for (const Json& item : *array) {
            id = extractFriendUserId(item, depth + 1);
            if (!id.empty()) return id;
        }
    }
    return {};
}

std::wstring extractFriendDisplayName(const Json& value, unsigned int depth = 0) {
    if (depth > 8) return L"";
    std::wstring name = jsonText(value, "displayName", L"");
    if (name.empty()) name = jsonText(value, "username", L"");
    if (!name.empty()) return name;

    const char* priority[] = {"friend", "user", "profile", "userProfile", "data", "result", "content"};
    std::set<std::string> visited;
    for (const char* key : priority) {
        if (const Json* nested = value.get(key)) {
            visited.insert(key);
            name = extractFriendDisplayName(*nested, depth + 1);
            if (!name.empty()) return name;
        }
    }
    if (const auto* object = value.object()) {
        for (const auto& item : *object) {
            if (visited.count(item.first) || item.first == "displayName" || item.first == "username") continue;
            name = extractFriendDisplayName(item.second, depth + 1);
            if (!name.empty()) return name;
        }
    } else if (const auto* array = value.array()) {
        for (const Json& item : *array) {
            name = extractFriendDisplayName(item, depth + 1);
            if (!name.empty()) return name;
        }
    }
    return L"";
}

bool isSafeVrchatUserId(const std::wstring& accountId) {
    if (accountId.size() != 40 || accountId.compare(0, 4, L"usr_") != 0) return false;
    for (size_t i = 4; i < accountId.size(); ++i) {
        const wchar_t c = accountId[i];
        if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') ||
              (c >= L'A' && c <= L'F') || c == L'-')) return false;
    }
    return true;
}

// VRChat's profile API has had periods where GET responses lag behind a
// successful Bio update. Keep a tiny per-account write guard (TC ID only,
// never the Bio text) so a stale GET cannot cause the same marker to be
// appended repeatedly after a restart or a second queued command.
std::mutex gTcBioWriteGuardMutex;

std::wstring tcBioWriteGuardIniPath(const std::wstring& accountId) {
    if (!isSafeVrchatUserId(accountId)) return L"";
    std::wstring accountDir;
    if (!VrcClassicGetWritableTcAccountDirectory(accountId, accountDir, nullptr)) return L"";
    return accountDir + L"\\profile-link.ini";
}

std::wstring readGuardedBioMarkerId(const std::wstring& accountId, bool* pending = nullptr) {
    if (pending) *pending = false;
    const std::wstring path = tcBioWriteGuardIniPath(accountId);
    if (path.empty()) return L"";
    wchar_t id[80]{};
    GetPrivateProfileStringW(L"WriteGuard", L"ConfirmedMarkerId", L"", id,
        static_cast<DWORD>(std::size(id)), path.c_str());
    if (wcslen(id) != 76) {
        id[0] = L'\0';
        GetPrivateProfileStringW(L"WriteGuard", L"PendingMarkerId", L"", id,
            static_cast<DWORD>(std::size(id)), path.c_str());
        if (wcslen(id) == 76 && pending) *pending = true;
    }
    // Migrate protection written by 0.5.46 and earlier from Roaming AppData.
    if (wcslen(id) != 76) {
        wchar_t roaming[MAX_PATH]{};
        if (SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, roaming) == S_OK && roaming[0]) {
            const std::wstring legacy = std::wstring(roaming) + L"\\VRCClassic\\TC\\" + accountId + L"\\profile-link.ini";
            GetPrivateProfileStringW(L"WriteGuard", L"ConfirmedMarkerId", L"", id,
                static_cast<DWORD>(std::size(id)), legacy.c_str());
            if (wcslen(id) != 76) {
                id[0] = L'\0';
                GetPrivateProfileStringW(L"WriteGuard", L"PendingMarkerId", L"", id,
                    static_cast<DWORD>(std::size(id)), legacy.c_str());
                if (wcslen(id) == 76 && pending) *pending = true;
            }
            if (wcslen(id) == 76) {
                const wchar_t* key = (pending && *pending) ? L"PendingMarkerId" : L"ConfirmedMarkerId";
                WritePrivateProfileStringW(L"WriteGuard", key, id, path.c_str());
                WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
            }
        }
    }
    if (wcslen(id) != 76) return L"";
    for (wchar_t& c : id) {
        if (c >= L'A' && c <= L'F') c = static_cast<wchar_t>(c - L'A' + L'a');
        if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f'))) return L"";
    }
    return id;
}

bool writeBioMarkerGuardValue(const std::wstring& accountId, const wchar_t* key, const std::wstring& markerId) {
    const std::wstring path = tcBioWriteGuardIniPath(accountId);
    if (path.empty() || !key || markerId.size() != 76) return false;
    const BOOL ok = WritePrivateProfileStringW(L"WriteGuard", key, markerId.c_str(), path.c_str());
    if (!ok) return false;
    // Force the Win32 profile cache to disk, then read back the same key. A
    // failed or redirected write must never be mistaken for duplicate safety.
    if (!WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str())) return false;
    wchar_t verify[80]{};
    GetPrivateProfileStringW(L"WriteGuard", key, L"", verify,
        static_cast<DWORD>(std::size(verify)), path.c_str());
    std::wstring actual(verify);
    std::wstring expected = markerId;
    std::transform(actual.begin(), actual.end(), actual.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    std::transform(expected.begin(), expected.end(), expected.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    return actual == expected;
}

bool writeConfirmedBioMarkerId(const std::wstring& accountId, const std::wstring& markerId) {
    return writeBioMarkerGuardValue(accountId, L"ConfirmedMarkerId", markerId);
}

void clearPendingBioMarkerId(const std::wstring& accountId) {
    const std::wstring path = tcBioWriteGuardIniPath(accountId);
    if (!path.empty()) {
        WritePrivateProfileStringW(L"WriteGuard", L"PendingMarkerId", nullptr, path.c_str());
        WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
        wchar_t verify[80]{};
        GetPrivateProfileStringW(L"WriteGuard", L"PendingMarkerId", L"", verify,
            static_cast<DWORD>(std::size(verify)), path.c_str());
        // If removal failed, the pending marker is intentionally left in place;
        // it is safer to block another write than to risk duplicating the Bio.
    }
}

bool findTcAddressInBio(const std::wstring& bio, std::wstring& addressOut);

std::wstring readFreshSelfBio(const std::wstring& accountId,
    bool* anyEndpointHasMarker = nullptr, std::wstring* endpointMarkerId = nullptr) {
    if (anyEndpointHasMarker) *anyEndpointHasMarker = false;
    if (endpointMarkerId) endpointMarkerId->clear();
    if (!isSafeVrchatUserId(accountId)) throw std::runtime_error("TC 頁面的 VRChat 帳戶 ID 格式不正確，已停止簡介讀寫。");
    const Json self = gApi.get(L"auth/user");
    if (self.str("id") != wideToUtf8(accountId))
        throw std::runtime_error("目前登入的 VRChat 帳戶已變更。請重新開啟 TC 頁面後再試。");

    bool sawBioField = false;
    bool preferredBioSet = false;
    std::wstring preferredBio;
    auto inspectBio = [&](const Json& response, bool preferThis) {
        bool found = false;
        const std::wstring bio = extractBioText(response, found);
        sawBioField = sawBioField || found;
        std::wstring markerId;
        if (findTcAddressInBio(bio, markerId)) {
            if (anyEndpointHasMarker) *anyEndpointHasMarker = true;
            if (endpointMarkerId && endpointMarkerId->empty()) *endpointMarkerId = markerId;
        }
        // An explicit empty Bio is still authoritative. Do not replace it with
        // a non-empty but potentially stale value from a fallback endpoint.
        if (preferThis && found && !preferredBioSet) {
            preferredBio = bio;
            preferredBioSet = true;
        }
        return bio;
    };

    // Check every available self-profile representation. VRChat has had
    // periods where one authenticated endpoint returns an older Bio than
    // another; a marker found in ANY response must block another append.
    try {
        const Json profile = gApi.get(L"profile/" + accountId + L"?asSelf=true");
        inspectBio(profile, true);
    } catch (...) { /* Continue with the user endpoint. */ }

    try {
        const Json fullUser = gApi.get(L"users/" + accountId);
        inspectBio(fullUser, !preferredBioSet);
    } catch (...) { /* Continue with auth/user below. */ }

    inspectBio(self, !preferredBioSet);
    if (preferredBioSet) return preferredBio;
    if (sawBioField) return L""; // Bio exists but is genuinely empty in every response.
    throw std::runtime_error("VRChat API 回應中沒有個人簡介欄位，為避免以空內容覆蓋原文，已取消更新。");
}

std::wstring toxIdFromBioMarker(const std::wstring& marker) {
    return VrcClassicTcBioMarker::idFromMarker(marker);
}

bool findTcAddressInBio(const std::wstring& bio, std::wstring& addressOut) {
    return VrcClassicTcBioMarker::findId(bio, addressOut);
}

void notifyTcBioUpdated(const std::wstring& accountId, const std::wstring& bio) {
    if (!gMain || !IsWindow(gMain)) return;
    std::unique_ptr<TcBioUpdatedNotice> notice(new (std::nothrow) TcBioUpdatedNotice());
    if (!notice) return;
    notice->accountId = wideToUtf8(accountId);
    notice->bioUtf8 = wideToUtf8(bio);
    if (PostMessageW(gMain, WM_APP_TC_BIO_UPDATED, 0, reinterpret_cast<LPARAM>(notice.get()))) notice.release();
}


void appendScanRecord(std::wstring& output, const std::wstring& toxAddress,
    const std::wstring& userId, std::wstring displayName) {
    if (toxAddress.size() != 76 || userId.empty()) return;
    for (wchar_t& c : displayName) if (c == L'\t' || c == L'\r' || c == L'\n') c = L' ';
    if (!output.empty()) output += L"\r\n";
    output += toxAddress + L"\t" + userId + L"\t" + displayName;
}
} // namespace

extern "C" int VRCClassicHost_ReadCurrentBio(const wchar_t* accountId,
    wchar_t* bioOut, unsigned int bioCapacity, wchar_t* errorOut, unsigned int errorCapacity) {
    if (bioOut && bioCapacity) bioOut[0] = L'\0';
    if (errorOut && errorCapacity) errorOut[0] = L'\0';
    try {
        if (!accountId || !*accountId) throw std::runtime_error("缺少 VRChat 帳戶 ID。");
        bool anyEndpointHasMarker = false;
        std::wstring observedEndpointMarkerId;
        const std::wstring bio = readFreshSelfBio(accountId, &anyEndpointHasMarker, &observedEndpointMarkerId);
        if (!bioOut || bioCapacity == 0 || bio.size() + 1 > bioCapacity)
            throw std::runtime_error("VRChat 簡介超出本機讀取緩衝區，為避免截斷而中止。");
        copyHostWideOutput(bio, bioOut, bioCapacity);
        std::wstring remoteMarkerId;
        const bool remoteHasMarker = findTcAddressInBio(bio, remoteMarkerId);
        bool guardPending = false;
        std::wstring guardedMarkerId;
        {
            std::lock_guard<std::mutex> guardLock(gTcBioWriteGuardMutex);
            guardedMarkerId = readGuardedBioMarkerId(accountId, &guardPending);
        }
        if (anyEndpointHasMarker && !remoteHasMarker) {
            // Another endpoint has a marker even though the preferred Bio is
            // stale. Persist the already-observed ID; do not make more API calls.
            if (!observedEndpointMarkerId.empty()) {
                std::lock_guard<std::mutex> guardLock(gTcBioWriteGuardMutex);
                writeConfirmedBioMarkerId(accountId, observedEndpointMarkerId);
            }
            copyHostError(L"VRChat 的個人簡介 API 回應彼此不同；其中一個回應已包含有效 TC 標記。為避免對舊 Bio 再次追加，已停止自動寫入。", errorOut, errorCapacity);
            return 2;
        }
        if (remoteHasMarker) {
            std::lock_guard<std::mutex> guardLock(gTcBioWriteGuardMutex);
            if (writeConfirmedBioMarkerId(accountId, remoteMarkerId)) clearPendingBioMarkerId(accountId);
            return 1;
        }
        if (!guardedMarkerId.empty()) {
            copyHostError(guardPending
                ? L"上一次 Bio 提交曾開始，但程式未能確認最終回應；為防止重複追加，已暫停自動寫入。請先在 VRChat 網站確認簡介內容，再按說明清除 PendingMarkerId。"
                : L"VRChat API 目前回傳的 Bio 可能尚未同步；本機紀錄確認此 TC 標記先前已提交。為避免重複追加，已停止自動寫入。若你確定曾自行刪除標記，可移除 profile-link.ini 中 [WriteGuard] 的 ConfirmedMarkerId 後重試。",
                errorOut, errorCapacity);
            return 2;
        }
        return 1;
    } catch (const std::exception& e) {
        copyHostError(utf8ToWide(e.what()), errorOut, errorCapacity);
        return 0;
    } catch (...) {
        copyHostError(L"讀取 VRChat 簡介時發生未預期錯誤。", errorOut, errorCapacity);
        return 0;
    }
}

extern "C" int VRCClassicHost_AppendBioMarker(const wchar_t* accountId, const wchar_t* marker,
    wchar_t* bioOut, unsigned int bioCapacity, wchar_t* errorOut, unsigned int errorCapacity) {
    if (bioOut && bioCapacity) bioOut[0] = L'\0';
    if (errorOut && errorCapacity) errorOut[0] = L'\0';
    try {
        if (!accountId || !*accountId || !marker || !*marker)
            throw std::runtime_error("缺少 VRChat 帳戶 ID 或 TC 辨識碼。");
        const std::wstring markerText(marker);
        if (toxIdFromBioMarker(markerText).empty())
            throw std::runtime_error("TC 辨識碼格式不正確，沒有修改簡介。");
        for (size_t i = 7; i < 83; ++i) {
            const wchar_t c = markerText[i];
            if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F')))
                throw std::runtime_error("TC 辨識碼包含非十六進位字元，沒有修改簡介。");
        }

        std::lock_guard<std::mutex> writeGuardLock(gTcBioWriteGuardMutex);
        const std::wstring currentMarkerId = toxIdFromBioMarker(markerText);
        bool anyEndpointHasMarker = false;
        std::wstring observedEndpointMarkerId;
        const std::wstring currentBio = readFreshSelfBio(accountId, &anyEndpointHasMarker, &observedEndpointMarkerId);
        if (currentBio.size() + 1 > bioCapacity)
            throw std::runtime_error("目前簡介太長，超出本機緩衝區；沒有修改任何內容。");
        std::wstring existingTcId;
        if (findTcAddressInBio(currentBio, existingTcId)) {
            copyHostWideOutput(currentBio, bioOut, bioCapacity);
            if (writeConfirmedBioMarkerId(accountId, existingTcId)) clearPendingBioMarkerId(accountId);
            copyHostError(existingTcId == currentMarkerId
                ? L"目前簡介已包含目前 TC 身分的有效辨識碼，未重複寫入。"
                : L"目前簡介已包含另一個有效 TC 辨識碼。為避免覆蓋或重複身分，未追加第二個標記。",
                errorOut, errorCapacity);
            return 2;
        }
        if (anyEndpointHasMarker) {
            copyHostWideOutput(currentBio, bioOut, bioCapacity);
            if (!observedEndpointMarkerId.empty() && writeConfirmedBioMarkerId(accountId, observedEndpointMarkerId))
                clearPendingBioMarkerId(accountId);
            copyHostError(L"VRChat 個人簡介 API 的不同回應中已有有效 TC 標記，但目前顯示的 Bio 尚未同步。為避免重複追加，本次已中止；請先在 VRChat 網站確認實際簡介。",
                errorOut, errorCapacity);
            return 2;
        }

        bool guardPending = false;
        const std::wstring previouslyGuarded = readGuardedBioMarkerId(accountId, &guardPending);
        if (!previouslyGuarded.empty()) {
            copyHostWideOutput(currentBio, bioOut, bioCapacity);
            copyHostError(guardPending
                ? L"本機紀錄顯示上一次 Bio 提交尚未確認結果。請先確認 VRChat 網站上的實際簡介；本次不會重複提交。"
                : (previouslyGuarded == currentMarkerId
                    ? L"本機紀錄確認目前 TC 標記先前已成功提交；VRChat API 可能仍回傳舊 Bio，因此不會再次追加。"
                    : L"本機紀錄已有另一個曾提交的 TC 身分標記。為避免產生第二個標記，已停止自動追加。"),
                errorOut, errorCapacity);
            return 2;
        }

        const bool endsWithBreak = !currentBio.empty() && (currentBio.back() == L'\r' || currentBio.back() == L'\n');
        const std::wstring candidate = currentBio + (currentBio.empty() || endsWithBreak ? L"" : L"\r\n") + markerText;
        if (candidate.size() > 512) {
            copyHostWideOutput(currentBio, bioOut, bioCapacity);
            const size_t required = candidate.size() - currentBio.size();
            const size_t remaining = currentBio.size() >= 512 ? 0 : 512 - currentBio.size();
            copyHostError(L"簡介空間在重新檢查後仍不足：目前 " + std::to_wstring(currentBio.size()) +
                L" / 512，標記需要 " + std::to_wstring(required) + L"，剩餘 " + std::to_wstring(remaining) +
                L"。沒有修改任何內容。請先縮短簡介，再重新檢查。", errorOut, errorCapacity);
            return 0;
        }

        const std::string body = std::string("{\"bio\":") + jsonEscape(wideToUtf8(candidate)) + "}";
        // accountId is a wchar_t* at this C ABI boundary. Build an owning
        // std::wstring explicitly; pointer + pointer is invalid and can also
        // produce a narrow/wide overload mismatch under MSVC.
        const std::wstring profileEndpoint = std::wstring(L"profile/") + std::wstring(accountId);
        // Write a pending guard before the request. If the process exits after
        // the server accepts the PUT but before the response is persisted, the
        // next launch will still avoid sending the exact same append again.
        if (!writeBioMarkerGuardValue(accountId, L"PendingMarkerId", currentMarkerId))
            throw std::runtime_error("無法保存 Bio 防重複保護紀錄，因此沒有送出更新。程式已改用本機使用者資料夾 LocalAppData\\VRCClassic\\TC；請檢查該資料夾是否可寫入，或是否受防毒／受控資料夾存取限制。");
        HttpResult response;
        try {
            response = gApi.request(L"PUT", profileEndpoint, body);
        } catch (const std::exception& e) {
            // Transport failure does not prove the server rejected the PUT.
            // Keep PendingMarkerId so the next attempt cannot duplicate it.
            throw std::runtime_error(std::string("Bio 更新請求中斷，無法判斷伺服器是否已接受；已保留 PendingMarkerId 防止重複追加。請先確認 VRChat 網站上的實際簡介。原始錯誤：") + e.what());
        } catch (...) {
            throw std::runtime_error("Bio 更新請求中斷，無法判斷伺服器是否已接受；已保留 PendingMarkerId 防止重複追加。請先確認 VRChat 網站上的實際簡介。");
        }
        if (response.status < 200 || response.status >= 300) {
            // A normal 4xx response (except timeout/rate-limit) is a definitive
            // refusal. 408/429 and 5xx can be ambiguous, so keep the pending guard.
            const bool definitiveClientRejection = response.status >= 400 && response.status < 500 &&
                response.status != 408 && response.status != 425 && response.status != 429;
            if (definitiveClientRejection) clearPendingBioMarkerId(accountId);
            std::string message = "VRChat API returned HTTP " + std::to_string(response.status);
            if (!response.body.empty()) message += ": " + response.body.substr(0, 220);
            if (!definitiveClientRejection) message += " (結果可能不確定；已保留本機 PendingMarkerId 防止重複提交，請先確認網站 Bio)";
            throw std::runtime_error(message);
        }
        copyHostWideOutput(candidate, bioOut, bioCapacity);
        // HTTP 2xx is the server's acceptance of the update. Commit the durable
        // guard before returning; even if subsequent GETs are stale, later
        // attempts cannot append the same marker a second time.
        const bool guardSaved = writeConfirmedBioMarkerId(accountId, currentMarkerId);
        if (guardSaved) clearPendingBioMarkerId(accountId);
        // If commit persistence fails, PendingMarkerId intentionally remains.
        notifyTcBioUpdated(accountId, candidate);
        if (!guardSaved) {
            copyHostError(L"VRChat 已接受 Bio 更新，但無法保存已確認紀錄；待確認 PendingMarkerId 仍保留，避免重複追加。請先確認網站上的實際簡介。",
                errorOut, errorCapacity);
        } else {
            copyHostError(L"VRChat 已接受 Bio 更新，並已保存本機防重複紀錄。",
                errorOut, errorCapacity);
        }
        return 1;
    } catch (const std::exception& e) {
        copyHostError(utf8ToWide(e.what()), errorOut, errorCapacity);
        return -1;
    } catch (...) {
        copyHostError(L"更新 VRChat 簡介時發生未預期錯誤。", errorOut, errorCapacity);
        return -1;
    }
}

extern "C" int VRCClassicHost_ScanFriendsForTc(const wchar_t* accountId,
    wchar_t* recordsOut, unsigned int recordsCapacity,
    wchar_t* errorOut, unsigned int errorCapacity) {
    if (recordsOut && recordsCapacity) recordsOut[0] = L'\0';
    if (errorOut && errorCapacity) errorOut[0] = L'\0';
    try {
        if (!accountId || !isSafeVrchatUserId(accountId))
            throw std::runtime_error("VRChat 帳戶 ID 不正確，已取消好友簡介掃描。");
        const Json self = gApi.get(L"auth/user");
        if (self.str("id") != wideToUtf8(accountId))
            throw std::runtime_error("目前登入帳戶已變更，好友簡介掃描已停止。");

        std::vector<Json> friends;
        std::set<std::string> seen;
        size_t friendRowsSeen = 0, friendRowsWithoutUserId = 0;
        auto appendPage = [&](const Json& page) -> size_t {
            const Json::Array* rows = findFriendRows(page);
            if (!rows) throw std::runtime_error("VRChat 好友清單 API 回應中找不到好友陣列（已檢查巢狀 friends／data／results 欄位）。");
            for (const Json& row : *rows) {
                ++friendRowsSeen;
                const std::string id = extractFriendUserId(row);
                if (id.rfind("usr_", 0) == 0 && isSafeVrchatUserId(utf8ToWide(id))) {
                    if (seen.insert(id).second) friends.push_back(row);
                } else {
                    ++friendRowsWithoutUserId;
                }
            }
            return rows->size();
        };

        // VRChat's friends endpoint separates online and offline collections;
        // fetch both, with its documented maximum page size, and deduplicate IDs.
        // A failed offline feed must not discard usable online results (and vice versa).
        size_t friendListErrors = 0;
        std::wstring lastFriendListError;
        for (const wchar_t* offline : {L"false", L"true"}) {
            for (int offset = 0; offset < 20000; offset += 100) {
                const std::wstring endpoint = std::wstring(L"auth/user/friends?offline=") + offline +
                    L"&n=100&offset=" + std::to_wstring(offset) + L"&v=2";
                try {
                    const Json page = [&]() -> Json {
                        try {
                            return gApi.get(endpoint);
                        } catch (const std::exception& firstError) {
                            const std::string message = firstError.what();
                            const bool rateLimited = message.find("429") != std::string::npos ||
                                message.find("rate") != std::string::npos || message.find("限流") != std::string::npos;
                            if (!rateLimited) throw;
                            Sleep(1800);
                            return gApi.get(endpoint); // one bounded retry for transient API throttling
                        }
                    }();
                    const size_t count = appendPage(page);
                    if (count < 100) break;
                } catch (const std::exception& e) {
                    ++friendListErrors;
                    lastFriendListError = utf8ToWide(e.what());
                    break; // Keep all pages collected from the other feed.
                } catch (...) {
                    ++friendListErrors;
                    lastFriendListError = L"讀取 VRChat 好友清單時發生未知錯誤。";
                    break;
                }
            }
        }
        if (friends.empty() && friendListErrors == 2)
            throw std::runtime_error("線上與離線好友清單都無法讀取；最後錯誤：" + wideToUtf8(lastFriendListError));

        std::wstring records;
        std::set<std::wstring> emittedIds;
        size_t profileRequests = 0, bioReadable = 0, bioMissing = 0, profileErrors = 0, matched = 0;
        size_t profileEndpointBioCount = 0, userEndpointBioCount = 0;
        size_t profileEndpointMarkerCount = 0, userEndpointMarkerCount = 0;
        std::wstring lastProfileError;
        bool truncated = false;
        for (const Json& friendUser : friends) {
            const std::string userId = extractFriendUserId(friendUser);
            if (userId.empty() || userId.rfind("usr_", 0) != 0) continue;
            bool foundBio = false;
            std::wstring bio = extractBioText(friendUser, foundBio);
            if (foundBio && bio.empty()) foundBio = false;
            std::wstring displayName = extractFriendDisplayName(friendUser);

            std::wstring toxAddress;
            bool markerFound = foundBio && findTcAddressInBio(bio, toxAddress);
            bool userEndpointBio = false;
            bool profileEndpointBio = false;
            if (!markerFound) {
                const std::wstring friendId = utf8ToWide(userId);
                auto readPublicProfile = [&](const std::wstring& endpoint, const wchar_t* label, bool& endpointHadBio) -> bool {
                    ++profileRequests;
                    auto consumeProfile = [&](const Json& profile) -> bool {
                        bool hasBio = false;
                        const std::wstring candidateBio = extractBioText(profile, hasBio);
                        if (displayName.empty()) displayName = extractFriendDisplayName(profile);
                        if (!hasBio || candidateBio.empty()) return false;
                        endpointHadBio = true;
                        std::wstring candidateId;
                        if (findTcAddressInBio(candidateBio, candidateId)) {
                            bio = candidateBio;
                            foundBio = true;
                            toxAddress = candidateId;
                            markerFound = true;
                            if (wcscmp(label, L"Profile API") == 0) ++profileEndpointMarkerCount;
                            else if (wcscmp(label, L"User API") == 0) ++userEndpointMarkerCount;
                        } else if (!foundBio) {
                            // Keep the latest available non-empty Bio for diagnostics,
                            // but continue to a fallback endpoint only if this endpoint
                            // did not actually return a Bio.
                            bio = candidateBio;
                            foundBio = true;
                        }
                        return true;
                    };
                    Sleep(850);
                    try {
                        const Json profile = gApi.get(endpoint);
                        return consumeProfile(profile);
                    } catch (const std::exception& e) {
                        lastProfileError = utf8ToWide(e.what());
                        const bool rateLimited = lastProfileError.find(L"429") != std::wstring::npos ||
                            lastProfileError.find(L"rate") != std::wstring::npos || lastProfileError.find(L"限流") != std::wstring::npos;
                        if (rateLimited) {
                            Sleep(3000);
                            try {
                                const Json profile = gApi.get(endpoint);
                                lastProfileError.clear();
                                return consumeProfile(profile);
                            } catch (const std::exception& retryError) {
                                lastProfileError = utf8ToWide(retryError.what());
                            } catch (...) {
                                lastProfileError = std::wstring(label) + L" 重試時發生未知錯誤";
                            }
                        }
                        ++profileErrors;
                        return false;
                    } catch (...) {
                        ++profileErrors;
                        lastProfileError = std::wstring(label) + L" 端點發生未知錯誤";
                        return false;
                    }
                };

                // A non-empty Bio from one endpoint is not proof that it is the
                // current public Bio. Continue to the other documented source
                // unless a syntactically valid TC marker has actually been found.
                readPublicProfile(L"profile/" + friendId, L"Profile API", profileEndpointBio);
                if (!markerFound)
                    readPublicProfile(L"users/" + friendId, L"User API", userEndpointBio);
            }
            if (profileEndpointBio) ++profileEndpointBioCount;
            if (userEndpointBio) ++userEndpointBioCount;
            if (foundBio) ++bioReadable;
            else ++bioMissing;

            if (!toxAddress.empty()) {
                std::transform(toxAddress.begin(), toxAddress.end(), toxAddress.begin(),
                    [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
                if (emittedIds.insert(toxAddress).second) {
                    if (displayName.empty()) displayName = L"VRChat Friend";
                    appendScanRecord(records, toxAddress, utf8ToWide(userId), displayName);
                    ++matched;
                }
            }
            if (recordsCapacity > 0 && records.size() + 1024 >= recordsCapacity) { truncated = true; break; }
        }
        if (records.size() + 1 > recordsCapacity)
            throw std::runtime_error("好友配對資料超出本機緩衝區，請減少好友數量或重新執行掃描。");
        copyHostWideOutput(records, recordsOut, recordsCapacity);
        std::wstring summary = L"好友 Bio 掃描診斷：API 資料列 " + std::to_wstring(friendRowsSeen) +
            L"；辨識成功的 VRChat 好友 " + std::to_wstring(friends.size()) +
            L" 位；無法辨識 User ID 的資料列 " + std::to_wstring(friendRowsWithoutUserId) +
            L"；直接／補查取得 Bio " + std::to_wstring(bioReadable) + L" 位；仍無法讀取 Bio " +
            std::to_wstring(bioMissing) + L" 位；Profile 補查 " + std::to_wstring(profileRequests) +
            L" 次（Profile Bio=" + std::to_wstring(profileEndpointBioCount) +
            L"／Profile 標記=" + std::to_wstring(profileEndpointMarkerCount) +
            L"；User Bio=" + std::to_wstring(userEndpointBioCount) +
            L"／標記=" + std::to_wstring(userEndpointMarkerCount) + L"）；API 失敗 " +
            std::to_wstring(profileErrors) + L" 次；有效 TC 標記 " + std::to_wstring(matched) + L" 筆";
        if (truncated) summary += L"；結果已達緩衝區上限，請再次掃描剩餘好友";
        if (friendListErrors) summary += L"；好友清單端點有 " + std::to_wstring(friendListErrors) + L" 次讀取錯誤，結果可能不完整：" + lastFriendListError.substr(0, 120);
        if (!lastProfileError.empty() && profileErrors) summary += L"；最後 Profile 錯誤：" + lastProfileError.substr(0, 150);
        copyHostError(summary, errorOut, errorCapacity);
        return static_cast<int>(matched);
    } catch (const std::exception& e) {
        copyHostError(utf8ToWide(e.what()), errorOut, errorCapacity);
        return -1;
    } catch (...) {
        copyHostError(L"好友簡介背景掃描發生未預期錯誤。", errorOut, errorCapacity);
        return -1;
    }
}

ViewKind gView = ViewKind::Overview;
int gPageSize = 50;
int gCurrentPage = 0;
bool gPageHasNext = false;
int gPageTotalPages = -1;
int gPageTotalRecords = -1;
std::map<std::string, std::pair<int, int>> gFriendFeedCounts;
std::mutex gFriendFeedCountsMutex;
std::map<std::string, std::string> gWorldNameCache;
std::map<std::string, std::string> gWorldImageUrlCache;
std::mutex gWorldNameCacheMutex;
std::mutex gActivityWorldNamePendingMutex;
std::set<std::string> gActivityWorldNamePending;

struct FriendRoomHeaderMeta { int groupId = 0; std::string location; std::string worldId; std::string instanceId; std::string imageUrl; std::wstring label; std::wstring task; bool collapsed = false; };
std::vector<FriendRoomHeaderMeta> gFriendLocationHeaders;
std::set<std::string> gCollapsedFriendRoomLocations; // Collapsed state for room groups during this session.
Json gContextResource;
HIMAGELIST gResourceImageList = nullptr;
int gResourceImagePlaceholder = -1;
std::map<std::string, int> gResourceImageIndices;
std::set<std::string> gResourceImagePending;
std::mutex gResourceImageQueueMutex;
std::deque<std::pair<std::string, bool>> gResourceImageQueue;
unsigned gResourceImageWorkerCount = 0;
std::mutex gFriendBannerQueueMutex;
std::deque<std::string> gFriendBannerQueue;
std::set<std::string> gFriendBannerPending;
std::map<std::string, std::string> gFriendBannerUrlCache;
unsigned gFriendBannerWorkerCount = 0;
HIMAGELIST gFriendLocationGroupImages = nullptr;
std::map<std::string, int> gFriendLocationImageIndices;
std::set<std::string> gFriendLocationImagePending;
std::set<std::string> gFriendLocationImageFailed;
std::set<std::string> gFriendLocationImageLoaded;
std::string gContextRoomLocation;
constexpr LPARAM kTcNavigationItemData = static_cast<LPARAM>(0x54430001);
constexpr LPARAM kCalendarNavigationItemData = static_cast<LPARAM>(0x43414c01);
std::map<UINT, std::string> gRoomInviteCommands;
std::string gActivitySnapshotAccount;
std::vector<FavoriteFolder> gFavoriteFolders;
HTREEITEM gFavoriteCategoryItems[3]{};
bool gSuppressTreeSelection = false;
std::string gCurrentFavoriteGroupName;
std::wstring gCurrentFavoriteGroupDisplayName;
int gCurrentFavoriteGroupCount = -1;
Json gCurrentUser;
std::vector<Json> gRows;                 // currently displayed rows
std::vector<Json> gAllFriends;           // currently loaded friend page
std::vector<std::string> gFriendOrder;   // persisted manual order
int gFriendSortMode = 0;                 // 0 custom, 1 name, 2 presence, 3 location, 4 platform
int gFriendLocationSortMode = 0;            // 0 room name, 1 room population, 2 local affinity
int gActivityFilterMode = 0;                 // 0 all, 1 presence, 2 location, 3 status, 4 avatar, 5 display name
std::string gFriendSettingsAccount;
std::atomic<bool> gBusy{false};
bool gAwaitingTwoFactor = false;
bool gEmailOtp = false;

// Two-level page cache. The memory copy makes a view switch immediate; the
// per-account JSON file lets the same view be restored after restarting.
std::map<std::string, UiResult> gPageCache;
std::mutex gPageCacheMutex;
std::map<std::string, CacheTask> gCacheCatalog;
std::mutex gCacheCatalogMutex;
std::string gCacheCatalogAccountId;
DWORD gNextCacheSweepAt = 0;
size_t gCacheSweepCursor = 0;
std::set<std::string> gBackgroundInFlight;
std::mutex gBackgroundMutex;
std::string gCurrentCacheKey;
unsigned long long gCurrentGeneration = 0;
DWORD gNextAutoRefreshAt = 0;
DWORD gNextOnlineFriendRefreshAt = 0;
DWORD gNextFavoriteGroupsRefreshAt = 0;
DWORD gNextNotificationRefreshAt = 0;
DWORD gRefreshBackoffUntil = 0;
DWORD gRefreshBackoffMs = 60000;
std::mutex gRefreshBackoffMutex;
bool gAutoRefreshEnabled = true;
bool gShowUnfriendAction = false;
bool gShowBlockAction = false;
bool gColumnFriendAdded = false, gColumnDateJoined = false, gColumnVrcPlus = false;
bool gColumnFavorite = false, gColumnFavoriteFolders = false, gColumnLastLogin = false, gColumnDiscord = false;
HMENU gSettingsMenu = nullptr;
HMENU gThemeMenu = nullptr;
HMENU gAppIconMenu = nullptr;
HMENU gMainMenu = nullptr;
constexpr UINT IDM_THEME_CLASSIC = 19001;
constexpr UINT IDM_THEME_VALENTINE = 19002;
constexpr UINT IDM_THEME_XMAS2008BLUE = 19010;
constexpr UINT IDM_THEME_PUMPKIN = 19011;
constexpr UINT IDM_THEME_SUMMER2008 = 19012;
constexpr UINT IDM_THEME_SPRINGTIME = 19013;
constexpr UINT IDM_THEME_MONEYTWINS = 19014;
constexpr UINT IDM_THEME_DARKSIDE = 19015;
constexpr UINT IDM_THEME_OFFICE2007PINK = 19016;
constexpr UINT IDM_THEME_CARAMEL = 19017;
constexpr UINT IDM_APPICON_CURRENT = 19003;
constexpr UINT IDM_APPICON_0556 = 19004;
int gUiTheme = VRC_THEME_CLASSIC;
HBRUSH gThemeWindowBrush = nullptr;
HBRUSH gThemeSurfaceBrush = nullptr;
HBRUSH gThemeMenuBrush = nullptr;
std::unique_ptr<Gdiplus::Bitmap> gValentineHeaderBitmap;
IStream* gValentineHeaderStream = nullptr;
std::unique_ptr<Gdiplus::Bitmap> gValentineWatermarkBitmap;
std::unique_ptr<Gdiplus::Bitmap> gValentineButtonBitmap;
std::unique_ptr<Gdiplus::Bitmap> gValentineMenuBitmap;
std::unique_ptr<Gdiplus::Bitmap> gValentineTransferComputerBitmap;
std::unique_ptr<Gdiplus::Bitmap> gValentineTransferServerBitmap;
IStream* gValentineWatermarkStream = nullptr;
IStream* gValentineButtonStream = nullptr;
IStream* gValentineMenuStream = nullptr;
IStream* gValentineTransferComputerStream = nullptr;
IStream* gValentineTransferServerStream = nullptr;
constexpr size_t kImportedSkinCount = 8;
std::unique_ptr<Gdiplus::Bitmap> gImportedSkinArtwork[kImportedSkinCount];
std::unique_ptr<Gdiplus::Bitmap> gImportedSkinButtons[kImportedSkinCount];
std::unique_ptr<Gdiplus::Bitmap> gImportedSkinChromeHeader[kImportedSkinCount];
std::unique_ptr<Gdiplus::Bitmap> gImportedSkinChromeMenu[kImportedSkinCount];
IStream* gImportedSkinArtworkStreams[kImportedSkinCount]{};
IStream* gImportedSkinButtonStreams[kImportedSkinCount]{};
IStream* gImportedSkinChromeHeaderStreams[kImportedSkinCount]{};
IStream* gImportedSkinChromeMenuStreams[kImportedSkinCount]{};
int gValentineHotCaptionButton = 0;
int gValentineHotMenuItem = -1;
constexpr int kValentineCaptionHeight = 30;
constexpr int kValentineMenuHeight = 20;
constexpr int kValentineChromeHeight = kValentineCaptionHeight + kValentineMenuHeight;
constexpr UINT_PTR kValentineButtonSubclassId = 0x56424331;
HWND gSettingsWindow = nullptr;
HWND gBirthdaySoundPathEdit = nullptr;
bool gTrayIconAdded = false;
bool gMinimizeToTray = false;
bool gCloseToTray = false;
bool gRunAtStartup = false;
bool gShowWorldImages = true;
bool gShowGroupImages = false;
bool gShowRoomImages = true;
bool gShowPrintStickerPreviews = true;
bool gShowResourcePreviews = false;
bool gShowFriendImages = false;
std::atomic<int> gPrintStickerFilterMode{0};
std::atomic<bool> gImageCacheEnabled{true};
// 0 means unlimited. This cache stores image bytes only; JSON/data cache is separate.
std::atomic<unsigned long long> gImageCacheMaxBytes{500ull * 1024ull * 1024ull};
std::mutex gImageCacheMutex;
HMENU gImageCacheMenu = nullptr;
DWORD gNextFriendLocationsRefreshAt = 0;
std::deque<NotificationPopup> gNotificationPopupQueue;
int gNotificationSoundModes[NS_COUNT] = {0,0,0,0,0,0,0};
std::wstring gNotificationSoundPaths[NS_COUNT];
HWND gSoundDialog = nullptr;
HWND gSoundModeControls[NS_COUNT]{};
HWND gSoundPathControls[NS_COUNT]{};
HWND gSoundBrowseControls[NS_COUNT]{};
HWND gSoundPreviewControls[NS_COUNT]{};
HWND gTcSoundPathControls[6]{};
HWND gTcSoundBrowseControls[6]{};
HWND gTcSoundPreviewControls[6]{};
Json gContextUser;
bool gContextUserIsFriend = false;
ViewKind gContextView = ViewKind::Users;
Json gContextNotification;

// Columns use stable semantic keys; each view has its own schema and saved order.
enum ColumnKey {
    COL_NAME, COL_PRESENCE, COL_SOCIAL_STATUS, COL_DESCRIPTION, COL_LOCATION, COL_PLATFORM,
    COL_USERNAME, COL_AUTHOR, COL_CAPACITY, COL_RELEASE, COL_SENDER, COL_DATE, COL_MESSAGE,
    COL_TARGET, COL_READ_STATE, COL_ID, COL_FRIEND_ADDED, COL_DATE_JOINED, COL_VRCPLUS,
    COL_FAVORITE, COL_FAVORITE_FOLDERS, COL_LAST_LOGIN, COL_DISCORD, COL_VALUE, COL_INTIMACY, COL_STATUS_INDICATOR
};
struct ColumnDef { int key; const wchar_t* title; int width; };
std::vector<ColumnDef> gColumnDefs;
int gHeaderSortKey[16] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
bool gHeaderSortAscending[16] = {true,true,true,true,true,true,true,true,true,true,true,true,true,true,true,true};

// Forward declarations for helpers used before their definitions.
std::wstring getText(HWND h);
void setStatus(const std::wstring& text);
void clearRows();
void setTransferPanelVisible(bool visible);
std::wstring statusLabel(const Json& j);
void handleFavoriteGroups(ViewKind view, const Json& json, bool preserveSelection = false);
void refreshVisibleViewInBackground();
void refreshOneCachedPageInBackground();
std::unique_ptr<UiResult> fetchDetailResult(const std::wstring& id, ViewKind view);
void startUserAction(int actionCode);
void beginFriendLocationImageDownload(const std::string& location, const std::string& url);
void openInstanceInfoCard(const std::string& location);
void startNotificationAction(int actionCode, const Json& item, const std::string& responseType = "", const std::string& responseData = "", int responseSlot = -1, HWND previewWindow = nullptr);
void setupColumnsForView(ViewKind view);
bool resourcePreviewEnabled(ViewKind view);
bool friendPreviewEnabled(ViewKind view);
std::string friendImageUrl(ViewKind view, const Json& item);
std::string resourceImageUrl(ViewKind view, const Json& item);
void ensureResourceImageList();
void ensureCompactListImageList();
void beginResourceImageDownload(const std::string& url, bool square);
void beginFriendBannerFetch(const std::string& userId);
void renderActivityFeed();
void layout(HWND hwnd);
void requestOverviewBannerImage(const std::string& url);
void openSettingsWindow();
void clearActivityHistoryWithTripleWarning(HWND owner);
void saveCurrentColumnOrder();
void rebuildCurrentRows();
void updateSortHeaderIndicator();
void updatePagingControls();
void trimImageCache();
void notifyOpenProfileWindows();
std::wstring profileGroupName(const Json& entry);
std::wstring humanValue(const Json& object, const std::string& key, const std::wstring& fallback = L"資料未提供");
std::wstring displayRegion(const std::string& region);
std::wstring displayInstanceType(const std::string& type, bool canRequestInvite = false);
std::wstring displayReleaseStatus(const std::string& status);
std::wstring publicRoomSummary(const Json& instance, size_t index);
LRESULT CALLBACK PageButtonSubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

std::wstring settingsIniPath() {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring dir = (n > 0 && n < MAX_PATH) ? appData : L".";
    dir += L"\\VRCClassic";
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir + L"\\settings.ini";
}

std::wstring appearanceSettingsIniPath() {
    wchar_t localAppData[MAX_PATH]{};
    if (SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, localAppData) != S_OK || !localAppData[0])
        return settingsIniPath();
    const std::wstring dir = std::wstring(localAppData) + L"\\VRCClassic";
    if (!CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return settingsIniPath();
    return dir + L"\\settings.ini";
}

std::wstring tcSettingsIniPath() {
    std::wstring userId = utf8ToWide(gCurrentUser.str("id"));
    if (userId.empty()) userId = L"default";
    std::wstring accountDir;
    if (!VrcClassicGetWritableTcAccountDirectory(userId, accountDir, nullptr)) return L"";

    // One-time best-effort settings migration; TC module migrates the rest.
    const std::wstring destination = accountDir + L"\\tc-settings.ini";
    if (GetFileAttributesW(destination.c_str()) == INVALID_FILE_ATTRIBUTES) {
        wchar_t roaming[MAX_PATH]{};
        if (SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, roaming) == S_OK && roaming[0]) {
            const std::wstring component = VrcClassicSafeStorageComponent(userId);
            const std::wstring legacy = std::wstring(roaming) + L"\\VRCClassic\\TC\\" + component + L"\\tc-settings.ini";
            CopyFileW(legacy.c_str(), destination.c_str(), TRUE);
        }
    }
    return destination;
}

void loadWindowSettings() {
    const std::wstring ini = settingsIniPath();
    gMinimizeToTray = GetPrivateProfileIntW(L"Window", L"MinimizeToTray", 0, ini.c_str()) != 0;
    gCloseToTray = GetPrivateProfileIntW(L"Window", L"CloseToTray", 0, ini.c_str()) != 0;
    // The Run registry value is authoritative; do not leave a stale INI checkmark
    // when the value has been removed outside the application.
    gRunAtStartup = false;
    HKEY key = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
        wchar_t command[MAX_PATH * 2]{}; DWORD type = 0, bytes = sizeof(command);
        if (RegQueryValueExW(key, L"VRCClassic", nullptr, &type, reinterpret_cast<LPBYTE>(command), &bytes) == ERROR_SUCCESS && type == REG_SZ)
            gRunAtStartup = true;
        else gRunAtStartup = false;
        RegCloseKey(key);
    }
}
void saveWindowSettings() {
    const std::wstring ini = settingsIniPath();
    WritePrivateProfileStringW(L"Window", L"MinimizeToTray", gMinimizeToTray ? L"1" : L"0", ini.c_str());
    WritePrivateProfileStringW(L"Window", L"CloseToTray", gCloseToTray ? L"1" : L"0", ini.c_str());
    WritePrivateProfileStringW(L"Window", L"RunAtStartup", gRunAtStartup ? L"1" : L"0", ini.c_str());
}
bool setWindowsAutoStart(bool enabled) {
    HKEY key = nullptr;
    const LONG opened = RegCreateKeyExW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0,
        KEY_SET_VALUE, nullptr, &key, nullptr);
    if (opened != ERROR_SUCCESS) return false;
    LONG result = ERROR_SUCCESS;
    if (enabled) {
        wchar_t exe[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, exe, MAX_PATH);
        if (!length || length >= MAX_PATH) result = ERROR_INSUFFICIENT_BUFFER;
        else {
            std::wstring command = L"\"" + std::wstring(exe) + L"\"";
            result = RegSetValueExW(key, L"VRCClassic", 0, REG_SZ,
                reinterpret_cast<const BYTE*>(command.c_str()),
                static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t)));
        }
    } else {
        result = RegDeleteValueW(key, L"VRCClassic");
        if (result == ERROR_FILE_NOT_FOUND) result = ERROR_SUCCESS;
    }
    RegCloseKey(key);
    return result == ERROR_SUCCESS;
}
std::wstring credentialTarget(const std::wstring& username) {
    return L"VRCClassic/VRChat/" + username;
}
void wipeSecret(std::wstring& value) {
    if (!value.empty()) SecureZeroMemory(&value[0], value.size() * sizeof(wchar_t));
    value.clear();
    value.shrink_to_fit();
}
bool readStoredPassword(const std::wstring& username, std::wstring& password) {
    password.clear();
    if (username.empty()) return false;
    PCREDENTIALW credential = nullptr;
    const std::wstring target = credentialTarget(username);
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential) || !credential) return false;
    bool ok = false;
    if (credential->CredentialBlob && credential->CredentialBlobSize > 0 &&
        credential->CredentialBlobSize % sizeof(wchar_t) == 0) {
        const wchar_t* chars = reinterpret_cast<const wchar_t*>(credential->CredentialBlob);
        size_t count = credential->CredentialBlobSize / sizeof(wchar_t);
        password.assign(chars, count);
        while (!password.empty() && password.back() == L'\0') password.pop_back();
        ok = !password.empty();
    }
    CredFree(credential);
    return ok;
}
bool writeStoredPassword(const std::wstring& username, const std::wstring& password) {
    if (username.empty() || password.empty() || password.size() * sizeof(wchar_t) > CRED_MAX_CREDENTIAL_BLOB_SIZE) return false;
    const std::wstring target = credentialTarget(username);
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<LPWSTR>(target.c_str());
    c.Comment = const_cast<LPWSTR>(L"VRC Classic VRChat sign-in");
    c.CredentialBlobSize = static_cast<DWORD>(password.size() * sizeof(wchar_t));
    c.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(password.data()));
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    c.UserName = const_cast<LPWSTR>(username.c_str());
    return CredWriteW(&c, 0) == TRUE;
}
void deleteStoredPassword(const std::wstring& username) {
    if (username.empty()) return;
    const std::wstring target = credentialTarget(username);
    CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0);
}
std::wstring sessionCredentialTarget(const std::wstring& username) {
    return L"VRCClassic/VRChatSession/" + username;
}
bool readStoredSessionCookie(const std::wstring& username, std::wstring& cookie) {
    cookie.clear();
    if (username.empty()) return false;
    PCREDENTIALW credential = nullptr;
    const std::wstring target = sessionCredentialTarget(username);
    if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &credential) || !credential) return false;
    bool ok = false;
    if (credential->CredentialBlob && credential->CredentialBlobSize > 0 &&
        credential->CredentialBlobSize % sizeof(wchar_t) == 0) {
        const wchar_t* chars = reinterpret_cast<const wchar_t*>(credential->CredentialBlob);
        cookie.assign(chars, credential->CredentialBlobSize / sizeof(wchar_t));
        while (!cookie.empty() && cookie.back() == L'\0') cookie.pop_back();
        ok = cookie.find(L"auth=") != std::wstring::npos && !cookie.empty();
    }
    CredFree(credential);
    if (!ok) wipeSecret(cookie);
    return ok;
}
bool writeStoredSessionCookie(const std::wstring& username, const std::wstring& cookie) {
    if (username.empty() || cookie.empty() || cookie.size() * sizeof(wchar_t) > CRED_MAX_CREDENTIAL_BLOB_SIZE ||
        cookie.find(L"auth=") == std::wstring::npos) return false;
    const std::wstring target = sessionCredentialTarget(username);
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = const_cast<LPWSTR>(target.c_str());
    c.Comment = const_cast<LPWSTR>(L"VRC Classic VRChat authenticated session cookie");
    c.CredentialBlobSize = static_cast<DWORD>(cookie.size() * sizeof(wchar_t));
    c.CredentialBlob = reinterpret_cast<LPBYTE>(const_cast<wchar_t*>(cookie.data()));
    c.Persist = CRED_PERSIST_LOCAL_MACHINE;
    c.UserName = const_cast<LPWSTR>(username.c_str());
    return CredWriteW(&c, 0) == TRUE;
}
void deleteStoredSessionCookie(const std::wstring& username) {
    if (username.empty()) return;
    const std::wstring target = sessionCredentialTarget(username);
    CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0);
}
void saveAccountList() {
    const std::wstring path = settingsIniPath();
    const wchar_t* section = L"Accounts";
    for (size_t i = 0; i < gSavedAccounts.size(); ++i) {
        wchar_t key[32]{}; swprintf_s(key, L"Account%u", static_cast<unsigned>(i));
        WritePrivateProfileStringW(section, key, gSavedAccounts[i].c_str(), path.c_str());
    }
    wchar_t count[32]{}; swprintf_s(count, L"%u", static_cast<unsigned>(gSavedAccounts.size()));
    WritePrivateProfileStringW(section, L"Count", count, path.c_str());
}
void loadSavedAccounts() {
    if (!gUser) return;
    gSavedAccounts.clear();
    gLoadedCredentialAccount.clear();
    SendMessageW(gUser, CB_RESETCONTENT, 0, 0);
    SetWindowTextW(gPass, L"");
    CheckDlgButton(gMain, IDC_REMEMBER_PASSWORD, BST_UNCHECKED);
    const std::wstring path = settingsIniPath();
    const UINT count = GetPrivateProfileIntW(L"Accounts", L"Count", 0, path.c_str());
    for (UINT i = 0; i < count && i < 100; ++i) {
        wchar_t key[32]{}, value[256]{}; swprintf_s(key, L"Account%u", i);
        GetPrivateProfileStringW(L"Accounts", key, L"", value, 256, path.c_str());
        if (value[0] && std::find(gSavedAccounts.begin(), gSavedAccounts.end(), value) == gSavedAccounts.end()) {
            gSavedAccounts.emplace_back(value);
            SendMessageW(gUser, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(value));
        }
    }
    wchar_t last[256]{};
    GetPrivateProfileStringW(L"Accounts", L"LastAccount", L"", last, 256, path.c_str());
    std::wstring selected = last;
    if (std::find(gSavedAccounts.begin(), gSavedAccounts.end(), selected) == gSavedAccounts.end())
        selected = gSavedAccounts.empty() ? L"" : gSavedAccounts.front();
    if (!selected.empty()) {
        gChangingAccountUi = true;
        SetWindowTextW(gUser, selected.c_str());
        gLoadedCredentialAccount = selected;
        LRESULT index = SendMessageW(gUser, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1), reinterpret_cast<LPARAM>(selected.c_str()));
        if (index != CB_ERR) SendMessageW(gUser, CB_SETCURSEL, index, 0);
        gChangingAccountUi = false;
        CheckDlgButton(gMain, IDC_REMEMBER_ACCOUNT, BST_CHECKED);
        std::wstring password;
        if (readStoredPassword(selected, password)) {
            SetWindowTextW(gPass, password.c_str());
            CheckDlgButton(gMain, IDC_REMEMBER_PASSWORD, BST_CHECKED);
            wipeSecret(password);
        }
    }
}
void loadSelectedAccountPassword() {
    if (!gUser || !gPass) return;
    const std::wstring username = getText(gUser);
    std::wstring password;
    gChangingAccountUi = true;
    gLoadedCredentialAccount = username;
    SetWindowTextW(gPass, L"");
    CheckDlgButton(gMain, IDC_REMEMBER_PASSWORD, BST_UNCHECKED);
    if (readStoredPassword(username, password)) {
        SetWindowTextW(gPass, password.c_str());
        CheckDlgButton(gMain, IDC_REMEMBER_PASSWORD, BST_CHECKED);
        wipeSecret(password);
    }
    CheckDlgButton(gMain, IDC_REMEMBER_ACCOUNT, BST_CHECKED);
    gChangingAccountUi = false;
}
bool rememberSuccessfulLogin() {
    const std::wstring username = gPendingLoginUser.empty() ? getText(gUser) : gPendingLoginUser;
    const bool keepAccount = IsDlgButtonChecked(gMain, IDC_REMEMBER_ACCOUNT) == BST_CHECKED;
    const bool keepPassword = IsDlgButtonChecked(gMain, IDC_REMEMBER_PASSWORD) == BST_CHECKED;
    bool credentialOk = true;
    if (keepAccount || keepPassword) {
        if (std::find(gSavedAccounts.begin(), gSavedAccounts.end(), username) == gSavedAccounts.end()) {
            gSavedAccounts.push_back(username);
            SendMessageW(gUser, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(username.c_str()));
        }
        saveAccountList();
        const std::wstring path = settingsIniPath();
        WritePrivateProfileStringW(L"Accounts", L"LastAccount", username.c_str(), path.c_str());
        if (keepPassword) credentialOk = writeStoredPassword(username, gPendingLoginPassword);
        else deleteStoredPassword(username);
        // Persist the authenticated VRChat auth cookie separately from the password.
        // This reuses the existing 2FA-verified session instead of creating a new session.
        const std::wstring sessionCookie = gApi.cookieString();
        credentialOk = writeStoredSessionCookie(username, sessionCookie) && credentialOk;
    } else {
        gSavedAccounts.erase(std::remove(gSavedAccounts.begin(), gSavedAccounts.end(), username), gSavedAccounts.end());
        saveAccountList();
        const std::wstring path = settingsIniPath();
        WritePrivateProfileStringW(L"Accounts", L"LastAccount", L"", path.c_str());
        deleteStoredPassword(username);
        deleteStoredSessionCookie(username);
    }
    wipeSecret(gPendingLoginPassword);
    gPendingLoginUser.clear();
    return credentialOk;
}
std::wstring executableDirectory() {
    wchar_t path[MAX_PATH]{};
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return L".";
    std::wstring dir(path, n);
    const size_t slash = dir.find_last_of(L"\\/");
    if (slash != std::wstring::npos) dir.resize(slash);
    return dir;
}
HICON loadArchivedIcon(const wchar_t* filename) {
    const std::wstring path = executableDirectory() + L"\\assets\\" + filename;
    return static_cast<HICON>(LoadImageW(nullptr, path.c_str(), IMAGE_ICON, 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE));
}
void loadTransferIcons() {
    gComputerIcon = loadArchivedIcon(L"w98_computer_win.ico");
    gServerIcon = loadArchivedIcon(L"w98_server_to_desktop.ico");
}
int selectedPageSize() {
    const int index = static_cast<int>(SendMessageW(gPageSizeCombo, CB_GETCURSEL, 0, 0));
    static const int sizes[] = {10, 25, 50, 100, 500, 1000};
    if (index >= 0 && index < 6) return sizes[index];
    const std::wstring raw = getText(gPageSizeCombo);
    const int custom = _wtoi(raw.c_str());
    return custom >= 1 && custom <= 1000 ? custom : gPageSize;
}
void loadPagingSettings() {
    const std::wstring path = settingsIniPath();
    int value = GetPrivateProfileIntW(L"Paging", L"PageSize", 50, path.c_str());
    if (value < 1 || value > 1000) value = 50;
    gPageSize = value;
    if (gPageSizeCombo) {
        static const int sizes[] = {10, 25, 50, 100, 500, 1000};
        int index = -1;
        for (int i = 0; i < 6; ++i) if (sizes[i] == value) index = i;
        if (index >= 0) SendMessageW(gPageSizeCombo, CB_SETCURSEL, index, 0);
        else { SendMessageW(gPageSizeCombo, CB_SETCURSEL, 6, 0); SetWindowTextW(gPageSizeCombo, std::to_wstring(value).c_str()); }
    }
}
void savePagingSettings() {
    const std::wstring path = settingsIniPath();
    WritePrivateProfileStringW(L"Paging", L"PageSize", std::to_wstring(gPageSize).c_str(), path.c_str());
}

std::uint64_t fnv1a64(const std::string& text) {
    std::uint64_t hash = 14695981039346656037ull;
    for (unsigned char c : text) { hash ^= c; hash *= 1099511628211ull; }
    return hash;
}
std::wstring cachePathFor(const std::string& accountId, const std::string& key) {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring root = (n > 0 && n < MAX_PATH) ? appData : L".";
    root += L"\\VRCClassic";
    CreateDirectoryW(root.c_str(), nullptr);
    root += L"\\Cache";
    CreateDirectoryW(root.c_str(), nullptr);
    wchar_t accountHash[32]{};
    swprintf_s(accountHash, L"%016llx", static_cast<unsigned long long>(fnv1a64(accountId)));
    std::wstring accountDir = root + L"\\" + accountHash;
    CreateDirectoryW(accountDir.c_str(), nullptr);
    wchar_t keyHash[32]{};
    swprintf_s(keyHash, L"%016llx.json", static_cast<unsigned long long>(fnv1a64(key)));
    return accountDir + L"\\" + keyHash;
}
std::string makeAccountViewCacheKey(const std::string& accountId, ViewKind view, const std::string& query,
                                     int pageIndex, int pageSize, const std::string& favoriteGroup) {
    return accountId + "|" + std::to_string(static_cast<int>(view)) + "|" +
        query + "|" + std::to_string(pageIndex) + "|" + std::to_string(pageSize) + "|" + favoriteGroup;
}
std::string makeViewCacheKey(ViewKind view, const std::string& query, int pageIndex, int pageSize,
                             const std::string& favoriteGroup) {
    return makeAccountViewCacheKey(gCurrentUser.str("id"), view, query, pageIndex, pageSize, favoriteGroup);
}
std::wstring cacheIndexPathFor(const std::string& accountId) {
    const std::wstring sample = cachePathFor(accountId, "index");
    const size_t slash = sample.find_last_of(L"\\/");
    return (slash == std::wstring::npos ? L"." : sample.substr(0, slash)) + L"\\index.txt";
}
bool parseCacheTaskKey(const std::string& key, CacheTask& task) {
    const size_t p1 = key.find('|');
    const size_t p2 = p1 == std::string::npos ? p1 : key.find('|', p1 + 1);
    if (p1 == std::string::npos || p2 == std::string::npos) return false;
    if (key.substr(p1 + 1, p2 - p1 - 1) == "detail") {
        const size_t p3 = key.find('|', p2 + 1);
        if (p3 == std::string::npos || p3 + 1 >= key.size()) return false;
        const int detailView = atoi(key.substr(p2 + 1, p3 - p2 - 1).c_str());
        if (detailView < static_cast<int>(ViewKind::Overview) || detailView > static_cast<int>(ViewKind::PrintsStickers)) return false;
        task.view = static_cast<ViewKind>(detailView);
        task.detail = true;
        task.detailId = key.substr(p3 + 1);
        return !task.detailId.empty();
    }
    const size_t pLast1 = key.rfind('|');
    const size_t pLast2 = pLast1 == std::string::npos ? pLast1 : key.rfind('|', pLast1 - 1);
    const size_t pLast3 = pLast2 == std::string::npos ? pLast2 : key.rfind('|', pLast2 - 1);
    if (p1 == std::string::npos || p2 == std::string::npos || pLast1 == std::string::npos ||
        pLast2 == std::string::npos || pLast3 == std::string::npos || p2 >= pLast3) return false;
    const int view = atoi(key.substr(p1 + 1, p2 - p1 - 1).c_str());
    if (view < static_cast<int>(ViewKind::Overview) || view > static_cast<int>(ViewKind::PrintsStickers)) return false;
    task.view = static_cast<ViewKind>(view);
    task.query = key.substr(p2 + 1, pLast3 - p2 - 1);
    task.pageIndex = std::max(0, atoi(key.substr(pLast3 + 1, pLast2 - pLast3 - 1).c_str()));
    task.pageSize = std::max(1, atoi(key.substr(pLast2 + 1, pLast1 - pLast2 - 1).c_str()));
    task.favoriteGroupName = key.substr(pLast1 + 1);
    return true;
}
void persistCacheCatalogLocked(const std::string& accountId) {
    FILE* file = nullptr;
    const std::wstring path = cacheIndexPathFor(accountId);
    if (_wfopen_s(&file, path.c_str(), L"wb") != 0 || !file) return;
    for (const auto& entry : gCacheCatalog) {
        if (fwrite(entry.first.data(), 1, entry.first.size(), file) != entry.first.size()) break;
        const char newline = '\n'; fwrite(&newline, 1, 1, file);
    }
    fflush(file); fclose(file);
}
void registerCacheTask(const std::string& accountId, const std::string& key) {
    if (accountId.empty() || key.empty()) return;
    CacheTask task;
    if (!parseCacheTaskKey(key, task)) return;
    std::lock_guard<std::mutex> guard(gCacheCatalogMutex);
    if (!gCacheCatalogAccountId.empty() && gCacheCatalogAccountId != accountId) return;
    if (gCacheCatalogAccountId.empty()) gCacheCatalogAccountId = accountId;
    const auto inserted = gCacheCatalog.emplace(key, task).second;
    if (inserted) persistCacheCatalogLocked(accountId);
}
void loadCacheCatalog(const std::string& accountId) {
    std::lock_guard<std::mutex> guard(gCacheCatalogMutex);
    gCacheCatalog.clear(); gCacheSweepCursor = 0; gCacheCatalogAccountId = accountId;
    FILE* file = nullptr;
    const std::wstring path = cacheIndexPathFor(accountId);
    if (_wfopen_s(&file, path.c_str(), L"rb") != 0 || !file) return;
    char line[32768]{};
    while (fgets(line, static_cast<int>(sizeof(line)), file)) {
        std::string key(line);
        while (!key.empty() && (key.back() == '\n' || key.back() == '\r')) key.pop_back();
        CacheTask task;
        if (parseCacheTaskKey(key, task)) gCacheCatalog.emplace(key, std::move(task));
    }
    fclose(file);
}
bool isPagedView(ViewKind view);

void seedDefaultCacheTasks(const std::string& accountId) {
    const int size = gPageSize > 0 ? gPageSize : 50;
    const ViewKind defaults[] = { ViewKind::Overview, ViewKind::Friends, ViewKind::OnlineFriends,
        ViewKind::WebOnlineFriends, ViewKind::Notifications, ViewKind::FavoriteFriends,
        ViewKind::FavoriteWorlds, ViewKind::FavoriteAvatars };
    for (ViewKind view : defaults) {
        const std::string key = makeViewCacheKey(view, std::string{}, 0, (isPagedView(view) ? size : 50), std::string{});
        registerCacheTask(accountId, key);
    }
}
void saveCachedResult(const std::string& accountId, const UiResult& result) {
    if (result.cacheKey.empty() || (result.kind != ResultKind::Rows && result.kind != ResultKind::FavoriteGroups && result.kind != ResultKind::Overview && result.kind != ResultKind::Detail)) return;
    {
        std::lock_guard<std::mutex> guard(gPageCacheMutex);
        gPageCache[result.cacheKey] = result;
    }
    Json envelope; Json::Object object;
    object["kind"] = jsonNumber(static_cast<int>(result.kind));
    object["message"] = jsonString(wideToUtf8(result.message));
    object["payload"] = result.json;
    object["hasNextPage"] = jsonBool(result.hasNextPage);
    object["pageIndex"] = jsonNumber(result.pageIndex);
    object["pageSize"] = jsonNumber(result.pageSize);
    object["totalPages"] = jsonNumber(result.totalPages);
    object["totalRecords"] = jsonNumber(result.totalRecords);
    envelope.value = std::move(object);
    const std::string bytes = serializeJson(envelope);
    const std::wstring path = cachePathFor(accountId, result.cacheKey);
    const std::wstring temp = path + L".tmp";
    FILE* file = nullptr;
    if (_wfopen_s(&file, temp.c_str(), L"wb") != 0 || !file) return;
    const size_t written = fwrite(bytes.data(), 1, bytes.size(), file);
    fflush(file); fclose(file);
    if (written == bytes.size()) {
        if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            registerCacheTask(accountId, result.cacheKey);
    } else DeleteFileW(temp.c_str());
}
bool readCachedResult(const std::string& accountId, const std::string& key, UiResult& result) {
    {
        std::lock_guard<std::mutex> guard(gPageCacheMutex);
        auto it = gPageCache.find(key);
        if (it != gPageCache.end()) { result = it->second; result.cacheKey = key; return true; }
    }
    const std::wstring path = cachePathFor(accountId, key);
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"rb") != 0 || !file) return false;
    if (fseek(file, 0, SEEK_END) != 0) { fclose(file); return false; }
    long size = ftell(file);
    if (size <= 0 || size > 16 * 1024 * 1024 || fseek(file, 0, SEEK_SET) != 0) { fclose(file); return false; }
    std::string bytes(static_cast<size_t>(size), '\0');
    const size_t read = fread(&bytes[0], 1, bytes.size(), file); fclose(file);
    if (read != bytes.size()) return false;
    Json envelope; std::string error;
    if (!JsonParser(bytes).parse(envelope, error)) return false;
    const Json* payload = envelope.get("payload");
    if (!payload) return false;
    const int kind = atoi(envelope.str("kind", "3").c_str());
    result = UiResult{static_cast<ResultKind>(kind)};
    result.json = *payload;
    result.message = utf8ToWide(envelope.str("message"));
    result.hasNextPage = envelope.str("hasNextPage") == "true";
    result.pageIndex = atoi(envelope.str("pageIndex", "0").c_str());
    result.pageSize = atoi(envelope.str("pageSize", "50").c_str());
    result.totalPages = atoi(envelope.str("totalPages", "-1").c_str());
    result.totalRecords = atoi(envelope.str("totalRecords", "-1").c_str());
    result.cacheKey = key;
    {
        std::lock_guard<std::mutex> guard(gPageCacheMutex);
        gPageCache[key] = result;
    }
    return true;
}
void invalidateCacheKey(const std::string& accountId, const std::string& key) {
    if (key.empty()) return;
    { std::lock_guard<std::mutex> guard(gPageCacheMutex); gPageCache.erase(key); }
    DeleteFileW(cachePathFor(accountId, key).c_str());
}
void invalidateAccountMemoryCache() {
    std::lock_guard<std::mutex> guard(gPageCacheMutex);
    gPageCache.clear();
}
void invalidateAllAccountCaches(const std::string& accountId) {
    {
        std::lock_guard<std::mutex> guard(gPageCacheMutex);
        gPageCache.clear();
    }
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring dir = (n > 0 && n < MAX_PATH) ? appData : L".";
    dir += L"\\VRCClassic\\Cache";
    wchar_t accountHash[32]{};
    swprintf_s(accountHash, L"%016llx", static_cast<unsigned long long>(fnv1a64(accountId)));
    dir += L"\\" + std::wstring(accountHash);
    WIN32_FIND_DATAW fd{};
    HANDLE find = FindFirstFileW((dir + L"\\*.json").c_str(), &fd);
    if (find != INVALID_HANDLE_VALUE) {
        do { if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) DeleteFileW((dir + L"\\" + fd.cFileName).c_str()); }
        while (FindNextFileW(find, &fd));
        FindClose(find);
    }
}
std::wstring uiText(const std::wstring& source) {
    if (gUiLanguage == 0 || source.empty()) return source;
    using T = std::array<const wchar_t*, 3>; // Japanese, Korean, English
    static const std::map<std::wstring, T> table = {
        {L"檔案(&F)", {L"ファイル(&F)", L"파일(&F)", L"File (&F)"}},
        {L"檢視(&V)", {L"表示(&V)", L"보기(&V)", L"View (&V)"}},
        {L"設定(&S)", {L"設定(&S)", L"설정(&S)", L"Settings (&S)"}},
        {L"說明(&H)", {L"ヘルプ(&H)", L"도움말(&H)", L"Help (&H)"}},
        {L"登入...", {L"ログイン…", L"로그인…", L"Log in…"}},
        {L"登出／切換帳戶", {L"ログアウト／アカウント切替", L"로그아웃／계정 전환", L"Log out / Switch account"}},
        {L"結束", {L"終了", L"종료", L"Exit"}},
        {L"重新整理\tF5", {L"更新\tF5", L"새로 고침\tF5", L"Refresh\tF5"}},
        {L"開啟程式設定…", {L"アプリ設定を開く…", L"프로그램 설정 열기…", L"Open settings…"}},
        {L"關於 VRC Classic", {L"VRC Classic について", L"VRC Classic 정보", L"About VRC Classic"}},
        {L"VRChat API 使用說明", {L"VRChat API の利用について", L"VRChat API 사용 안내", L"VRChat API usage notes"}},
        {L"賬戶資訊", {L"アカウント情報", L"계정 정보", L"Account"}},
        {L"社交", {L"ソーシャル", L"소셜", L"Social"}},
        {L"資訊與動態", {L"フレンドのアクティビティ", L"친구 활동", L"Friend Activity"}},
        {L"好友的位置", {L"フレンドの現在地", L"친구 위치", L"Friend Locations"}},
        {L"VRChat 線上", {L"VRChat オンライン", L"VRChat 온라인", L"VRChat Online"}},
        {L"WEB 線上", {L"Web オンライン", L"웹 온라인", L"Online on Web"}},
        {L"所有好友", {L"すべてのフレンド", L"모든 친구", L"All Friends"}},
        {L"收藏好友", {L"お気に入りのフレンド", L"즐겨찾기한 친구", L"Favorite Friends"}},
        {L"資源管理", {L"アセット管理", L"리소스 관리", L"Resources"}},
        {L"收藏世界", {L"お気に入りのワールド", L"즐겨찾기한 월드", L"Favorite Worlds"}},
        {L"收藏模型／Avatar", {L"お気に入りのアバター", L"즐겨찾기한 아바타", L"Favorite Avatars"}},
        {L"上傳的模型", {L"アップロード済みアバター", L"업로드한 아바타", L"Uploaded Avatars"}},
        {L"上傳的世界", {L"アップロード済みワールド", L"업로드한 월드", L"Uploaded Worlds"}},
        {L"拍立得與貼圖管理", {L"ポラロイド／ステッカー管理", L"폴라로이드 및 스티커 관리", L"Polaroids & Stickers"}},
        {L"使用者搜尋", {L"ユーザー検索", L"사용자 검색", L"User Search"}},
        {L"世界搜尋", {L"ワールド検索", L"월드 검색", L"World Search"}},
        {L"項目", {L"項目", L"항목", L"Item"}},
        {L"好友", {L"フレンド", L"친구", L"Friend"}},
        {L"在線狀態", {L"オンライン状態", L"온라인 상태", L"Presence"}},
        {L"社交狀態", {L"ソーシャル状態", L"소셜 상태", L"Social Status"}},
        {L"狀態訊息", {L"ステータスメッセージ", L"상태 메시지", L"Status Message"}},
        {L"目前位置", {L"現在地", L"현재 위치", L"Current Location"}},
        {L"平台", {L"プラットフォーム", L"플랫폼", L"Platform"}},
        {L"狀態燈", {L"状態ランプ", L"상태 표시등", L"Status Light"}},
        {L"狀態", {L"状態", L"상태", L"Status"}},
        {L"所在房間", {L"参加中のインスタンス", L"참여 중인 인스턴스", L"Current Instance"}},
        {L"在此房間時間", {L"このインスタンスでの滞在時間", L"이 인스턴스에 머문 시간", L"Time in Instance"}},
        {L"親密值（本機）", {L"親密度（ローカル）", L"친밀도(로컬)", L"Affinity (Local)"}},
        {L"使用者 ID", {L"ユーザー ID", L"사용자 ID", L"User ID"}},
        {L"世界", {L"ワールド", L"월드", L"World"}},
        {L"作者", {L"作者", L"제작자", L"Author"}},
        {L"容量", {L"最大人数", L"정원", L"Capacity"}},
        {L"通知類型", {L"通知の種類", L"알림 유형", L"Notification Type"}},
        {L"寄件者", {L"送信者", L"보낸 사람", L"Sender"}},
        {L"時間", {L"日時", L"시간", L"Time"}},
        {L"內容", {L"内容", L"내용", L"Content"}},
        {L"目標", {L"対象", L"대상", L"Target"}},
        {L"讀取狀態", {L"既読状態", L"읽음 상태", L"Read State"}},
        {L"使用語言", {L"使用言語", L"사용 언어", L"Languages"}},
        {L"啟用背景自動更新", {L"バックグラウンド自動更新を有効にする", L"백그라운드 자동 새로 고침 사용", L"Enable background refresh"}},
        {L"最小化時收至通知區域（未勾選則留在工作列）", {L"最小化時に通知領域へ格納（オフならタスクバーに表示）", L"최소화 시 알림 영역으로 보내기(끄면 작업 표시줄에 표시)", L"Minimize to notification area (otherwise keep on taskbar)"}},
        {L"按下關閉視窗時最小化至通知區域（未勾選則退出）", {L"閉じるボタンで通知領域へ格納（オフなら終了）", L"닫기 버튼을 누르면 알림 영역으로 보내기(끄면 종료)", L"Close button minimizes to tray (otherwise exit)"}},
        {L"跟隨目前 Windows 使用者自動啟動", {L"現在の Windows ユーザーで自動起動", L"현재 Windows 사용자로 자동 시작", L"Start with the current Windows user"}},
        {L"語言：", {L"言語：", L"언어:", L"Language:"}},
        {L"依照 Windows 系統語言（自動）", {L"Windows の表示言語に従う（自動）", L"Windows 표시 언어 따르기(자동)", L"Follow Windows display language (automatic)"}},
        {L"繁體中文", {L"繁體中文", L"번체 중국어", L"Traditional Chinese"}},
        {L"日本語", {L"日本語", L"일본어", L"Japanese"}},
        {L"한국어", {L"韓国語", L"한국어", L"Korean"}},
        {L"English", {L"英語", L"영어", L"English"}},
        {L"一般", {L"一般", L"일반", L"General"}},
        {L"連線", {L"接続", L"연결", L"Connection"}},
        {L"外觀與圖片", {L"外観と画像", L"모양 및 이미지", L"Appearance & Images"}},
        {L"清單與操作", {L"リストと操作", L"목록 및 작업", L"Lists & Actions"}},
        {L"通知與歷史", {L"通知と履歴", L"알림 및 기록", L"Notifications & History"}},
        {L"HTTP／HTTPS Proxy 設定…", {L"HTTP／HTTPS プロキシ設定…", L"HTTP／HTTPS 프록시 설정…", L"HTTP/HTTPS proxy settings…"}},
        {L"好友資料卡與世界資訊卡顯示世界封面", {L"フレンド／ワールド情報カードにワールド画像を表示", L"친구 및 월드 정보 카드에 월드 커버 표시", L"Show world covers in friend and world cards"}},
        {L"好友資料卡顯示群組封面", {L"フレンド情報カードにグループ画像を表示", L"친구 카드에 그룹 커버 표시", L"Show group covers in friend cards"}},
        {L"好友的位置顯示房間封面", {L"フレンドの居場所にルーム画像を表示", L"친구 위치에 방 커버 표시", L"Show room covers in Friend Locations"}},
        {L"拍立得與貼圖管理顯示預覽（預設開啟）", {L"ポラロイド／ステッカーのプレビューを表示（初期設定：オン）", L"폴라로이드 및 스티커 미리 보기 표시(기본 켜짐)", L"Show Polaroid and sticker previews (on by default)"}},
        {L"收藏／上傳的世界與模型顯示小縮圖（預設關閉）", {L"お気に入り／アップロード済みワールドとアバターにサムネイルを表示（初期設定：オフ）", L"즐겨찾기/업로드한 월드 및 아바타에 작은 미리 보기 표시(기본 꺼짐)", L"Show thumbnails for favorite/uploaded worlds and avatars (off by default)"}},
        {L"好友清單在名稱前顯示背景／頭像縮圖（預設關閉）", {L"フレンド一覧で名前の前に背景／アバター画像を表示（初期設定：オフ）", L"친구 목록 이름 앞에 배경/아바타 미리 보기 표시(기본 꺼짐)", L"Show banner/avatar thumbnails before friend names (off by default)"}},
        {L"啟用獨立圖片快取（不影響 JSON／資料快取）", {L"画像専用キャッシュを有効にする（JSON／データキャッシュには影響しません）", L"별도 이미지 캐시 사용(JSON/데이터 캐시에는 영향 없음)", L"Enable a separate image cache (does not affect JSON/data cache)"}},
        {L"登入 VRChat", {L"VRChat にログイン", L"VRChat 로그인", L"Log in to VRChat"}},
        {L"記住帳號", {L"アカウントを記憶", L"계정 기억", L"Remember account"}},
        {L"記住密碼", {L"パスワードを記憶", L"비밀번호 기억", L"Remember password"}},
        {L"搜尋", {L"検索", L"검색", L"Search"}},
        {L"重新整理", {L"更新", L"새로 고침", L"Refresh"}},
        {L"上傳…", {L"アップロード…", L"업로드…", L"Upload…"}},
        {L"上移", {L"上へ", L"위로", L"Move up"}},
        {L"下移", {L"下へ", L"아래로", L"Move down"}},
        {L"上一頁", {L"前のページ", L"이전 페이지", L"Previous"}},
        {L"下一頁", {L"次のページ", L"다음 페이지", L"Next"}},
        {L"跳轉", {L"移動", L"이동", L"Go"}},
        {L"回跳轉前", {L"移動前に戻る", L"이동 전으로", L"Back"}},
        {L"▼ 折疊", {L"▼ 折りたたむ", L"▼ 접기", L"▼ Collapse"}},
        {L"▶ 展開", {L"▶ 展開", L"▶ 펼치기", L"▶ Expand"}},
        {L"VRC Classic — 程式設定", {L"VRC Classic — アプリ設定", L"VRC Classic — 프로그램 설정", L"VRC Classic — Settings"}},
        {L"取消", {L"キャンセル", L"취소", L"Cancel"}},
        {L"確定", {L"OK", L"확인", L"OK"}},
        {L"驗證", {L"確認", L"인증", L"Verify"}},
        {L"拍立得", {L"ポラロイド", L"폴라로이드", L"Polaroid"}},
        {L"拍立德", {L"ポラロイド", L"폴라로이드", L"Polaroid"}},
        {L"貼圖", {L"ステッカー", L"스티커", L"Sticker"}},
        {L"全部項目", {L"すべて", L"전체", L"All items"}},
        {L"全部活動", {L"すべてのアクティビティ", L"모든 활동", L"All activity"}},
        {L"上線／離線", {L"オンライン／オフライン", L"온라인／오프라인", L"Online / Offline"}},
        {L"世界／房間", {L"ワールド／ルーム", L"월드／방", L"World / Room"}},
        {L"顯示名稱", {L"表示名", L"표시 이름", L"Display Name"}},
        {L"名稱 A → Z", {L"名前 A → Z", L"이름 A → Z", L"Name A → Z"}},
        {L"位置 A → Z", {L"場所 A → Z", L"위치 A → Z", L"Location A → Z"}},
        {L"平台 A → Z", {L"プラットフォーム A → Z", L"플랫폼 A → Z", L"Platform A → Z"}},
        {L"狀態：線上優先", {L"状態：オンライン優先", L"상태: 온라인 우선", L"Status: Online first"}},
        {L"房間名稱 A → Z", {L"ルーム名 A → Z", L"방 이름 A → Z", L"Room name A → Z"}},
        {L"房間好友數量 ↓", {L"ルーム内フレンド数 ↓", L"방 안의 친구 수 ↓", L"Friends in room ↓"}},
        {L"平均親密值 ↓", {L"平均親密度 ↓", L"평균 친밀도 ↓", L"Average affinity ↓"}},
        {L"就緒。請先登入 VRChat。", {L"準備完了。まずは VRChat にログインしてくださいね。", L"준비 완료! 먼저 VRChat에 로그인해 주세요.", L"Ready! Please log in to VRChat first."}},
        {L"語言偏好已儲存。請重新啟動 VRC Classic，完整套用新語言。\n\n第一次啟動時會依照 Windows 顯示語言自動選擇。 ", {L"言語設定を保存しました。すべて反映するには VRC Classic を再起動してくださいね。\n\n初回起動時は Windows の表示言語が自動で選ばれます。", L"언어 설정을 저장했어요! 모두 적용하려면 VRC Classic을 다시 시작해 주세요.\n\n처음 실행할 때는 Windows 표시 언어를 자동으로 선택해요.", L"Language preference saved! Restart VRC Classic to apply it everywhere.\n\nOn first launch, the Windows display language is selected automatically."}},
        {L"群組名稱", {L"グループ名", L"그룹 이름", L"Group Name"}},
        {L"短代碼", {L"短縮コード", L"짧은 코드", L"Short Code"}},
        {L"成員數", {L"メンバー数", L"멤버 수", L"Members"}},
        {L"線上成員", {L"オンラインメンバー", L"온라인 멤버", L"Online Members"}},
        {L"隱私設定", {L"プライバシー設定", L"개인정보 설정", L"Privacy"}},
        {L"擁有者", {L"所有者", L"소유자", L"Owner"}},
        {L"目前加入狀態", {L"現在の参加状態", L"현재 가입 상태", L"Membership"}},
        {L"簡介", {L"自己紹介", L"소개", L"Description"}},
        {L"規則", {L"ルール", L"규칙", L"Rules"}},
        {L"房間名稱", {L"インスタンス名", L"인스턴스 이름", L"Instance Name"}},
        {L"房間類型", {L"インスタンスの種類", L"인스턴스 유형", L"Instance Type"}},
        {L"區域", {L"リージョン", L"지역", L"Region"}},
        {L"目前人數", {L"現在の人数", L"현재 인원", L"Current Members"}},
        {L"最大容量", {L"最大収容人数", L"최대 수용 인원", L"Maximum Capacity"}},
        {L"是否已滿", {L"満員かどうか", L"정원 초과 여부", L"Full"}},
        {L"是否允許請求邀請", {L"招待リクエストの可否", L"초대 요청 허용 여부", L"Invite Requests Allowed"}},
        {L"是否啟用排隊", {L"待機列の有効／無効", L"대기열 사용 여부", L"Queue Enabled"}},
        {L"是否永久房間", {L"永続ルームかどうか", L"영구 방 여부", L"Persistent Room"}},
        {L"房主名稱", {L"ルームオーナー", L"방장 이름", L"Room Owner"}},
        {L"房主類型", {L"オーナーの種類", L"방장 유형", L"Owner Type"}},
        {L"房主簡介／群組描述", {L"オーナーの紹介／グループ説明", L"방장 소개 / 그룹 설명", L"Owner Bio / Group Description"}},
        {L"世界作者", {L"ワールド作者", L"월드 제작자", L"World Author"}},
        {L"世界容量", {L"ワールド収容人数", L"월드 정원", L"World Capacity"}},
        {L"世界簡介", {L"ワールド説明", L"월드 설명", L"World Description"}},
        {L"世界名稱", {L"ワールド名", L"월드 이름", L"World Name"}},
        {L"建議容量", {L"推奨収容人数", L"권장 정원", L"Recommended Capacity"}},
        {L"目前公開人數", {L"現在の公開人数", L"현재 공개 인원", L"Current Public Count"}},
        {L"收藏數", {L"お気に入り数", L"즐겨찾기 수", L"Favorites"}},
        {L"造訪數", {L"訪問数", L"방문 수", L"Visits"}},
        {L"發布狀態", {L"公開状態", L"공개 상태", L"Release Status"}},
        {L"標籤", {L"タグ", L"태그", L"Tags"}},
        {L"公開房間", {L"公開インスタンス", L"공개 인스턴스", L"Public Instance"}},
        {L"使用者名稱", {L"ユーザー名", L"사용자 이름", L"Username"}},
        {L"好友關係", {L"フレンド関係", L"친구 관계", L"Friendship"}},
        {L"親密值", {L"親密度", L"친밀도", L"Affinity"}},
        {L"線上狀態", {L"オンライン状態", L"온라인 상태", L"Presence"}},
        {L"Photon 區域", {L"Photon リージョン", L"Photon 지역", L"Photon Region"}},
        {L"房間人數", {L"インスタンス内の人数", L"인스턴스 인원", L"Instance Population"}},
        {L"房間容量", {L"インスタンス収容人数", L"인스턴스 정원", L"Instance Capacity"}},
        {L"可否請求邀請", {L"招待リクエストの可否", L"초대 요청 가능 여부", L"Can Request Invite"}},
        {L"房間詳細資訊", {L"ルーム詳細", L"방 상세 정보", L"Room Details"}},
        {L"加入 VRChat", {L"VRChat 登録日", L"VRChat 가입일", L"Joined VRChat"}},
        {L"最後登入", {L"最終ログイン", L"마지막 로그인", L"Last Login"}},
        {L"稱謂", {L"代名詞", L"호칭", L"Pronouns"}},
        {L"Discord ID", {L"Discord ID", L"Discord ID", L"Discord ID"}},
        {L"Avatar ID", {L"アバター ID", L"아바타 ID", L"Avatar ID"}},
        {L"模型簡介", {L"アバター説明", L"아바타 설명", L"Avatar Description"}},
        {L"目前 Avatar", {L"現在のアバター", L"현재 아바타", L"Current Avatar"}},
        {L"目前代表群組", {L"現在の代表グループ", L"현재 대표 그룹", L"Represented Group"}},
        {L"是否可加入", {L"参加可能", L"참가 가능 여부", L"Joinable"}},
        {L"更新時間", {L"更新日時", L"업데이트 시간", L"Updated"}},
        {L"帳戶基本資料", {L"アカウント基本情報", L"계정 기본 정보", L"Account Basics"}},
        {L"目前狀態與位置", {L"現在の状態と場所", L"현재 상태 및 위치", L"Current Status & Location"}},
        {L"個人資料", {L"プロフィール", L"프로필", L"Profile"}},
        {L"目前代表的群組（雙擊開啟）", {L"現在代表しているグループ（ダブルクリックで開く）", L"현재 대표 그룹(두 번 클릭하여 열기)", L"Represented Group (double-click to open)"}},
        {L"已加入的公開群組", {L"参加中の公開グループ", L"가입한 공개 그룹", L"Joined Public Groups"}},
        {L"群組資料", {L"グループ情報", L"그룹 정보", L"Group Information"}},
        {L"群組簡介", {L"グループ説明", L"그룹 소개", L"Group Description"}},
        {L"群組規則", {L"グループルール", L"그룹 규칙", L"Group Rules"}},
        {L"房間資訊", {L"インスタンス情報", L"인스턴스 정보", L"Instance Information"}},
        {L"房主資訊", {L"インスタンスオーナー情報", L"인스턴스 소유자 정보", L"Instance Owner Information"}},
        {L"世界資訊", {L"ワールド情報", L"월드 정보", L"World Information"}},
        {L"世界資料", {L"ワールド詳細", L"월드 상세 정보", L"World Details"}},
        {L"可用公開房間", {L"利用可能な公開ルーム", L"이용 가능한 공개 방", L"Available Public Rooms"}},
        {L"基本資料", {L"基本情報", L"기본 정보", L"Basic Information"}},
        {L"目前狀態", {L"現在の状態", L"현재 상태", L"Current Status"}},
        {L"所在房間資訊", {L"参加中のインスタンス情報", L"참여 중인 인스턴스 정보", L"Current Instance Information"}},
        {L"VRChat 帳戶資料", {L"VRChat アカウント情報", L"VRChat 계정 정보", L"VRChat Account"}},
        {L"個人簡介", {L"自己紹介", L"자기소개", L"Bio"}},
        {L"目前世界", {L"現在のワールド", L"현재 월드", L"Current World"}},
        {L"未登入", {L"未ログイン", L"로그인되지 않음", L"Not logged in"}},
        {L"Email 驗證碼：", {L"メール認証コード：", L"이메일 인증 코드:", L"Email code:"}},
        {L"排序：", {L"並べ替え：", L"정렬:", L"Sort:"}},
        {L"類型：", {L"種類：", L"유형:", L"Type:"}},
        {L"篩選：", {L"絞り込み：", L"필터:", L"Filter:"}},
        {L"每頁：", {L"ページ件数：", L"페이지당:", L"Per page:"}},
        {L"第 1 / ? 頁", {L"1 / ? ページ", L"1 / ? 페이지", L"Page 1 / ?"}},
        {L"相關世界", {L"関連ワールド", L"관련 월드", L"Related World"}},
        {L"項目 ID", {L"項目 ID", L"항목 ID", L"Item ID"}},
        {L"拍立得／貼圖", {L"ポラロイド／ステッカー", L"폴라로이드 / 스티커", L"Polaroids / Stickers"}},
        {L"類型", {L"種類", L"유형", L"Type"}},
        {L"已上傳 Avatar", {L"アップロード済みアバター", L"업로드한 아바타", L"Uploaded Avatar"}},
        {L"已上傳世界", {L"アップロード済みワールド", L"업로드한 월드", L"Uploaded World"}},
        {L"通知 ID", {L"通知 ID", L"알림 ID", L"Notification ID"}},
        {L"世界 ID", {L"ワールド ID", L"월드 ID", L"World ID"}},
        {L"背景圖片預覽", {L"背景画像プレビュー", L"배경 이미지 미리 보기", L"Banner Preview"}},
        {L"目前世界縮圖預覽", {L"現在のワールド画像プレビュー", L"현재 월드 미리 보기", L"Current World Preview"}},
        {L"目前 Avatar 圖片預覽", {L"現在のアバター画像プレビュー", L"현재 아바타 미리 보기", L"Current Avatar Preview"}},
        {L"頭像圖片預覽", {L"プロフィール画像プレビュー", L"프로필 이미지 미리 보기", L"Profile Picture Preview"}},
        {L"圖片快取最大容量：", {L"画像キャッシュの最大容量：", L"이미지 캐시 최대 용량:", L"Maximum image cache size:"}},
        {L"500 MB", {L"500 MB", L"500 MB", L"500 MB"}},
        {L"1 GB", {L"1 GB", L"1 GB", L"1 GB"}},
        {L"2 GB", {L"2 GB", L"2 GB", L"2 GB"}},
        {L"5 GB", {L"5 GB", L"5 GB", L"5 GB"}},
        {L"10 GB", {L"10 GB", L"10 GB", L"10 GB"}},
        {L"無限制（需確認）", {L"無制限（要確認）", L"무제한(확인 필요)", L"Unlimited (confirmation required)"}},
        {L"自訂順序", {L"カスタム順", L"사용자 지정 순서", L"Custom order"}},
        {L"查看房間資訊", {L"ルーム情報を表示", L"방 정보 보기", L"View room details"}},
        {L"查看世界資訊", {L"ワールド情報を表示", L"월드 정보 보기", L"View world details"}},
        {L"查看世界資料", {L"ワールド情報を表示", L"월드 정보 보기", L"View world details"}},
        {L"複製房間 ID（Instance）", {L"インスタンス ID をコピー", L"인스턴스 ID 복사", L"Copy instance ID"}},
        {L"請先登入 VRChat，再啟動 TC。TC 身分會依 VRChat 帳戶分開保存。", {L"TC を起動する前に VRChat にログインしてください。TC の ID とデータは VRChat アカウントごとに分けて保存されます。", L"TC를 실행하기 전에 VRChat에 로그인해 주세요. TC ID와 데이터는 VRChat 계정별로 따로 저장돼요.", L"Log in to VRChat before starting TC. TC identity and data are stored separately for each VRChat account."}},
        {L"複製完整房間 ID", {L"ルーム ID をコピー", L"전체 방 ID 복사", L"Copy full room ID"}},
        {L"收藏／管理此世界收藏夾…", {L"このワールドのお気に入りを管理…", L"이 월드의 즐겨찾기 관리…", L"Manage this world's favorites…"}},
        {L"邀請自己到此房間", {L"自分をこのルームに招待", L"나를 이 방으로 초대", L"Invite myself to this room"}},
        {L"邀請好友到此房間", {L"フレンドをこのルームに招待", L"친구를 이 방으로 초대", L"Invite a friend to this room"}},
        {L"在 VRChat 中開啟此房間", {L"VRChat でこのルームを開く", L"VRChat에서 이 방 열기", L"Open this room in VRChat"}},
        {L"複製圖片 URL", {L"画像 URL をコピー", L"이미지 URL 복사", L"Copy image URL"}},
        {L"另存圖片…", {L"画像を別名で保存…", L"이미지 다른 이름으로 저장…", L"Save image as…"}},
        {L"查看個人資料", {L"プロフィールを表示", L"프로필 보기", L"View profile"}},
        {L"收藏／管理收藏夾…", {L"お気に入りフォルダーを管理…", L"즐겨찾기 폴더 관리…", L"Manage favorites…"}},
        {L"請求邀請加入對方世界", {L"招待をリクエスト", L"참가 요청", L"Request to join their instance"}},
        {L"邀請對方加入我的世界", {L"自分のワールドに招待", L"내 월드로 초대", L"Invite them to my world"}},
        {L"Boop", {L"Boopを送る", L"콕찌르기", L"Send a Boop"}},
        {L"Boop（需好友關係）", {L"Boopを送る（フレンド限定）", L"콕찌르기(친구 전용)", L"Send a Boop (friends only)"}},
        {L"解除好友…", {L"フレンド解除…", L"친구 삭제…", L"Remove friend…"}},
        {L"加入黑名單…", {L"ブロック…", L"차단…", L"Block…"}},
        {L"加入好友", {L"フレンドに追加", L"친구 추가", L"Add friend"}},
        {L"請求邀請（需好友關係）", {L"招待をリクエスト（フレンド限定）", L"초대 요청(친구 전용)", L"Request an invite (friends only)"}},
        {L"發送世界邀請（需好友關係）", {L"ワールドに招待（フレンド限定）", L"월드 초대 보내기(친구 전용)", L"Invite to my world (friends only)"}},
        {L"取消收藏", {L"お気に入りを解除", L"즐겨찾기 해제", L"Remove from favorites"}},
        {L"尚未收藏此世界", {L"このワールドはまだお気に入りに登録されていません", L"아직 즐겨찾기한 월드가 아닙니다", L"This world is not in your favorites"}},
        {L"複製世界 ID", {L"ワールド ID をコピー", L"월드 ID 복사", L"Copy world ID"}},
        {L"收藏紀錄：未附帶", {L"お気に入り情報：なし", L"즐겨찾기 정보 없음", L"Favorite record: none"}},
        {L"收藏管理", {L"お気に入りを管理", L"즐겨찾기 관리", L"Favorite management"}},
        {L"複製分享連結", {L"共有リンクをコピー", L"공유 링크 복사", L"Copy share link"}},
        {L"取消收藏…", {L"お気に入りを解除…", L"즐겨찾기 해제…", L"Remove favorite…"}},
        {L"尚未收藏此好友", {L"このフレンドはまだお気に入りに登録されていません", L"아직 즐겨찾기한 친구가 아닙니다", L"This friend is not in your favorites"}},
        {L"複製使用者 ID", {L"ユーザー ID をコピー", L"사용자 ID 복사", L"Copy user ID"}},
        {L"設定為公開…", {L"公開に設定…", L"공개로 설정…", L"Set public…"}},
        {L"設定為私人…", {L"非公開に設定…", L"비공개로 설정…", L"Set private…"}},
        {L"刪除此 Avatar…", {L"このアバターを削除…", L"이 아바타 삭제…", L"Delete this avatar…"}},
        {L"開啟圖片預覽", {L"画像をプレビュー", L"이미지 미리 보기", L"Preview image"}},
        {L"前往 VRChat 官方上傳頁面…", {L"VRChat 公式アップロードページを開く…", L"VRChat 공식 업로드 페이지 열기…", L"Open VRChat's upload page…"}},
        {L"查看通知詳細資訊…", {L"通知の詳細を表示…", L"알림 세부 정보 보기…", L"View notification details…"}},
        {L"查看傳送人個人資料", {L"送信者のプロフィールを表示", L"보낸 사람 프로필 보기", L"View sender profile"}},
        {L"查看被邀請世界資料", {L"招待されたワールドの情報を表示", L"초대된 월드 정보 보기", L"View invited world details"}},
        {L"接受好友請求", {L"フレンド申請を承認", L"친구 요청 수락", L"Accept friend request"}},
        {L"拒絕好友請求…", {L"フレンド申請を拒否…", L"친구 요청 거절…", L"Decline friend request…"}},
        {L"加入邀請的世界", {L"招待されたワールドに参加", L"초대받은 월드 참가", L"Join invited world"}},
        {L"向寄件者發送目前世界邀請", {L"送信者を現在のワールドに招待", L"보낸 사람을 현재 월드로 초대", L"Invite sender to my current world"}},
        {L"伺服器提供的回應選項：", {L"サーバーから提供された返信オプション：", L"서버에서 제공한 응답 옵션:", L"Server-provided response options:"}},
        {L"回覆世界邀請", {L"ワールド招待に返信", L"월드 초대에 답장", L"Reply to world invite"}},
        {L"回覆邀請請求", {L"招待リクエストに返信", L"초대 요청에 답장", L"Reply to invite request"}},
        {L"回覆選項", {L"返信オプション", L"답장 옵션", L"Reply option"}},
        {L"標記為已讀", {L"既読にする", L"읽음으로 표시", L"Mark as read"}},
        {L"刪除通知", {L"通知を削除", L"알림 삭제", L"Delete notification"}},
        {L"隱藏通知", {L"通知を非表示", L"알림 숨기기", L"Hide notification"}},
        {L"複製此欄位內容", {L"この項目の内容をコピー", L"이 항목 내용 복사", L"Copy this field's value"}},
        {L"在 VRChat 網站修改此欄位…", {L"VRChat のウェブサイトでこの項目を編集…", L"VRChat 웹사이트에서 이 항목 수정…", L"Edit this field on the VRChat website…"}},
        {L"開啟 VRC Classic", {L"VRC Classic を開く", L"VRC Classic 열기", L"Open VRC Classic"}},
        {L"結束 VRC Classic", {L"VRC Classic を終了", L"VRC Classic 종료", L"Exit VRC Classic"}},
        {L"連線方式：", {L"接続方法：", L"연결 방식:", L"Connection method:"}},
        {L"直接連線（不使用 Proxy）", {L"直接接続（プロキシを使用しない）", L"직접 연결(프록시 사용 안 함)", L"Connect directly (no proxy)"}},
        {L"使用 Windows WinHTTP 系統 Proxy", {L"Windows WinHTTP のシステムプロキシを使用", L"Windows WinHTTP 시스템 프록시 사용", L"Use the Windows WinHTTP system proxy"}},
        {L"手動 HTTP Proxy（同時轉送 HTTPS）", {L"HTTP プロキシを手動設定（HTTPS も中継）", L"HTTP 프록시 수동 설정(HTTPS도 터널링)", L"Manual HTTP proxy (tunnel HTTPS too)"}},
        {L"Proxy 位址：", {L"プロキシアドレス：", L"프록시 주소:", L"Proxy address:"}},
        {L"略過 Proxy 的主機：", {L"プロキシを経由しないホスト：", L"프록시 우회 호스트:", L"Proxy bypass hosts:"}},
        {L"Proxy 使用者名稱：", {L"プロキシのユーザー名：", L"프록시 사용자 이름:", L"Proxy username:"}},
        {L"Proxy 密碼：", {L"プロキシのパスワード：", L"프록시 비밀번호:", L"Proxy password:"}},
        {L"手動位址可填 proxy.example.com:8080 或 http://proxy.example.com:8080。HTTPS 網址也會經由此 HTTP Proxy 的 CONNECT 通道傳送。\r\n系統 Proxy 使用 Windows WinHTTP 設定（可用 netsh winhttp show proxy 檢查），不會自動讀取 IE 個人 Proxy。\r\n密碼保存在 Windows 認證管理員；清空使用者名稱可移除已保存的 Proxy 認證。", {L"手動設定時，請輸入 proxy.example.com:8080 或 http://proxy.example.com:8080。HTTPS 通信も、この HTTP プロキシの CONNECT トンネル経由で転送されます。\r\nシステムプロキシには Windows WinHTTP の設定が使われます（netsh winhttp show proxy で確認できます）。Internet Explorer のユーザー別プロキシ設定は引き継がれません。\r\nパスワードは Windows 資格情報マネージャーに保存されます。ユーザー名を空にすると、保存済みのプロキシ認証情報を削除します。", L"수동 주소에는 proxy.example.com:8080 또는 http://proxy.example.com:8080 형식으로 입력하세요. HTTPS 트래픽도 이 HTTP 프록시의 CONNECT 터널을 통해 전달됩니다.\r\n시스템 프록시는 Windows WinHTTP 설정을 사용합니다(netsh winhttp show proxy로 확인할 수 있음). Internet Explorer의 사용자별 프록시 설정은 가져오지 않습니다.\r\n비밀번호는 Windows 자격 증명 관리자에 저장됩니다. 사용자 이름을 비우면 저장된 프록시 인증 정보가 삭제됩니다.", L"For manual mode, enter proxy.example.com:8080 or http://proxy.example.com:8080. HTTPS traffic is tunneled through this HTTP proxy using CONNECT.\r\nSystem proxy uses Windows WinHTTP settings (check with netsh winhttp show proxy); it does not inherit Internet Explorer's per-user proxy settings.\r\nThe password is stored in Windows Credential Manager. Clear the username to remove saved proxy credentials."}},
        {L"請選擇連線方式。", {L"接続方法を選択してください。", L"연결 방식을 선택하세요.", L"Select a connection method."}},
        {L"Proxy 位址格式不正確。請輸入 host:port 或 http://host:port；不支援在位址中加入路徑、驗證資料或 HTTPS Proxy 協定。", {L"プロキシアドレスの形式が正しくありません。host:port または http://host:port を入力してください。パス、認証情報、HTTPS プロキシ URL は指定できません。", L"프록시 주소 형식이 올바르지 않습니다. host:port 또는 http://host:port 형식으로 입력하세요. 경로, 인증 정보 또는 HTTPS 프록시 주소는 지원하지 않습니다.", L"Invalid proxy address. Enter host:port or http://host:port. Paths, embedded credentials, and HTTPS proxy URLs are not supported."}},
        {L"無法將 Proxy 密碼保存到 Windows 認證管理員。請檢查認證管理員服務與權限。", {L"プロキシのパスワードを Windows 資格情報マネージャーに保存できません。資格情報マネージャーのサービスとアクセス権を確認してください。", L"프록시 비밀번호를 Windows 자격 증명 관리자에 저장할 수 없습니다. 관련 서비스와 권한을 확인하세요.", L"Could not save the proxy password to Windows Credential Manager. Check the service and your permissions."}},
        {L"Proxy 設定已保存；新的 API、通知與圖片連線都會套用此設定。正在執行中的要求不會中途切換。", {L"プロキシ設定を保存しました。以後の API・通知・画像通信に適用されます。実行中のリクエストには途中から適用されません。", L"프록시 설정을 저장했습니다. 이후 API, 알림 및 이미지 연결에 적용됩니다. 진행 중인 요청에는 중간에 적용되지 않습니다.", L"Proxy settings saved. New API, notification, and image requests will use them; in-flight requests will not switch midway."}},
        {L"好友清單右鍵顯示解除好友", {L"フレンド一覧の右クリックメニューにフレンド解除を表示", L"친구 목록 우클릭 메뉴에 친구 삭제 표시", L"Show Remove Friend in friend-list context menus"}},
        {L"清單右鍵顯示加入黑名單", {L"一覧の右クリックメニューにブロックを表示", L"목록 우클릭 메뉴에 차단 표시", L"Show Block in list context menus"}},
        {L"自訂順序可在好友清單內拖曳項目；欄位標題可點擊排序。", {L"フレンド一覧では項目をドラッグして並べ替えできます。列見出しをクリックすると並べ替えます。", L"친구 목록에서 항목을 끌어 순서를 바꿀 수 있으며, 열 제목을 클릭하면 정렬됩니다.", L"Drag friends to reorder them; click a column header to sort."}},
        {L"通知音效與動態歷史設定。動態歷史僅保存在本機，不設自動容量上限，也不會自動刪除。清除歷史不會影響好友、世界、通知等資料快取或圖片快取。", {L"通知音とアクティビティ履歴の設定です。履歴はこの PC にのみ保存され、自動削除や容量上限はありません。履歴を消去しても、フレンド・ワールド・通知などのデータキャッシュや画像キャッシュには影響しません。", L"알림 소리와 활동 기록 설정입니다. 활동 기록은 이 PC에만 저장되며 자동 삭제나 용량 제한이 없습니다. 기록을 지워도 친구, 월드, 알림 등의 데이터 캐시나 이미지 캐시는 영향을 받지 않습니다.", L"Configure notification sounds and activity history. History is stored locally, has no automatic size limit, and is never deleted automatically. Clearing it does not affect friend, world, notification, or image caches."}},
        {L"通知音效設定…", {L"通知音の設定…", L"알림 소리 설정…", L"Notification sound settings…"}},
        {L"危險操作：永久刪除所有帳號的本機資訊與動態歷史。此操作無法復原。", {L"注意：すべてのアカウントのアクティビティ履歴を完全に削除します。この操作は取り消せません。", L"주의: 모든 계정의 활동 기록을 영구 삭제합니다. 이 작업은 되돌릴 수 없습니다.", L"Danger: permanently delete local activity history for all accounts. This cannot be undone."}},
        {L"永久刪除本機資訊與動態歷史…", {L"ローカルのアクティビティ履歴を完全に削除…", L"로컬 활동 기록 영구 삭제…", L"Permanently delete local activity history…"}},
        {L"VRC Classic — 網路資料傳輸", {L"VRC Classic — ネットワーク通信", L"VRC Classic — 네트워크 데이터 전송", L"VRC Classic — Network transfer"}},
        {L"Authenticator 驗證碼：", {L"認証アプリのコード：", L"인증 앱 코드:", L"Authenticator code:"}},
        {L"請先輸入郵件或 Authenticator 中的驗證碼。", {L"メールまたは認証アプリに表示されたコードを入力してください。", L"이메일 또는 인증 앱의 인증 코드를 입력하세요.", L"Enter the code from your email or authenticator app."}},
        {L"就緒。可輸入帳號，或使用帳號欄的下拉箭頭選擇已保存帳號。", {L"準備完了。アカウントを入力するか、入力欄のリストから保存済みアカウントを選択してください。", L"준비 완료! 계정을 입력하거나 계정 입력란의 목록에서 저장된 계정을 선택하세요.", L"Ready. Enter an account or select a saved one from the account field's drop-down list."}},
        {L"VRChat 上線", {L"VRChat にログイン", L"VRChat 온라인", L"Came online on VRChat"}},
        {L"WEB 活躍", {L"Web でアクティブ", L"웹에서 활동", L"Active on web"}},
        {L"離線", {L"オフライン", L"오프라인", L"Went offline"}},
        {L"離開世界／房間", {L"ワールド／ルームから退出", L"월드／방에서 나감", L"Left a world / room"}},
        {L"前往世界／房間", {L"ワールド／ルームに移動", L"월드／방으로 이동", L"Joined a world / room"}},
        {L"更換 Avatar", {L"アバターを変更", L"아바타 변경", L"Changed avatar"}},
        {L"變更顯示名稱", {L"表示名を変更", L"표시 이름 변경", L"Changed display name"}},
        {L"好友請求", {L"フレンド申請", L"친구 요청", L"Friend request"}},
        {L"收到世界邀請", {L"ワールドへの招待", L"월드 초대", L"World invite"}},
        {L"邀請回覆", {L"招待への返信", L"초대 응답", L"Invite response"}},
        {L"收到邀請請求", {L"招待リクエスト", L"초대 요청", L"Invite request"}},
        {L"邀請請求回覆", {L"招待リクエストへの返信", L"초대 요청 응답", L"Invite request response"}},
        {L"其他通知", {L"その他の通知", L"기타 알림", L"Other notifications"}},
        {L"Windows 系統音效", {L"Windows のシステムサウンド", L"Windows 시스템 소리", L"Windows system sounds"}},
        {L"程式內建 WAV", {L"アプリ内蔵 WAV", L"앱 내장 WAV", L"Built-in WAV"}},
        {L"自訂 WAV 檔案", {L"カスタム WAV ファイル", L"사용자 지정 WAV 파일", L"Custom WAV file"}},
        {L"瀏覽…", {L"参照…", L"찾아보기…", L"Browse…"}},
        {L"每種通知可以獨立選擇 Windows 系統音效、內建 WAV 或自訂 WAV。內建檔案可直接替換 sounds\\builtin 內的同名檔案。", {L"通知の種類ごとに、Windows のシステムサウンド・アプリ内蔵 WAV・カスタム WAV を選べます。内蔵音声は sounds\\builtin フォルダー内の同名ファイルを置き換えるだけで差し替えられます。", L"알림 종류마다 Windows 시스템 소리, 앱 내장 WAV, 사용자 지정 WAV 중에서 선택할 수 있습니다. 내장 사운드는 sounds\\builtin 폴더의 같은 이름 파일을 교체하면 바꿀 수 있습니다.", L"Choose Windows system sounds, built-in WAVs, or custom WAVs for each notification type. Replace a built-in sound by swapping in a file with the same name in sounds\\builtin."}},
        {L"WAV 音訊檔案 (*.wav)", {L"WAV 音声ファイル (*.wav)", L"WAV 오디오 파일 (*.wav)", L"WAV audio files (*.wav)"}},
        {L"所有檔案 (*.*)", {L"すべてのファイル (*.*)", L"모든 파일 (*.*)", L"All files (*.*)"}},
        {L"房間 ID", {L"インスタンス ID", L"인스턴스 ID", L"Instance ID"}},
        {L"VRC Classic — 通知音效設定", {L"VRC Classic — 通知音の設定", L"VRC Classic — 알림 소리 설정", L"VRC Classic — Notification sound settings"}},
        {L"請先登入 VRChat 才能查看資訊與動態。", {L"アクティビティを表示するには、先に VRChat にログインしてください。", L"활동 기록을 보려면 먼저 VRChat에 로그인해 주세요.", L"Log in to VRChat to view activity."}},
        {L"請先登入 VRChat。", {L"先に VRChat にログインしてください。", L"먼저 VRChat에 로그인해 주세요.", L"Please log in to VRChat first."}},
        {L"搜尋可用於好友、使用者、世界、資訊與動態，以及資源管理頁面。", {L"検索はフレンド・ユーザー・ワールド・アクティビティ・アセット管理で利用できます。", L"검색은 친구, 사용자, 월드, 활동 기록, 리소스 관리 화면에서 사용할 수 있습니다.", L"Search is available in Friends, Users, Worlds, Activity, and Resources."}},
        {L"正在載入圖片預覽…", {L"画像を読み込んでいます…", L"이미지를 불러오는 중…", L"Loading image preview…"}},
        {L"此項目沒有可預覽的圖片 URL。", {L"この項目にはプレビューできる画像 URL がありません。", L"이 항목에는 미리 볼 이미지 URL이 없습니다.", L"This item has no image URL to preview."}},
        {L"已取消雙重驗證。請重新登入。 ", {L"二要素認証をキャンセルしました。もう一度ログインしてください。", L"2단계 인증을 취소했습니다. 다시 로그인해 주세요.", L"Two-factor verification was cancelled. Please log in again."}},
        {L"群組邀請", {L"グループへの招待", L"그룹 초대", L"Group invite"}},
        {L"群組加入請求", {L"グループ参加リクエスト", L"그룹 가입 요청", L"Group join request"}},
        {L"群組公告", {L"グループのお知らせ", L"그룹 공지", L"Group announcement"}},
        {L"活動公告", {L"イベントのお知らせ", L"이벤트 공지", L"Event announcement"}},
        {L"群組活動建立", {L"グループイベントの作成", L"그룹 이벤트 생성", L"Group event created"}},
        {L"群組活動即將開始", {L"グループイベント開始間近", L"그룹 이벤트 곧 시작", L"Group event starting soon"}},
        {L"群組資訊", {L"グループのお知らせ", L"그룹 정보", L"Group information"}},
        {L"群組貼文", {L"グループ投稿", L"그룹 게시물", L"Group post"}},
        {L"群組轉移", {L"グループの移管", L"그룹 이전", L"Group transfer"}},
        {L"受限制世界邀請", {L"参加条件付きワールドへの招待", L"참가 제한 월드 초대", L"Gated world invite"}},
        {L"獲得徽章", {L"バッジを獲得", L"배지 획득", L"Badge earned"}},
        {L"收到禮物", {L"ギフトが届きました", L"선물을 받았습니다", L"Gift received"}},
        {L"VRChat 通知", {L"VRChat の通知", L"VRChat 알림", L"VRChat notification"}},
        {L"世界邀請", {L"ワールドへの招待", L"월드 초대", L"World invite"}},
        {L"邀請請求", {L"招待リクエスト", L"초대 요청", L"Invite request"}},
        {L"踢出投票", {L"キック投票", L"강제 퇴장 투표", L"Vote to kick"}},
        {L"拍立得／貼圖預覽", {L"プリント写真／ステッカーのプレビュー", L"폴라로이드·스티커 미리보기", L"Polaroid / sticker preview"}},
        {L"API 回傳的資料不是清單格式（此頁需要清單資料）。", {L"API から一覧データを取得できませんでした。", L"API에서 목록 형식의 데이터를 받지 못했어요.", L"The API did not return a list for this page."}},
        {L"Avatar 分享連結已複製。", {L"Avatar の共有リンクをコピーしました。", L"Avatar 공유 링크를 복사했어요.", L"Avatar share link copied."}},
        {L"Avatar 可見性已更新。", {L"Avatar の公開範囲を更新しました。", L"Avatar 공개 범위를 변경했어요.", L"Avatar visibility updated."}},
        {L"Avatar 已刪除。", {L"Avatar を削除しました。", L"Avatar를 삭제했어요.", L"Avatar deleted."}},
        {L"VRChat 收藏夾清單格式不正確。", {L"VRChat のお気に入りフォルダー一覧の形式が正しくありません。", L"VRChat 즐겨찾기 폴더 목록 형식이 올바르지 않아요.", L"The VRChat favorites folder list has an unexpected format."}},
        {L"保存的 VRChat 工作階段已失效，請重新登入並完成必要的 2FA。", {L"保存していた VRChat のログイン状態が期限切れです。もう一度ログインし、必要な二要素認証を完了してください。", L"저장된 VRChat 로그인 세션이 만료됐어요. 다시 로그인하고 필요한 2단계 인증을 완료해 주세요.", L"The saved VRChat session has expired. Log in again and complete 2FA if prompted."}},
        {L"分享連結已複製。", {L"共有リンクをコピーしました。", L"공유 링크를 복사했어요.", L"Share link copied."}},
        {L"圖片已儲存。", {L"画像を保存しました。", L"이미지를 저장했어요.", L"Image saved."}},
        {L"好友 API 回傳格式不是清單。請重新整理或稍後再試。", {L"フレンド API の応答形式が一覧ではありません。更新するか、しばらくしてから再試行してください。", L"친구 API 응답이 목록 형식이 아니에요. 새로 고침하거나 잠시 후 다시 시도해 주세요.", L"The Friends API returned an unexpected format. Refresh or try again later."}},
        {L"好友位置資料格式不正確；保留舊快取並可重新整理。", {L"フレンドの位置情報の形式が正しくないため、前回のキャッシュを保持しています。更新して再試行できます。", L"친구 위치 데이터 형식이 올바르지 않아 이전 캐시를 유지했어요. 새로 고침해서 다시 시도할 수 있어요.", L"Friend location data was malformed. The previous cache was kept; you can refresh to try again."}},
        {L"好友的位置：目前沒有可見公開房間中的線上好友。私人房間、旅行中及離線好友不會列入房間分組。", {L"フレンドの現在地：公開インスタンスにいるオンラインのフレンドはいません。プライベートインスタンス、移動中、オフラインのフレンドはグループ表示されません。", L"친구 위치: 공개 인스턴스에 있는 온라인 친구가 없어요. 비공개 인스턴스, 이동 중, 오프라인 친구는 방별 목록에 표시되지 않아요.", L"Friend locations: no online friends are currently in visible public instances. Private instances, users travelling, and offline friends are not grouped by room."}},
        {L"已刪除所有本機資訊與動態歷史；既有資料快取與圖片快取未受影響。", {L"ローカルのアクティビティ履歴をすべて削除しました。既存のデータキャッシュと画像キャッシュには影響ありません。", L"로컬 활동 기록을 모두 삭제했어요. 기존 데이터 캐시와 이미지 캐시는 그대로 유지돼요.", L"All local activity history was deleted. Existing data and image caches were not affected."}},
        {L"已取消世界收藏。", {L"ワールドをお気に入りから削除しました。", L"월드를 즐겨찾기에서 삭제했어요.", L"World removed from favorites."}},
        {L"已取消好友收藏。", {L"フレンドをお気に入りから削除しました。", L"친구를 즐겨찾기에서 삭제했어요.", L"Friend removed from favorites."}},
        {L"已向指定好友發送房間邀請。", {L"選択したフレンドにインスタンスへの招待を送りました。", L"선택한 친구에게 인스턴스 초대를 보냈어요.", L"Instance invite sent to the selected friend."}},
        {L"已從快取載入；正在背景確認最新資料……", {L"キャッシュを表示しています。バックグラウンドで最新情報を確認中です…", L"캐시 데이터를 표시했어요. 백그라운드에서 최신 정보를 확인하고 있어요…", L"Loaded from cache; checking for updates in the background…"}},
        {L"已登出。可從帳號下拉清單選擇另一個帳號。", {L"ログアウトしました。アカウントのドロップダウンから別のアカウントを選べます。", L"로그아웃했어요. 계정 드롭다운에서 다른 계정을 선택할 수 있어요.", L"You are logged out. Choose another account from the account drop-down."}},
        {L"已送出邀請自己進入房間的請求。", {L"自分をこのインスタンスに招待するリクエストを送りました。", L"이 인스턴스에 입장하도록 본인 초대를 요청했어요.", L"Request sent to invite yourself to this instance."}},
        {L"房間 ID 不完整，無法邀請自己。", {L"インスタンス ID が不完全なため、自分を招待できません。", L"인스턴스 ID가 완전하지 않아 본인을 초대할 수 없어요.", L"The instance ID is incomplete, so you cannot invite yourself."}},
        {L"最後確認已在設定視窗內啟動；按鈕將在 3 秒後啟用。", {L"最終確認を設定画面で開始しました。3 秒後にボタンが有効になります。", L"설정 창에서 최종 확인을 시작했어요. 3초 후 버튼이 활성화돼요.", L"Final confirmation has started in Settings. The button will be enabled in 3 seconds."}},
        {L"正在恢復先前保存的 VRChat 登入工作階段…", {L"保存していた VRChat のログイン状態を復元しています…", L"저장된 VRChat 로그인 세션을 복원하고 있어요…", L"Restoring the saved VRChat session…"}},
        {L"正在連線至 VRChat API...", {L"VRChat API に接続しています…", L"VRChat API에 연결하는 중…", L"Connecting to the VRChat API…"}},
        {L"確認按鈕已啟用。按下後才會刪除本機資訊與動態歷史。", {L"確認ボタンが有効になりました。押すとローカルのアクティビティ履歴が削除されます。", L"확인 버튼이 활성화됐어요. 버튼을 눌러야 로컬 활동 기록이 삭제돼요.", L"The confirmation button is enabled. Local activity history will only be deleted after you press it."}},
        {L"背景更新完成。", {L"バックグラウンド更新が完了しました。", L"백그라운드 업데이트가 완료됐어요.", L"Background refresh completed."}},
        {L"背景更新暫時失敗，仍保留快取資料：", {L"バックグラウンド更新に失敗しました。キャッシュは保持しています：", L"백그라운드 업데이트에 실패했지만 캐시는 유지했어요:", L"Background refresh failed; cached data was kept:"}},
        {L"背景資料更新尚未完成，請稍候片刻再登出或切換帳戶。", {L"バックグラウンド更新がまだ完了していません。ログアウトまたはアカウント切替の前に少しお待ちください。", L"백그라운드 업데이트가 아직 끝나지 않았어요. 로그아웃하거나 계정을 바꾸기 전에 잠시 기다려 주세요.", L"Background updates are still running. Wait a moment before logging out or switching accounts."}},
        {L"請輸入自訂每頁筆數（1 至 1000），然後按 Tab 或移開焦點。 ", {L"1〜1000 の範囲で 1 ページあたりの件数を入力し、Tab キーを押すか、入力欄からフォーカスを移してください。", L"페이지당 항목 수를 1~1000 사이로 입력한 다음 Tab 키를 누르거나 입력란에서 포커스를 옮겨 주세요.", L"Enter 1–1000 items per page, then press Tab or move focus away from the field."}},
        {L"賬戶資訊：以 Microsoft Classic 屬性清單顯示；已加入群組預設收合，可點擊群組標題展開。可雙擊世界、房間、Avatar 或群組項目開啟詳細資料。", {L"アカウント情報：Microsoft Classic 風のプロパティ一覧で表示します。グループは初期状態で折りたたまれており、見出しをクリックすると展開できます。ワールド、インスタンス、Avatar、グループをダブルクリックすると詳細を開きます。", L"계정 정보: Microsoft Classic 스타일의 속성 목록으로 표시해요. 그룹은 기본적으로 접혀 있으며 제목을 클릭하면 펼칠 수 있어요. 월드, 인스턴스, Avatar 또는 그룹 항목을 더블 클릭하면 자세히 볼 수 있어요.", L"Account info uses a Microsoft Classic-style property list. Groups are collapsed by default; click a heading to expand. Double-click a world, instance, Avatar, or group to view details."}},
        {L"這個收藏類型目前沒有收藏夾。", {L"この種類のお気に入りフォルダーはまだありません。", L"이 즐겨찾기 종류에는 아직 폴더가 없어요.", L"There are no folders for this type of favorite yet."}},
        {L"錯誤：", {L"エラー：", L"오류:", L"Error:"}},
        {L"請先登入。", {L"先にログインしてください。", L"먼저 로그인해 주세요.", L"Please log in first."}},
        {L"請輸入 VRChat 使用者名稱及密碼。", {L"VRChat のユーザー名とパスワードを入力してください。", L"VRChat 사용자 이름과 비밀번호를 입력해 주세요.", L"Enter your VRChat username and password."}},
        {L"請先開啟程式設定視窗，再執行此操作。", {L"この操作を行う前に、アプリの設定画面を開いてください。", L"이 작업을 하기 전에 프로그램 설정 창을 먼저 열어 주세요.", L"Open the application Settings window before performing this action."}},
        {L"沒有取得這位使用者目前使用的 Avatar 資料。", {L"このユーザーが現在使用している Avatar の情報を取得できませんでした。", L"이 사용자가 현재 사용 중인 Avatar 정보를 가져오지 못했어요.", L"Could not retrieve the Avatar currently used by this user."}},
        {L"無法建立個人資料視窗。", {L"プロフィールウィンドウを作成できませんでした。", L"프로필 창을 만들지 못했어요.", L"Could not create the profile window."}},
        {L"房間識別資料不完整；需要 worldId:instanceId，不能使用好友 userId。", {L"インスタンス情報が不完全です。worldId:instanceId が必要で、フレンドの userId は使用できません。", L"인스턴스 정보가 올바르지 않아요. worldId:instanceId 형식이 필요하며 친구 userId는 사용할 수 없어요.", L"The instance identifier is incomplete. It must be worldId:instanceId, not a friend userId."}},
        {L"這筆資料沒有收藏紀錄 ID，無法安全取消收藏。請重新整理清單後再試。", {L"お気に入りレコード ID がないため、安全に削除できません。リストを更新してからもう一度お試しください。", L"즐겨찾기 기록 ID가 없어 안전하게 삭제할 수 없어요. 목록을 새로 고친 다음 다시 시도해 주세요.", L"This item has no favorite-record ID, so it cannot be safely removed. Refresh the list and try again."}},
        {L"這筆資料沒有收藏紀錄 ID，無法安全移動。請重新整理清單後再試。", {L"お気に入りレコード ID がないため、安全に移動できません。リストを更新してからもう一度お試しください。", L"즐겨찾기 기록 ID가 없어 안전하게 이동할 수 없어요. 목록을 새로 고친 다음 다시 시도해 주세요.", L"This item has no favorite-record ID, so it cannot be safely moved. Refresh the list and try again."}},
        {L"確認取消收藏", {L"お気に入りから削除", L"즐겨찾기 삭제 확인", L"Remove from favorites"}},
        {L"確認移動收藏", {L"お気に入りの移動を確認", L"즐겨찾기 이동 확인", L"Confirm moving favorite"}},
        {L"確認變更 Avatar 可見性", {L"Avatar の公開範囲を変更", L"Avatar 공개 범위 변경 확인", L"Confirm Avatar visibility change"}},
        {L"確認刪除 Avatar", {L"Avatar の削除を確認", L"Avatar 삭제 확인", L"Confirm Avatar deletion"}},
        {L"儲存圖片失敗", {L"画像を保存できませんでした", L"이미지를 저장하지 못했어요", L"Could not save image"}},
        {L"讀取世界收藏資料失敗", {L"ワールドのお気に入りを読み込めませんでした", L"월드 즐겨찾기를 불러오지 못했어요", L"Could not load world favorites"}},
        {L"讀取好友收藏資料失敗", {L"フレンドのお気に入りを読み込めませんでした", L"친구 즐겨찾기를 불러오지 못했어요", L"Could not load friend favorites"}},
        {L"讀取收藏夾失敗", {L"お気に入りフォルダーを読み込めませんでした", L"즐겨찾기 폴더를 불러오지 못했어요", L"Could not load favorite folders"}},
        {L"取消收藏失敗", {L"お気に入りから削除できませんでした", L"즐겨찾기에서 삭제하지 못했어요", L"Could not remove favorite"}},
        {L"移動收藏失敗", {L"お気に入りを移動できませんでした", L"즐겨찾기를 이동하지 못했어요", L"Could not move favorite"}},
        {L"更新世界收藏失敗", {L"ワールドのお気に入りを更新できませんでした", L"월드 즐겨찾기를 업데이트하지 못했어요", L"Could not update world favorite"}},
        {L"更新好友收藏失敗", {L"フレンドのお気に入りを更新できませんでした", L"친구 즐겨찾기를 업데이트하지 못했어요", L"Could not update friend favorite"}},
        {L"更新 Avatar 失敗", {L"Avatar を更新できませんでした", L"Avatar를 업데이트하지 못했어요", L"Could not update Avatar"}},
        {L"刪除 Avatar 失敗", {L"Avatar を削除できませんでした", L"Avatar를 삭제하지 못했어요", L"Could not delete Avatar"}},
        {L"無法載入圖片預覽：", {L"画像プレビューを読み込めませんでした：", L"이미지 미리보기를 불러오지 못했어요: ", L"Could not load image preview: "}},
        {L"圖片預覽", {L"画像プレビュー", L"이미지 미리보기", L"Image preview"}},
        {L"前往官方上傳頁面", {L"公式アップロードページへ", L"공식 업로드 페이지로 이동", L"Go to official upload page"}},
        {L"前往 VRChat 官方上傳頁面", {L"VRChat 公式アップロードページを開く", L"VRChat 공식 업로드 페이지 열기", L"Open VRChat official upload page"}},
        {L"VRC Classic 0.6.4\n原生 Win32 VRChat Companion\n\n", {L"VRC Classic 0.6.4\nネイティブ Win32 VRChat コンパニオン\n\n", L"VRC Classic 0.6.4\n네이티브 Win32 VRChat 컴패니언\n\n", L"VRC Classic 0.6.4\nNative Win32 VRChat companion\n\n"}},
        {L"刪除資訊與動態歷史", {L"アクティビティ履歴を削除", L"활동 기록 삭제", L"Delete activity history"}},
        {L"永久刪除確認", {L"完全削除の確認", L"영구 삭제 확인", L"Confirm permanent deletion"}},
        {L"這會刪除本機保存的「資訊與動態」事件歷史。此操作不會刪除 VRChat 伺服器資料，也不會清除好友、世界、通知等 JSON／資料快取。\n\n要繼續嗎？", {L"ローカルに保存されたアクティビティ履歴を削除します。VRChat サーバー上のデータや、フレンド・ワールド・通知などの JSON／データキャッシュは削除されません。\n\n続行しますか？", L"로컬에 저장된 활동 기록을 삭제해요. VRChat 서버 데이터나 친구·월드·알림 등의 JSON/데이터 캐시는 삭제되지 않아요.\n\n계속할까요?", L"This deletes the locally stored Activity history. It does not delete VRChat server data or JSON/data caches for friends, worlds, or notifications.\n\nContinue?"}},
        {L"事件檔案採追加式保存，刪除後無法由 VRC Classic 還原。請確認你要永久刪除所有登入帳號的本機動態歷史。\n\n要繼續嗎？", {L"イベント履歴ファイルは追記方式で保存されています。削除すると VRC Classic では復元できません。すべてのログインアカウントのローカル履歴を完全に削除しますか？\n\n続行しますか？", L"이벤트 기록 파일은 추가 방식으로 저장돼요. 삭제하면 VRC Classic에서 복구할 수 없어요. 로그인한 모든 계정의 로컬 활동 기록을 영구 삭제할까요?\n\n계속할까요?", L"Activity log files are append-only and cannot be restored by VRC Classic after deletion. Permanently delete local activity history for all signed-in accounts?\n\nContinue?"}},
        {L"VRChat 舊式 API 以隱藏好友請求通知的方式處理拒絕。這會移除該請求通知；API 不會另傳送文字拒絕訊息。要繼續嗎？", {L"VRChat の旧 API では、フレンドリクエストの通知を非表示にすることで拒否を処理します。この操作で通知が削除されますが、API から拒否メッセージは送信されません。続行しますか？", L"VRChat 구형 API는 친구 요청 알림을 숨기는 방식으로 거절을 처리해요. 이 작업을 하면 요청 알림이 사라지며, API에서 별도의 거절 메시지를 보내지는 않아요. 계속할까요?", L"The legacy VRChat API handles rejection by hiding the friend-request notification. This removes the request notification; the API does not send a separate rejection message. Continue?"}},
        {L"VRChat 的 Creator Guidelines 不允許第三方軟體代替使用者上傳世界、Avatar 或其他內容。VRC Classic 會開啟官方 VRChat Home，請你在官方網站手動完成上傳。", {L"VRChat の Creator Guidelines では、第三者ソフトウェアがユーザーに代わってワールド、Avatar などをアップロードすることを認めていません。VRC Classic は VRChat 公式ホームを開きますので、公式サイトでアップロードを完了してください。", L"VRChat Creator Guidelines에 따라 제3자 소프트웨어가 사용자를 대신해 월드, Avatar 등의 콘텐츠를 업로드할 수 없어요. VRC Classic이 VRChat 공식 홈을 열어 드릴 테니 공식 사이트에서 직접 업로드를 완료해 주세요.", L"VRChat Creator Guidelines do not allow third-party software to upload worlds, Avatars, or other content on a user’s behalf. VRC Classic will open VRChat Home so you can complete the upload on the official website."}},
        {L"無法修改目前使用者的 Windows 自動啟動登錄值。", {L"現在のユーザーの Windows 自動起動設定を変更できませんでした。", L"현재 사용자 Windows 자동 시작 설정을 변경하지 못했어요.", L"Could not change the current user’s Windows startup setting."}},
        {L"無法將圖片轉換並儲存為 PNG。", {L"画像を PNG に変換して保存できませんでした。", L"이미지를 PNG로 변환해 저장하지 못했어요.", L"Could not convert the image and save it as PNG."}},
        {L"無法解碼圖片，可能是格式不受支援或檔案已損毀。", {L"画像をデコードできません。未対応の形式か、ファイルが破損している可能性があります。", L"이미지를 디코딩할 수 없어요. 지원하지 않는 형식이거나 파일이 손상됐을 수 있어요.", L"Could not decode the image. The format may be unsupported or the file may be damaged."}},
        {L"Avatar 詳細資訊", {L"Avatar の詳細", L"Avatar 상세 정보", L"Avatar details"}},
        {L"世界詳細資訊", {L"ワールドの詳細", L"월드 상세 정보", L"World details"}},
        {L"VRChat API 錯誤", {L"VRChat API エラー", L"VRChat API 오류", L"VRChat API error"}},
        {L"Avatar 作者", {L"Avatar の作者", L"Avatar 제작자", L"Avatar author"}},
        {L"VRC+", {L"VRC+", L"VRC+", L"VRC+"}},
        {L"代表群組", {L"代表グループ", L"대표 그룹", L"Represented group"}},
        {L"房主（雙擊查看）", {L"インスタンスオーナー（ダブルクリックで詳細）", L"방장(더블 클릭해 자세히 보기)", L"Instance owner (double-click for details)"}},
        {L"房間人數／容量", {L"インスタンス人数／定員", L"인스턴스 인원／정원", L"Instance users / capacity"}},
        {L"房間區域", {L"インスタンスのリージョン", L"인스턴스 지역", L"Instance region"}},
        {L"目前 Avatar（雙擊查看）", {L"現在の Avatar（ダブルクリックで詳細）", L"현재 Avatar(더블 클릭해 자세히 보기)", L"Current Avatar (double-click for details)"}},
        {L"目前世界（雙擊查看）", {L"現在のワールド（ダブルクリックで詳細）", L"현재 월드(더블 클릭해 자세히 보기)", L"Current world (double-click for details)"}},
        {L"目前房間（雙擊查看）", {L"現在のインスタンス（ダブルクリックで詳細）", L"현재 인스턴스(더블 클릭해 자세히 보기)", L"Current instance (double-click for details)"}},
        {L"群組清單", {L"グループ一覧", L"그룹 목록", L"Group list"}},
        {L"已取消 Avatar 收藏。", {L"Avatar をお気に入りから削除しました。", L"Avatar를 즐겨찾기에서 삭제했어요.", L"Avatar removed from favorites."}},
        {L"背景自動更新已啟用。", {L"バックグラウンド自動更新を有効にしました。", L"백그라운드 자동 새로 고침을 켰어요.", L"Background refresh enabled."}},
        {L"背景自動更新已停用。", {L"バックグラウンド自動更新を無効にしました。", L"백그라운드 자동 새로 고침을 껐어요.", L"Background refresh disabled."}},
        {L"最小化時將隱藏至通知區域。", {L"最小化すると通知領域に格納します。", L"최소화하면 알림 영역으로 숨겨요.", L"Hide in the notification area when minimized."}},
        {L"最小化時將顯示於工作列。", {L"最小化してもタスクバーに表示します。", L"최소화해도 작업 표시줄에 표시해요.", L"Keep showing in the taskbar when minimized."}},
        {L"按下關閉按鈕時將隱藏至通知區域。", {L"閉じるボタンを押すと通知領域に格納します。", L"닫기 버튼을 누르면 알림 영역으로 숨겨요.", L"Hide in the notification area when the close button is pressed."}},
        {L"按下關閉按鈕時將退出程式。", {L"閉じるボタンを押すとアプリを終了します。", L"닫기 버튼을 누르면 프로그램을 종료해요.", L"Exit the application when the close button is pressed."}},
        {L"已加入 Windows 登入時自動啟動。", {L"Windows へのサインイン時に自動起動するよう設定しました。", L"Windows 로그인 시 자동 실행하도록 설정했어요.", L"Added to Windows startup."}},
        {L"已移除 Windows 自動啟動項目。", {L"Windows の自動起動設定を解除しました。", L"Windows 자동 시작 항목을 삭제했어요.", L"Removed from Windows startup."}},
        {L"圖片快取已啟用；不影響 JSON／資料快取。", {L"画像キャッシュを有効にしました。JSON／データキャッシュには影響しません。", L"이미지 캐시를 켰어요. JSON/데이터 캐시에는 영향을 주지 않아요.", L"Image cache enabled; JSON/data cache is unaffected."}},
        {L"圖片快取已停用；既有圖片檔案保留，不影響 JSON／資料快取。", {L"画像キャッシュを無効にしました。既存の画像ファイルは保持され、JSON／データキャッシュには影響しません。", L"이미지 캐시를 껐어요. 기존 이미지 파일은 유지되며 JSON/데이터 캐시에는 영향을 주지 않아요.", L"Image cache disabled; existing image files are kept and JSON/data cache is unaffected."}},
        {L"圖片快取容量已設為無限制。", {L"画像キャッシュの容量制限を解除しました。", L"이미지 캐시 용량 제한을 해제했어요.", L"Image cache size is unlimited."}},
        {L"圖片快取容量限制已更新，並已按最近使用時間清理舊圖片。", {L"画像キャッシュの上限を更新し、最終使用日時の古い画像を削除しました。", L"이미지 캐시 용량 제한을 변경하고 오래된 이미지부터 정리했어요.", L"Image cache limit updated; older images were cleaned up by last-used time."}},
        {L"資料卡世界封面已啟用。", {L"ワールドカードのカバー画像を有効にしました。", L"월드 카드 커버 이미지를 켰어요.", L"World cover images enabled."}},
        {L"資料卡世界封面已停用，圖片佔位將同步收起。", {L"ワールドカードのカバー画像を無効にしました。画像の表示領域も閉じます。", L"월드 카드 커버 이미지를 껐어요. 이미지 영역도 함께 접혀요.", L"World cover images disabled; their image areas will collapse."}},
        {L"資料卡群組封面已啟用。", {L"グループカードのカバー画像を有効にしました。", L"그룹 카드 커버 이미지를 켰어요.", L"Group cover images enabled."}},
        {L"資料卡群組封面已停用，欄位高度已同步調整。", {L"グループカードのカバー画像を無効にし、項目の高さを調整しました。", L"그룹 카드 커버 이미지를 껐고 항목 높이도 조정했어요.", L"Group cover images disabled and row heights adjusted."}},
        {L"拍立得與貼圖預覽已啟用。", {L"プリント写真とステッカーのプレビューを有効にしました。", L"폴라로이드와 스티커 미리보기를 켰어요.", L"Polaroid and sticker previews enabled."}},
        {L"拍立得與貼圖預覽已停用。", {L"プリント写真とステッカーのプレビューを無効にしました。", L"폴라로이드와 스티커 미리보기를 껐어요.", L"Polaroid and sticker previews disabled."}},
        {L"收藏與上傳資源縮圖已啟用。", {L"お気に入りとアップロード済みアセットのサムネイルを有効にしました。", L"즐겨찾기 및 업로드 리소스 썸네일을 켰어요.", L"Favorite and uploaded resource thumbnails enabled."}},
        {L"收藏與上傳資源縮圖已停用。", {L"お気に入りとアップロード済みアセットのサムネイルを無効にしました。", L"즐겨찾기 및 업로드 리소스 썸네일을 껐어요.", L"Favorite and uploaded resource thumbnails disabled."}},
        {L"好友列表縮圖已啟用。", {L"フレンド一覧のサムネイルを有効にしました。", L"친구 목록 썸네일을 켰어요.", L"Friend-list thumbnails enabled."}},
        {L"好友列表縮圖已停用，名稱已恢復左側對齊與一般列高。", {L"フレンド一覧のサムネイルを無効にし、名前の左揃えと通常の行の高さに戻しました。", L"친구 목록 썸네일을 껐어요. 이름은 왼쪽 정렬, 행 높이는 기본값으로 돌아갔어요.", L"Friend-list thumbnails disabled; names are left-aligned and rows are back to normal height."}},
        {L"好友位置房間封面已啟用。", {L"フレンドの現在地にあるインスタンスカバーを有効にしました。", L"친구 위치의 인스턴스 커버 이미지를 켰어요.", L"Friend-location instance covers enabled."}},
        {L"好友位置房間封面已停用。資料快取與圖片快取不受影響。", {L"フレンドの現在地にあるインスタンスカバーを無効にしました。データキャッシュと画像キャッシュには影響しません。", L"친구 위치의 인스턴스 커버 이미지를 껐어요. 데이터 및 이미지 캐시는 영향을 받지 않아요.", L"Friend-location instance covers disabled. Data and image caches are unaffected."}},
        {L"世界已收藏／移動至「", {L"ワールドをお気に入りに追加／移動しました：「", L"월드를 즐겨찾기에 추가하거나 이동했어요: 「", L"World added to or moved into favorites: “"}},
        {L"好友已收藏／移動至「", {L"フレンドをお気に入りに追加／移動しました：「", L"친구를 즐겨찾기에 추가하거나 이동했어요: 「", L"Friend added to or moved into favorites: “"}},
        {L"已移動至「", {L"お気に入りを移動しました：「", L"즐겨찾기를 이동했어요: 「", L"Moved favorite to “"}},
        {L"已讀", {L"既読", L"읽음", L"Read"}},
        {L"未讀", {L"未読", L"읽지 않음", L"Unread"}},
        {L"資料未提供", {L"データなし", L"정보 없음", L"Not provided"}},
        {L"資料未提供或未公開", {L"未提供または非公開", L"정보가 없거나 비공개", L"Not provided or private"}},
        {L"未提供", {L"未提供", L"제공되지 않음", L"Not provided"}},
        {L"未知", {L"不明", L"알 수 없음", L"Unknown"}},
        {L"在線", {L"オンライン", L"온라인", L"Online"}},
        {L"忙碌", {L"取り込み中", L"바쁨", L"Busy"}},
        {L"離開", {L"退席中", L"자리 비움", L"Away"}},
        {L"請勿打擾", {L"取り込み中（通知オフ）", L"방해 금지", L"Do Not Disturb"}},
        {L"Join Me", {L"Join Me", L"같이 하기", L"Join Me"}},
        {L"Ask Me", {L"Ask Me", L"물어보기", L"Ask Me"}},
        {L"未綁定", {L"未連携", L"연결 안 됨", L"Not linked"}},
        {L"已綁定", {L"連携済み", L"연결됨", L"Linked"}},
        {L"離線／位置未公開", {L"オフライン／位置情報非公開", L"오프라인／위치 비공개", L"Offline / location hidden"}},
        {L"私人房間／位置未公開", {L"プライベートインスタンス／位置情報非公開", L"비공개 인스턴스／위치 비공개", L"Private instance / location hidden"}},
        {L"沒有提供簡介", {L"プロフィールはありません", L"소개가 없어요", L"No bio provided"}},
        {L"沒有代表群組", {L"代表グループはありません", L"대표 그룹이 없어요", L"No represented group"}},
        {L"點擊展開群組清單", {L"クリックしてグループ一覧を展開", L"클릭해서 그룹 목록 펼치기", L"Click to expand group list"}},
        {L"沒有可顯示的公開群組或 API 未提供", {L"表示できる公開グループがないか、API から情報が返されていません", L"표시할 공개 그룹이 없거나 API에서 정보를 제공하지 않았어요", L"No public groups to show, or the API did not provide them"}},
        {L"未公開或無法取得", {L"非公開または取得できません", L"비공개이거나 가져올 수 없음", L"Private or unavailable"}},
        {L"公開／未提供", {L"公開／未提供", L"공개／정보 없음", L"Public / not provided"}},
        {L"目前沒有可公開列出的房間，或 VRChat API 未提供房間清單。", {L"公開一覧に表示できるインスタンスがないか、VRChat API から一覧が返されていません。", L"공개 목록에 표시할 인스턴스가 없거나 VRChat API에서 목록을 제공하지 않았어요.", L"No public instances are available to list, or the VRChat API did not provide an instance list."}},
        {L"此使用者沒有公開個人背景。", {L"このユーザーはプロフィール画像を公開していません。", L"이 사용자는 프로필 배경 이미지를 공개하지 않았어요.", L"This user has no public profile banner."}},
        {L"是", {L"はい", L"예", L"Yes"}},
        {L"非", {L"いいえ", L"아니요", L"No"}},
        {L"是（標記）", {L"はい（タグ）", L"예(태그)", L"Yes (tagged)"}},
        {L"美國（US）", {L"アメリカ（US）", L"미국(US)", L"United States (US)"}},
        {L"美國東部（USE）", {L"アメリカ東部（USE）", L"미국 동부(USE)", L"United States East (USE)"}},
        {L"歐洲（EU）", {L"ヨーロッパ（EU）", L"유럽(EU)", L"Europe (EU)"}},
        {L"日本（JP）", {L"日本（JP）", L"일본(JP)", L"Japan (JP)"}},
        {L"好友房間", {L"フレンドインスタンス", L"친구 인스턴스", L"Friends instance"}},
        {L"好友＋房間", {L"フレンド＋インスタンス", L"친구+ 인스턴스", L"Friends+ instance"}},
        {L"好友＋／可請求邀請", {L"フレンド＋／招待リクエスト可", L"친구+ / 초대 요청 가능", L"Friends+ / invite requests allowed"}},
        {L"群組房間", {L"グループインスタンス", L"그룹 인스턴스", L"Group instance"}},
        {L"公開房間 ", {L"公開インスタンス ", L"공개 인스턴스 ", L"Public instance "}},
        {L"群組房主（名稱未提供）", {L"グループオーナー（名前なし）", L"그룹 소유자(이름 없음)", L"Group owner (name unavailable)"}},
        {L"個人房主（名稱未提供）", {L"個人オーナー（名前なし）", L"개인 소유자(이름 없음)", L"Individual owner (name unavailable)"}},
        {L"公開房間／未指定房主", {L"公開インスタンス／オーナー未指定", L"공개 인스턴스 / 소유자 미지정", L"Public instance / owner unspecified"}},
        {L"房主：", {L"オーナー：", L"소유자:", L"Owner:"}},
        {L" 向你發送了 Boop。", {L"さんからBoopが届きました。", L"님이 콕찌르기를 보냈어요.", L" sent you a Boop."}},
        {L"表情：", {L"絵文字：", L"이모지:", L"Emoji:"}},
        {L" (版本 ", {L"（バージョン ", L" (버전 ", L" (version "}},
        {L"道具 ID：", {L"アイテム ID：", L"아이템 ID:", L"Item ID:"}},
        {L"私人房間", {L"プライベートインスタンス", L"비공개 인스턴스", L"Private instance"}},
        {L"私人／可請求邀請", {L"プライベート／招待リクエスト可", L"비공개 / 초대 요청 가능", L"Private / invite requests allowed"}},
        {L"公開", {L"公開", L"공개", L"Public"}},
        {L"私人", {L"非公開", L"비공개", L"Private"}},
        {L"隱藏", {L"非表示", L"숨김", L"Hidden"}},
        {L"全部", {L"すべて", L"전체", L"All"}},
        {L"人數：", {L"人数：", L"인원:", L"Users: "}},
        {L"區域：", {L"リージョン：", L"지역:", L"Region: "}},
        {L"房間 ", {L"インスタンス ", L"인스턴스 ", L"Instance "}},
        {L"未公開或未取得", {L"非公開または取得できません", L"비공개이거나 가져올 수 없음", L"Private or unavailable"}},
        {L"未公開語言資料", {L"言語情報は非公開です", L"언어 정보가 비공개예요", L"Language information is private"}},
        {L"群組擁有者資訊未公開", {L"グループオーナー情報は非公開です", L"그룹 소유자 정보가 비공개예요", L"Group owner information is private"}},
        {L"沒有代表群組或 API 未提供", {L"代表グループがないか、API から情報が返されていません", L"대표 그룹이 없거나 API에서 정보를 제공하지 않았어요", L"No represented group, or the API did not provide it"}},
        {L"沒有公開說明", {L"公開プロフィールはありません", L"공개 설명이 없어요", L"No public description"}},
        {L"無法取得世界名稱（可能是私人或已不可存取的世界）", {L"ワールド名を取得できません（非公開、またはアクセスできない可能性があります）", L"월드 이름을 가져올 수 없어요(비공개이거나 접근할 수 없는 월드일 수 있어요)", L"Could not get the world name (it may be private or inaccessible)"}},
        {L"此使用者未公開語言資料", {L"このユーザーは言語情報を公開していません", L"이 사용자는 언어 정보를 공개하지 않았어요", L"This user has not made their language information public"}},
        {L"未提供或未公開有效資料", {L"未提供または有効な情報が非公開です", L"정보가 없거나 유효한 정보가 비공개예요", L"Not provided or valid information is private"}},
        {L"Copyright © KAGAMINEENA 2026\nTASOFT 1997–2026\n\n本程式為開源、免費軟體。\n本程式不是 VRChat 官方軟體，也不是 VRChat／VRCX 官方分支。\n親密值計算系統僅限本機運作，並非 VRChat 官方資料。\n\n本程式依現況提供，使用者應自行承擔使用本程式所產生的風險與後果；KAGAMINEENA 不對因使用本程式而產生的任何損失或後果負責。", {L"Copyright © KAGAMINEENA 2026\nTASOFT 1997–2026\n\n本ソフトウェアはオープンソースの無料ソフトウェアです。\nVRChat 公式ソフトウェアではなく、VRChat／VRCX の公式フォークでもありません。\n親密度の計算はこの PC 内でのみ行われ、VRChat 公式データではありません。\n\n本ソフトウェアは現状有姿で提供されます。利用に伴うリスクと結果はユーザー自身が負うものとし、KAGAMINEENA は本ソフトウェアの利用によって生じたいかなる損失・結果についても責任を負いません。", L"Copyright © KAGAMINEENA 2026\nTASOFT 1997–2026\n\n이 프로그램은 오픈 소스 무료 소프트웨어입니다.\nVRChat 공식 소프트웨어가 아니며 VRChat/VRCX의 공식 포크도 아닙니다.\n친밀도 계산은 이 PC에서만 수행되며 VRChat 공식 데이터가 아닙니다.\n\n이 프로그램은 현재 상태 그대로 제공됩니다. 사용에 따른 위험과 결과는 사용자 본인에게 있으며, KAGAMINEENA는 프로그램 사용으로 발생하는 어떠한 손실이나 결과에 대해서도 책임지지 않습니다.", L"Copyright © KAGAMINEENA 2026\nTASOFT 1997–2026\n\nThis is open-source, free software.\nThis is not official VRChat software and is not an official VRChat or VRCX branch.\nAffinity scores are calculated locally and are not official VRChat data.\n\nThe software is provided as-is. Users assume all risks and consequences arising from its use. KAGAMINEENA is not liable for any loss or consequence resulting from use of this software."}},
        {L"請稍候…（3）", {L"しばらくお待ちください…（3）", L"잠시만 기다려 주세요… (3)", L"Please wait… (3)"}},
        {L"確認永久刪除", {L"完全削除を確認", L"영구 삭제 확인", L"Confirm permanent deletion"}},
        {L"已登入：", {L"ログイン中：", L"로그인됨: ", L"Signed in: "}},
        {L"共同好友", {L"共通のフレンド", L"공통 친구", L"Mutual friends"}},
        {L"Avatar：", {L"Avatar：", L"Avatar: ", L"Avatar: "}},
        {L"作者：", {L"作者：", L"제작자: ", L"Author: "}},
        {L"狀態：", {L"ステータス：", L"상태: ", L"Status: "}},
        {L"縮圖：", {L"サムネイル：", L"썸네일: ", L"Thumbnail: "}},
        {L"世界：", {L"ワールド：", L"월드: ", L"World: "}},
        {L"容量：", {L"定員：", L"정원: ", L"Capacity: "}},
        {L"本機電腦", {L"この PC", L"내 PC", L"This PC"}},
        {L"VRChat 伺服器", {L"VRChat サーバー", L"VRChat 서버", L"VRChat server"}},
        {L"電腦正在整理請求……", {L"PC でリクエストを準備しています……", L"PC에서 요청을 준비하고 있어요……", L"Preparing the request on this PC…"}},
        {L"電腦正在傳送請求……", {L"PC からリクエストを送信しています……", L"PC에서 요청을 보내고 있어요……", L"Sending the request from this PC…"}},
        {L"伺服器處理中，請稍候……", {L"サーバーで処理中です。しばらくお待ちください……", L"서버에서 처리 중이에요. 잠시만 기다려 주세요……", L"The server is processing your request…"}},
        {L"單向請求已送出，正在完成本機操作……", {L"一方向のリクエストを送信しました。処理を完了しています……", L"단방향 요청을 보냈어요. 로컬 처리를 마무리하고 있어요……", L"The one-way request was sent. Finishing up locally…"}},
        {L"正在接收伺服器回傳資料……", {L"サーバーからの応答を受信しています……", L"서버 응답을 받고 있어요……", L"Receiving the server response…"}},
        {L"電腦正在整理回傳資料……", {L"PC で受信データを処理しています……", L"PC에서 받은 데이터를 처리하고 있어요……", L"Processing the received data on this PC…"}},
        {L"目前代表的群組", {L"現在代表しているグループ", L"현재 대표 중인 그룹", L"Currently represented group"}},
        {L"上次使用平台", {L"前回使用したプラットフォーム", L"마지막 사용 플랫폼", L"Last platform"}},
        {L"簡介連結", {L"プロフィールのリンク", L"프로필 링크", L"Bio links"}},
        {L"帳戶狀態", {L"アカウントの状態", L"계정 상태", L"Account standing"}},
        {L"位好友", {L"人のフレンド", L"명의 친구", L"friends"}},
        {L"目前沒有可見公開房間中的線上好友", {L"現在、表示可能な公開インスタンスにいるオンラインのフレンドはいません", L"현재 공개 인스턴스에 있는 온라인 친구가 없어요", L"No online friends are currently in visible public instances"}},
        {L"代表中的群組", {L"代表中のグループ", L"대표 중인 그룹", L"Represented group"}},
        {L"好友的位置：", {L"フレンドの現在地：", L"친구 위치: ", L"Friend locations: "}},
        {L"位好友，分布於", {L"人のフレンドが", L"명의 친구가", L" online friends in "}},
        {L"個房間。", {L" 個のインスタンスにいます。", L"개 인스턴스에 있어요.", L" rooms."}},
        {L"（目前 Common Controls 不支援群組檢視，已改用房間名稱前綴顯示。）", {L"（この環境の Common Controls はグループ表示に対応していないため、フレンド名の先頭にインスタンス名を付けています。）", L"（현재 Common Controls에서 그룹 보기를 지원하지 않아 친구 이름 앞에 인스턴스 이름을 표시해요.）", L"(Group view is unavailable in this Common Controls version, so instance names are prefixed to friend names.)"}},
        {L" 親密值是本機遊戲化指標，非 VRChat 官方資料；登入且開啟自動更新時約每分鐘採樣，程式關閉或停用自動更新期間不計同房時間。", {L" 親密度はこのアプリ内だけのゲーム的な指標で、VRChat 公式データではありません。ログイン中に自動更新を有効にすると約 1 分ごとに記録し、アプリ終了中や自動更新停止中は同じインスタンスにいた時間を加算しません。", L" 친밀도는 이 앱에서만 사용하는 게임형 지표이며 VRChat 공식 데이터가 아니에요. 로그인 상태에서 자동 새로 고침을 켜면 약 1분마다 기록하고, 앱이 종료되었거나 자동 새로 고침이 꺼져 있는 동안에는 같은 인스턴스에 머문 시간을 계산하지 않아요.", L" Affinity is a local gamified metric, not official VRChat data. It is sampled about once per minute while signed in with auto-refresh enabled; time in the same instance is not counted while the app is closed or auto-refresh is disabled."}},
        {L"目前 Common Controls 不支援群組檢視，已改用房間名稱前綴顯示。", {L"この Common Controls ではグループ表示を利用できないため、インスタンス名をフレンド名の先頭に表示しています。", L"현재 Common Controls에서 그룹 보기를 지원하지 않아 친구 이름 앞에 인스턴스 이름을 표시해요.", L"Group view is unavailable in this Common Controls version; instance names are prefixed to friend names."}},
        {L"VRC Classic", {L"VRC Classic", L"VRC Classic", L"VRC Classic"}}
    };
    auto it = table.find(source);
    if (it == table.end()) return source;
    return it->second[static_cast<size_t>(std::clamp(gUiLanguage - 1, 0, 2))];
}
std::wstring uiText(const wchar_t* source) { return uiText(std::wstring(source ? source : L"")); }
void selectStartupLanguage(const std::wstring& preference) {
    if (preference == L"zh-TW") { gLanguageMode = 1; gUiLanguage = 0; return; }
    if (preference == L"ja") { gLanguageMode = 2; gUiLanguage = 1; return; }
    if (preference == L"ko") { gLanguageMode = 3; gUiLanguage = 2; return; }
    if (preference == L"en") { gLanguageMode = 4; gUiLanguage = 3; return; }
    gLanguageMode = 0;
    const LANGID lang = GetUserDefaultUILanguage();
    const WORD primary = PRIMARYLANGID(lang);
    if (primary == LANG_JAPANESE) gUiLanguage = 1;
    else if (primary == LANG_KOREAN) gUiLanguage = 2;
    else if (primary == LANG_ENGLISH) gUiLanguage = 3;
    else gUiLanguage = 0; // Traditional Chinese is the safe default for other locales.
}

void loadProgramSettings() {
    const std::wstring path = settingsIniPath();
    wchar_t languagePreference[32]{};
    GetPrivateProfileStringW(L"Program", L"Language", L"", languagePreference,
        static_cast<DWORD>(std::size(languagePreference)), path.c_str());
    if (!languagePreference[0]) {
        WritePrivateProfileStringW(L"Program", L"Language", L"system", path.c_str());
        wcscpy_s(languagePreference, L"system");
    }
    selectStartupLanguage(languagePreference);
    gAutoRefreshEnabled = GetPrivateProfileIntW(L"Program", L"AutoRefresh", 1, path.c_str()) != 0;
    gShowUnfriendAction = GetPrivateProfileIntW(L"Program", L"ShowUnfriend", 0, path.c_str()) != 0;
    gShowBlockAction = GetPrivateProfileIntW(L"Program", L"ShowBlock", 0, path.c_str()) != 0;
    gShowWorldImages = GetPrivateProfileIntW(L"ProfileImages", L"World", 1, path.c_str()) != 0;
    gShowGroupImages = GetPrivateProfileIntW(L"ProfileImages", L"Group", 0, path.c_str()) != 0;
    gShowRoomImages = GetPrivateProfileIntW(L"FriendLocations", L"ShowRoomImages", 1, path.c_str()) != 0;
    gShowPrintStickerPreviews = GetPrivateProfileIntW(L"ResourceViews", L"PrintStickerPreviews", 1, path.c_str()) != 0;
    gShowResourcePreviews = GetPrivateProfileIntW(L"ResourceViews", L"ResourcePreviews", 0, path.c_str()) != 0;
    gShowFriendImages = GetPrivateProfileIntW(L"FriendLists", L"ShowFriendImages", 0, path.c_str()) != 0;
    { const int filter = GetPrivateProfileIntW(L"ResourceViews", L"PrintStickerFilter", 0, path.c_str()); gPrintStickerFilterMode.store(filter >= 0 && filter <= 2 ? filter : 0); }
    gImageCacheEnabled.store(GetPrivateProfileIntW(L"ImageCache", L"Enabled", 1, path.c_str()) != 0);
    const int imageCacheMb = GetPrivateProfileIntW(L"ImageCache", L"MaxMB", 500, path.c_str());
    const unsigned long long imageCacheBytes = imageCacheMb <= 0 ? 0ull : static_cast<unsigned long long>(imageCacheMb) * 1024ull * 1024ull;
    gImageCacheMaxBytes.store(imageCacheBytes);
    gFriendLocationSortMode = GetPrivateProfileIntW(L"FriendLocations", L"SortMode", 0, path.c_str());
    if (gFriendLocationSortMode < 0 || gFriendLocationSortMode > 2) gFriendLocationSortMode = 0;
    HttpProxySettings loaded;
    const int mode = GetPrivateProfileIntW(L"Proxy", L"Mode", 1, path.c_str());
    loaded.mode = mode >= 0 && mode <= 2 ? static_cast<HttpProxyMode>(mode) : HttpProxyMode::System;
    wchar_t server[512]{}, bypass[1024]{}, username[256]{};
    GetPrivateProfileStringW(L"Proxy", L"Server", L"", server, static_cast<DWORD>(std::size(server)), path.c_str());
    GetPrivateProfileStringW(L"Proxy", L"Bypass", L"", bypass, static_cast<DWORD>(std::size(bypass)), path.c_str());
    GetPrivateProfileStringW(L"Proxy", L"Username", L"", username, static_cast<DWORD>(std::size(username)), path.c_str());
    loaded.server = server; loaded.bypass = bypass; loaded.username = username;
    std::lock_guard<std::mutex> guard(gHttpProxyMutex);
    gHttpProxySettings = std::move(loaded);
}
void saveProgramSetting(const wchar_t* key, bool value) {
    const std::wstring path = settingsIniPath();
    WritePrivateProfileStringW(L"Program", key, value ? L"1" : L"0", path.c_str());
}
bool isPagedView(ViewKind view) {
    return view == ViewKind::Friends || view == ViewKind::OnlineFriends || view == ViewKind::WebOnlineFriends ||
        view == ViewKind::FavoriteFriends || view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars ||
        view == ViewKind::Activity || view == ViewKind::UploadedAvatars || view == ViewKind::UploadedWorlds || view == ViewKind::PrintsStickers;
}
LRESULT CALLBACK PageButtonSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR referenceData) {
    if (msg == WM_RBUTTONUP) {
        const int controlId = GetDlgCtrlID(hwnd);
        const UINT command = controlId == IDC_PAGE_PREVIOUS ? IDC_PAGE_PREVIOUS_FIRST :
            (controlId == IDC_PAGE_NEXT ? IDC_PAGE_NEXT_LAST : 0);
        HWND parent = GetParent(hwnd);
        if (command && parent) SendMessageW(parent, WM_COMMAND, MAKEWPARAM(command, BN_CLICKED), reinterpret_cast<LPARAM>(hwnd));
        return 0;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, PageButtonSubclassProc, subclassId);
    return DefSubclassProc(hwnd, msg, wp, lp);
}
void completePendingPageJump(int pageIndex) {
    if (gPendingPageJump && pageIndex == gCurrentPage && gPendingJumpReturnPage >= 0) {
        gJumpReturnPage = gPendingJumpReturnPage;
        gPendingJumpReturnPage = -1;
        gPendingPageJump = false;
        updatePagingControls();
    }
}
void updatePagingControls() {
    const bool show = isPagedView(gView);
    if (gPageSizeLabel) ShowWindow(gPageSizeLabel, show ? SW_SHOW : SW_HIDE);
    if (gPageSizeCombo) ShowWindow(gPageSizeCombo, show ? SW_SHOW : SW_HIDE);
    if (gPagePrevious) ShowWindow(gPagePrevious, show ? SW_SHOW : SW_HIDE);
    if (gPageNext) ShowWindow(gPageNext, show ? SW_SHOW : SW_HIDE);
    if (gPageLabel) ShowWindow(gPageLabel, show ? SW_SHOW : SW_HIDE);
    if (gPageJumpEdit) ShowWindow(gPageJumpEdit, show ? SW_SHOW : SW_HIDE);
    if (gPageJumpButton) ShowWindow(gPageJumpButton, show ? SW_SHOW : SW_HIDE);
    if (gPageJumpBackButton) ShowWindow(gPageJumpBackButton, show && gJumpReturnPage >= 0 ? SW_SHOW : SW_HIDE);
    if (gPageLabel) {
        std::wstring label;
        if (gPageTotalPages == 0) label = L"第 0 / 0 頁";
        else if (gPageTotalPages > 0) label = L"第 " + std::to_wstring(gCurrentPage + 1) + L" / " + std::to_wstring(gPageTotalPages) + L" 頁";
        else label = L"第 " + std::to_wstring(gCurrentPage + 1) + L" / ? 頁";
        SetWindowTextW(gPageLabel, label.c_str());
    }
    if (gPageJumpEdit && GetFocus() != gPageJumpEdit) SetWindowTextW(gPageJumpEdit, std::to_wstring(gCurrentPage + 1).c_str());
    if (gPagePrevious) EnableWindow(gPagePrevious, show && gCurrentPage > 0 && !gBusy.load());
    if (gPageNext) EnableWindow(gPageNext, show && (gPageTotalPages > 0 ? gCurrentPage + 1 < gPageTotalPages : gPageHasNext) && !gBusy.load());
    if (gPageSizeCombo) EnableWindow(gPageSizeCombo, show && !gBusy.load());
    if (gPageJumpEdit) EnableWindow(gPageJumpEdit, show && !gBusy.load() && gPageTotalPages != 0);
    if (gPageJumpButton) EnableWindow(gPageJumpButton, show && !gBusy.load() && gPageTotalPages != 0);
    if (gPageJumpBackButton) EnableWindow(gPageJumpBackButton, show && gJumpReturnPage >= 0 && !gBusy.load());
}

std::wstring friendOrderSection() {
    return L"Friends_" + utf8ToWide(gCurrentUser.str("id"));
}
std::wstring friendPrefsSection() {
    return L"FriendPrefs_" + utf8ToWide(gCurrentUser.str("id"));
}
void loadFriendSettings() {
    const std::string account = gCurrentUser.str("id");
    if (account.empty() || account == gFriendSettingsAccount) return;
    gFriendSettingsAccount = account;
    gFriendOrder.clear();
    const std::wstring path = settingsIniPath();
    const std::wstring section = friendOrderSection();
    const UINT count = GetPrivateProfileIntW(section.c_str(), L"Count", 0, path.c_str());
    for (UINT i = 0; i < count && i < 20000; ++i) {
        wchar_t key[32]{}; swprintf_s(key, L"Id%u", i);
        wchar_t value[256]{};
        GetPrivateProfileStringW(section.c_str(), key, L"", value, 256, path.c_str());
        if (value[0]) gFriendOrder.push_back(wideToUtf8(value));
    }
    gFriendSortMode = static_cast<int>(GetPrivateProfileIntW(friendPrefsSection().c_str(), L"SortMode", 0, path.c_str()));
    if (gFriendSortMode < 0 || gFriendSortMode > 4) gFriendSortMode = 0;
    if (gSort) SendMessageW(gSort, CB_SETCURSEL, gFriendSortMode, 0);
}
void saveFriendSettings() {
    const std::wstring path = settingsIniPath();
    const std::wstring section = friendOrderSection();
    for (size_t i = 0; i < gFriendOrder.size(); ++i) {
        wchar_t key[32]{}; swprintf_s(key, L"Id%u", static_cast<unsigned>(i));
        WritePrivateProfileStringW(section.c_str(), key, utf8ToWide(gFriendOrder[i]).c_str(), path.c_str());
    }
    wchar_t count[32]{}; swprintf_s(count, L"%u", static_cast<unsigned>(gFriendOrder.size()));
    WritePrivateProfileStringW(section.c_str(), L"Count", count, path.c_str());
    wchar_t mode[16]{}; swprintf_s(mode, L"%d", gFriendSortMode);
    WritePrivateProfileStringW(friendPrefsSection().c_str(), L"SortMode", mode, path.c_str());
}
const Json::Array* findResponseArrayDepth(const Json& j, unsigned int depth) {
    if (const auto* array = j.array()) return array;
    if (depth == 0) return nullptr;
    // VRChat and compatible API gateways use several response envelopes.
    // Walk only known collection wrapper keys and cap the depth so unrelated
    // nested arrays (for example tags inside a user object) are never selected.
    const char* keys[] = {"results", "data", "friends", "users", "worlds", "groups",
        "joinedGroups", "userGroups", "notifications", "favoriteGroups"};
    for (const char* key : keys) {
        const Json* value = j.get(key);
        if (!value) continue;
        if (const auto* array = value->array()) return array;
        if (const Json::Array* nested = findResponseArrayDepth(*value, depth - 1)) return nested;
    }
    return nullptr;
}
const Json::Array* findResponseArray(const Json& j) {
    return findResponseArrayDepth(j, 3);
}
std::wstring lowerCopy(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(), [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    return value;
}
bool containsInsensitive(const std::wstring& value, const std::wstring& needle) {
    if (needle.empty()) return true;
    return lowerCopy(value).find(lowerCopy(needle)) != std::wstring::npos;
}
std::string lowerAscii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}
Json notificationDetails(const Json& item) {
    Json::Object merged;
    auto mergeObjectOrJsonString = [&](const Json* source) {
        if (!source) return;
        if (const auto* object = source->object()) {
            for (const auto& entry : *object) merged[entry.first] = entry.second;
            return;
        }
        if (const auto* text = std::get_if<std::string>(&source->value)) {
            if (text->empty()) return;
            Json parsed; std::string error;
            if (JsonParser(*text).parse(parsed, error) && parsed.object())
                for (const auto& entry : *parsed.object()) merged[entry.first] = entry.second;
        }
    };
    // NotificationV2 may carry both data and details. Legacy notifications
    // encode details as a JSON string. Merge both instead of choosing one.
    mergeObjectOrJsonString(item.get("data"));
    mergeObjectOrJsonString(item.get("details"));
    Json result; result.value = std::move(merged); return result;
}
struct NotificationDisplay {
    std::wstring title;
    std::wstring sender;
    std::wstring body;
    std::wstring date;
    std::wstring target;
    std::wstring readState;
    int soundCategory = NS_OTHER;
    std::wstring typeLabel;
};
int notificationSoundCategory(const std::string& rawType) {
    const std::string type = lowerAscii(rawType);
    if (type == "friendrequest" || type == "friend-request" || type == "friend.request") return NS_FRIEND_REQUEST;
    if (type == "requestinviteresponse" || type == "request-invite-response") return NS_REQUEST_INVITE_RESPONSE;
    if (type == "inviteresponse" || type == "invite-response") return NS_INVITE_RESPONSE;
    if (type == "requestinvite" || type == "request-invite" || type == "request.invite" || type == "group.joinrequest") return NS_REQUEST_INVITE;
    if (type == "invite" || type == "group.invite" || type.rfind("invite.", 0) == 0) return NS_INVITE;
    if (type == "boop") return NS_BOOP;
    return NS_OTHER;
}
NotificationDisplay describeNotification(const Json& item) {
    NotificationDisplay d;
    const bool v2 = item.has("createdAt") || item.has("title") || item.has("version");
    const std::string rawType = item.str("type", "unknown");
    const std::string type = lowerAscii(rawType);
    const Json details = notificationDetails(item);
    const std::wstring sender = jsonText(item, "senderUsername").empty()
        ? utf8ToWide(item.str("senderUserId", "未知使用者")) : jsonText(item, "senderUsername");
    const std::wstring rawMessage = jsonText(item, "message");
    const std::wstring worldName = jsonText(details, "worldName");
    const std::wstring worldId = jsonText(details, "worldId");
    const std::wstring groupName = jsonText(details, "groupName");
    const std::wstring inviteMessage = jsonText(details, "inviteMessage");
    const std::wstring requestMessage = jsonText(details, "requestMessage");
    const std::wstring responseMessage = jsonText(details, "responseMessage");
    const std::wstring emoji = jsonText(details, "emojiId");
    const std::wstring emojiVersion = jsonText(details, "emojiVersion");
    const std::wstring inventory = jsonText(details, "inventoryItemId");

    d.sender = sender;
    d.date = jsonText(item, v2 ? "createdAt" : "created_at");
    d.typeLabel = utf8ToWide(rawType);
    d.readState = item.str("seen") == "true" ? L"已讀" : L"未讀";
    d.soundCategory = notificationSoundCategory(rawType);

    if (v2) {
        d.title = jsonText(item, "title");
        d.body = rawMessage;
        d.target = jsonText(item, "link");
        if (d.title.empty()) {
            if (type == "boop") d.title = uiText(L"Boop").c_str();
            else if (type == "group.invite") d.title = L"群組邀請";
            else if (type == "group.joinrequest") d.title = L"群組加入請求";
            else if (type == "friend.request" || type == "friendrequest") d.title = L"好友請求";
            else if (type == "group.announcement") d.title = L"群組公告";
            else if (type == "event.announcement") d.title = L"活動公告";
            else if (type == "group.event.created") d.title = L"群組活動建立";
            else if (type == "group.event.starting") d.title = L"群組活動即將開始";
            else if (type == "group.informative") d.title = L"群組資訊";
            else if (type == "group.post") d.title = L"群組貼文";
            else if (type == "group.transfer") d.title = L"群組轉移";
            else if (type == "invite.instance.contentgated") d.title = L"受限制世界邀請";
            else if (type == "badge.earned") d.title = L"獲得徽章";
            else if (type == "economy.received.gift") d.title = L"收到禮物";
            else d.title = jsonText(item, "displayCategory", utf8ToWide(rawType));
        }
        if (d.body.empty()) {
            if (type == "group.invite" && !groupName.empty()) d.body = sender + L" 邀請你加入群組「" + groupName + L"」。";
            else if (type == "group.joinrequest" && !groupName.empty()) d.body = sender + L" 請求加入群組「" + groupName + L"」。";
            else if (!groupName.empty()) d.body = sender + L"：" + groupName;
            else if (!worldName.empty()) d.body = sender + L" 邀請你加入世界「" + worldName + L"」。";
            else if (!responseMessage.empty()) d.body = responseMessage;
        }
        if (d.target.empty()) {
            if (!groupName.empty()) d.target = groupName;
            else if (!worldName.empty()) d.target = worldName;
            else if (!worldId.empty()) d.target = worldId;
        }
        if (type == "boop") {
            d.soundCategory = NS_BOOP;
            if (d.body.empty()) d.body = sender + uiText(L" 向你發送了 Boop。");
            if (!emoji.empty()) d.body += (d.body.empty() ? std::wstring() : std::wstring(L"\n")) + uiText(L"表情：") + emoji;
            if (!emojiVersion.empty()) d.body += uiText(L" (版本 ") + emojiVersion + L")";
            if (!inventory.empty()) d.body += (d.body.empty() ? std::wstring() : std::wstring(L"\n")) + uiText(L"道具 ID：") + inventory;
        }
        if (d.title.empty()) d.title = L"VRChat 通知";
        if (d.body.empty()) d.body = L"收到一則新的 VRChat 通知。";
        d.title = uiText(d.title);
        d.typeLabel = uiText(d.typeLabel);
        return d;
    }

    if (type == "friendrequest" || type == "friend-request") {
        d.title = L"好友請求";
        d.body = rawMessage.empty() ? sender + L" 想加入你的好友。" : rawMessage;
    } else if (type == "invite") {
        d.title = L"世界邀請";
        d.body = rawMessage;
        if (d.body.empty()) d.body = sender + L" 邀請你加入世界「" + (worldName.empty() ? worldId : worldName) + L"」。";
        if (!inviteMessage.empty()) d.body += L"\n邀請訊息：" + inviteMessage;
        d.target = worldName.empty() ? worldId : worldName;
    } else if (type == "inviteresponse" || type == "invite-response") {
        d.title = L"邀請回覆";
        d.body = responseMessage.empty() ? rawMessage : responseMessage;
        if (d.body.empty()) d.body = sender + L" 回覆了你的邀請。";
        d.target = worldName.empty() ? worldId : worldName;
    } else if (type == "requestinvite" || type == "request-invite") {
        d.title = L"邀請請求";
        d.body = rawMessage.empty() ? sender + L" 請求你邀請他加入世界。" : rawMessage;
        if (!requestMessage.empty()) d.body += L"\n請求訊息：" + requestMessage;
        d.target = jsonText(details, "platform");
    } else if (type == "requestinviteresponse" || type == "request-invite-response") {
        d.title = L"邀請請求回覆";
        d.body = responseMessage.empty() ? rawMessage : responseMessage;
        if (d.body.empty()) d.body = sender + L" 回覆了你的邀請請求。";
    } else if (type == "boop") {
        d.title = uiText(L"Boop").c_str();
        d.body = rawMessage.empty() ? sender + uiText(L" 向你發送了 Boop。") : rawMessage;
        if (!emoji.empty()) d.body += L"\n" + uiText(L"表情：") + emoji;
        if (!emojiVersion.empty()) d.body += uiText(L" (版本 ") + emojiVersion + L")";
        if (!inventory.empty()) d.body += L"\n" + uiText(L"道具 ID：") + inventory;
    } else if (type == "votetokick" || type == "vote-to-kick") {
        d.title = L"踢出投票"; d.body = rawMessage;
        if (d.body.empty()) d.body = L"收到一則踢出投票通知。";
        d.target = jsonText(details, "userToKickId");
    } else {
        d.title = jsonText(item, "displayCategory", utf8ToWide(rawType));
        d.body = rawMessage;
        if (d.title.empty()) d.title = L"VRChat 通知";
        if (d.body.empty() && !groupName.empty()) d.body = groupName;
        if (d.target.empty()) d.target = groupName;
    }
    if (d.title.empty()) d.title = L"VRChat 通知";
    if (d.body.empty()) d.body = L"收到一則新的 VRChat 通知。";
    d.title = uiText(d.title);
    d.typeLabel = uiText(d.typeLabel);
    return d;
}
Json fetchNotifications() {
    Json::Array combined;
    std::set<std::string> seenIds;
    auto append = [&](const Json& response, int apiVersion) {
        const Json::Array* rows = findResponseArray(response);
        if (!rows) return;
        for (const auto& row : *rows) {
            Json copy = row;
            if (auto* object = std::get_if<Json::Object>(&copy.value)) (*object)["apiVersion"] = jsonNumber(apiVersion);
            std::string id = row.str("id");
            if (!id.empty() && !seenIds.insert(id).second) continue;
            combined.push_back(std::move(copy));
        }
    };
    // Legacy notifications include friend requests, invites, responses, and Boops.
    // Keep each request independent so one optional endpoint cannot block the other generation.
    bool anyEndpointSucceeded = false;
    std::string lastEndpointError;
    auto requestAndAppend = [&](const std::wstring& path, int version) {
        try { Json response = gApi.get(path); anyEndpointSucceeded = true; append(response, version); }
        catch (const std::exception& e) { lastEndpointError = e.what(); }
        catch (...) { lastEndpointError = "Unknown notification API error"; }
    };
    requestAndAppend(L"auth/user/notifications?n=100&offset=0", 1);
    // hidden=true is only meaningful for friend requests according to the API schema.
    // The main legacy feed already contains visible friend requests. Avoid polling
    // the hidden-request endpoint on every refresh; it is not needed for the inbox.

    // NotificationV2 carries current group, event, system and Boop notifications.
    requestAndAppend(L"notifications?n=100&offset=0", 2);
    if (!anyEndpointSucceeded) throw std::runtime_error(lastEndpointError.empty()
        ? "通知 API 無法連線；保留上一次通知快取。" : lastEndpointError);
    std::stable_sort(combined.begin(), combined.end(), [](const Json& a, const Json& b) {
        const std::string at = a.str("createdAt", a.str("created_at"));
        const std::string bt = b.str("createdAt", b.str("created_at"));
        return at > bt;
    });
    Json result; result.value = std::move(combined); return result;
}
std::vector<Json> findNewUnseenNotifications(const UiResult& previous, const Json& current) {
    std::vector<Json> found;
    const Json::Array* oldRows = findResponseArray(previous.json);
    const Json::Array* newRows = findResponseArray(current);
    if (!oldRows || !newRows) return found;
    std::set<std::string> known;
    for (const auto& row : *oldRows) { const std::string id = row.str("id"); if (!id.empty()) known.insert(id); }
    for (const auto& row : *newRows) {
        const std::string id = row.str("id");
        if (id.empty() || known.count(id)) continue;
        if (row.str("seen") == "true") continue;
        found.push_back(row);
    }
    std::reverse(found.begin(), found.end());
    return found;
}
bool isWebActive(const Json& j) {
    // Prefer the current platform/session signal. If the API omits it, use the
    // historical web platform only as a conservative fallback when the friend is
    // currently in the online/active result set but has no in-game location.
    const std::string currentPlatform = lowerAscii(j.str("platform"));
    if (currentPlatform == "web") return true;
    if (!currentPlatform.empty()) return false;
    std::string state = lowerAscii(j.str("state"));
    if (state.empty()) state = lowerAscii(j.str("status"));
    const std::string lastPlatform = lowerAscii(j.str("last_platform"));
    const std::string location = lowerAscii(j.str("location"));
    return lastPlatform == "web" && (state == "active" || state == "online") &&
        (location.empty() || location == "offline");
}
std::wstring friendPresence(const Json& j) {
    const std::string state = lowerAscii(j.str("state"));
    const std::string social = lowerAscii(j.str("status"));
    const std::string location = lowerAscii(j.str("location"));
    if (state == "offline" || social == "offline" || location == "offline") return L"離線";
    if (isWebActive(j)) return L"WEB 線上";
    if (state == "online" || state == "active" || social == "active" || social == "online" ||
        social == "join me" || social == "ask me" || social == "busy" ||
        social == "green" || social == "yellow" || social == "orange" || social == "red" || !location.empty())
        return L"VRChat 線上";
    return social.empty() ? (state.empty() ? L"未知" : utf8ToWide(state)) : utf8ToWide(j.str("status"));
}
int friendPresenceRank(const Json& j) {
    const std::wstring p = friendPresence(j);
    return (p == L"VRChat 線上" || p == L"WEB 線上") ? 0 : (p == L"離線" ? 2 : 1);
}
std::wstring friendLocationText(const Json& j) {
    const std::string location = j.str("location");
    if (location.empty() || location == "offline") return L"—";
    std::wstring world = jsonText(j, "locationWorldName");
    std::string instance;
    const size_t colon = location.find(':');
    if (colon != std::string::npos) instance = location.substr(colon + 1);
    if (!world.empty()) return world + (instance.empty() ? L"" : L"  [" + utf8ToWide(instance) + L"]");
    return utf8ToWide(location);
}
struct FriendAffinityRecord {
    double score = 0.0;
    long long sameRoomSeconds = 0;
    long long lastSample = 0;
    long long lastInteraction = 0;
    long long lastDecayDay = 0;
    std::string lastRoom;
};
std::mutex gAffinityMutex;
std::mt19937_64& affinityRng() {
    static std::mt19937_64 rng(static_cast<unsigned long long>(GetTickCount64()) ^
        (static_cast<unsigned long long>(std::time(nullptr)) << 17));
    return rng;
}
std::wstring affinitySectionName() {
    return L"Affinity_" + utf8ToWide(gCurrentUser.str("id"));
}
FriendAffinityRecord loadFriendAffinityUnlocked(const std::string& userId) {
    FriendAffinityRecord record;
    if (userId.empty() || gCurrentUser.str("id").empty()) return record;
    wchar_t buffer[2048]{};
    const std::wstring key = utf8ToWide(userId);
    const std::wstring ini = settingsIniPath();
    GetPrivateProfileStringW(affinitySectionName().c_str(), key.c_str(), L"", buffer,
        static_cast<DWORD>(std::size(buffer)), ini.c_str());
    if (!buffer[0]) return record;
    std::wstring raw(buffer);
    std::vector<std::wstring> parts;
    size_t pos = 0;
    while (pos <= raw.size()) {
        const size_t end = raw.find(L'|', pos);
        parts.push_back(raw.substr(pos, end == std::wstring::npos ? raw.size() - pos : end - pos));
        if (end == std::wstring::npos) break;
        pos = end + 1;
    }
    if (parts.size() >= 5) {
        record.score = std::max(0.0, std::min(100.0, _wtof(parts[0].c_str())));
        record.sameRoomSeconds = std::max(0LL, _wtoi64(parts[1].c_str()));
        record.lastSample = std::max(0LL, _wtoi64(parts[2].c_str()));
        record.lastInteraction = std::max(0LL, _wtoi64(parts[3].c_str()));
        record.lastDecayDay = std::max(0LL, _wtoi64(parts[4].c_str()));
        if (parts.size() >= 6) record.lastRoom = wideToUtf8(parts[5]);
    }
    return record;
}
void saveFriendAffinityUnlocked(const std::string& userId, const FriendAffinityRecord& record) {
    if (userId.empty() || gCurrentUser.str("id").empty()) return;
    std::wostringstream value;
    value.setf(std::ios::fixed); value << std::setprecision(6)
        << std::max(0.0, std::min(100.0, record.score)) << L'|'
        << record.sameRoomSeconds << L'|' << record.lastSample << L'|'
        << record.lastInteraction << L'|' << record.lastDecayDay << L'|'
        << utf8ToWide(record.lastRoom);
    const std::wstring ini = settingsIniPath();
    WritePrivateProfileStringW(affinitySectionName().c_str(), utf8ToWide(userId).c_str(), value.str().c_str(), ini.c_str());
}
void applyFriendAffinityDecayUnlocked(FriendAffinityRecord& record, long long now) {
    if (record.lastInteraction <= 0 || now <= record.lastInteraction + 3LL * 86400LL) return;
    const long long elapsedDays = (now - record.lastInteraction - 3LL * 86400LL) / 86400LL;
    if (elapsedDays > record.lastDecayDay) {
        record.score = std::max(0.0, record.score - 3.0 * static_cast<double>(elapsedDays - record.lastDecayDay));
        record.lastDecayDay = elapsedDays;
    }
}
void decayAllFriendAffinityRecords(long long now) {
    if (gCurrentUser.str("id").empty()) return;
    std::lock_guard<std::mutex> guard(gAffinityMutex);
    const std::wstring section = affinitySectionName();
    const std::wstring ini = settingsIniPath();
    std::vector<wchar_t> buffer(65536, L'\0');
    GetPrivateProfileSectionW(section.c_str(), buffer.data(), static_cast<DWORD>(buffer.size()), ini.c_str());
    std::vector<std::string> ids;
    for (const wchar_t* entry = buffer.data(); *entry; entry += std::wcslen(entry) + 1) {
        const wchar_t* equals = std::wcschr(entry, L'=');
        if (!equals || equals == entry) continue;
        ids.push_back(wideToUtf8(std::wstring(entry, equals)));
    }
    for (const std::string& id : ids) {
        FriendAffinityRecord record = loadFriendAffinityUnlocked(id);
        const double oldScore = record.score;
        const long long oldDay = record.lastDecayDay;
        applyFriendAffinityDecayUnlocked(record, now);
        if (record.score != oldScore || record.lastDecayDay != oldDay) saveFriendAffinityUnlocked(id, record);
    }
}
void addFriendAffinity(const std::string& userId, double minimum, double maximum) {
    if (userId.empty() || gCurrentUser.str("id").empty()) return;
    std::lock_guard<std::mutex> guard(gAffinityMutex);
    FriendAffinityRecord record = loadFriendAffinityUnlocked(userId);
    std::uniform_real_distribution<double> distribution(minimum, maximum);
    record.score = std::min(100.0, record.score + distribution(affinityRng()));
    record.lastInteraction = static_cast<long long>(std::time(nullptr));
    record.lastDecayDay = 0;
    saveFriendAffinityUnlocked(userId, record);
}
void updateFriendAffinitySnapshot(const Json& self, std::vector<Json>& friends) {
    const std::string selfLocation = self.str("location");
    std::wstring selfName = lowerCopy(jsonText(self, "displayName"));
    if (selfName.empty()) selfName = lowerCopy(jsonText(self, "username"));
    const long long now = static_cast<long long>(std::time(nullptr));
    std::lock_guard<std::mutex> guard(gAffinityMutex);
    for (Json& friendItem : friends) {
        const std::string id = friendItem.str("id");
        if (id.empty()) continue;
        FriendAffinityRecord record = loadFriendAffinityUnlocked(id);
        const std::string location = friendItem.str("location");
        const bool sameRoom = !selfLocation.empty() && selfLocation.rfind("wrld_", 0) == 0 && location == selfLocation;
        if (sameRoom) {
            if (record.lastSample > 0 && record.lastRoom == location && now >= record.lastSample && now - record.lastSample <= 180)
                record.sameRoomSeconds += now - record.lastSample;
            record.lastSample = now;
            record.lastRoom = location;
            record.lastInteraction = now;
            record.lastDecayDay = 0;
            while (record.sameRoomSeconds >= 12 * 60 * 60) {
                std::uniform_real_distribution<double> distribution(0.1, 0.4);
                record.score = std::min(100.0, record.score + distribution(affinityRng()));
                record.sameRoomSeconds -= 12 * 60 * 60;
            }
        } else {
            record.lastSample = 0;
            record.lastRoom.clear();
        }
        if (!selfName.empty()) {
            std::wstring material = lowerCopy(jsonText(friendItem, "pronouns") + L" " +
                jsonText(friendItem, "bio") + L" " + jsonText(friendItem, "statusDescription") + L" " + jsonText(friendItem, "status"));
            const Json* profile = friendItem.get("profile");
            if (profile) material += L" " + lowerCopy(jsonText(*profile, "bio") + L" " + jsonText(*profile, "pronouns"));
            if (material.find(selfName) != std::wstring::npos) {
                record.score = 100.0;
                record.lastInteraction = now;
                record.lastDecayDay = 0;
            }
        }
        applyFriendAffinityDecayUnlocked(record, now);
        saveFriendAffinityUnlocked(id, record);
        if (auto* object = std::get_if<Json::Object>(&friendItem.value))
            (*object)["localIntimacy"].value = record.score;
    }
}
void recordIncomingBoops(const std::vector<Json>& notifications) {
    const std::string account = gCurrentUser.str("id");
    if (account.empty()) return;
    const std::wstring section = L"BoopEvents_" + utf8ToWide(account);
    const std::wstring ini = settingsIniPath();
    for (const Json& item : notifications) {
        if (lowerAscii(item.str("type")) != "boop") continue;
        const std::string sender = item.str("senderUserId", item.str("senderId"));
        const std::string eventId = item.str("id");
        if (sender.empty() || eventId.empty()) continue;
        if (GetPrivateProfileIntW(section.c_str(), utf8ToWide(eventId).c_str(), 0, ini.c_str()) != 0) continue;
        WritePrivateProfileStringW(section.c_str(), utf8ToWide(eventId).c_str(), L"1", ini.c_str());
        addFriendAffinity(sender, 0.001, 0.01);
    }
}

std::wstring friendPlatformText(const Json& j) {
    std::string platform = j.str("platform");
    if (platform.empty()) platform = j.str("last_platform");
    if (platform == "standalonewindows") return L"Windows";
    if (platform == "android") return L"Android";
    if (platform == "ios") return L"iOS";
    if (platform == "web") return L"Web";
    return platform.empty() ? L"—" : utf8ToWide(platform);
}
void ensureFriendOrder() {
    // With paged loading, retain IDs from pages that are not currently in memory.
    // Only append newly encountered friends; do not prune unseen pages.
    std::vector<std::string> valid = gFriendOrder;
    valid.erase(std::remove(valid.begin(), valid.end(), std::string()), valid.end());
    for (const auto& f : gAllFriends) {
        const std::string id = f.str("id");
        if (!id.empty() && std::find(valid.begin(), valid.end(), id) == valid.end()) valid.push_back(id);
    }
    gFriendOrder.swap(valid);
}
std::wstring friendAddedLocalText(const Json& item) {
    const std::string id = item.str("id");
    if (id.empty()) return L"本機無資料";
    const std::wstring ini = settingsIniPath();
    const std::wstring accountKey = utf8ToWide(gCurrentUser.str("id") + "_" + id);
    wchar_t value[128]{};
    GetPrivateProfileStringW(L"FriendHistory", accountKey.c_str(), L"本機無資料", value, 128, ini.c_str());
    return value;
}
std::wstring arrayStrings(const Json& item, const std::string& key, const std::wstring& separator = L", ") {
    const Json* value = item.get(key);
    const auto* array = value ? value->array() : nullptr;
    if (!array || array->empty()) return L"";
    std::wstring out;
    for (const auto& part : *array) {
        std::string s;
        if (auto p = std::get_if<std::string>(&part.value)) s = *p;
        else s = serializeJson(part);
        if (!out.empty()) out += separator;
        out += utf8ToWide(s);
    }
    return out;
}
std::wstring formatTrimmedDecimal(double value, int precision = 3) {
    std::wostringstream out; out.setf(std::ios::fixed); out << std::setprecision(precision) << value;
    std::wstring text = out.str();
    while (!text.empty() && text.back() == L'0') text.pop_back();
    if (!text.empty() && text.back() == L'.') text.pop_back();
    if (text.empty() || text == L"-0") text = L"0";
    return text;
}

std::wstring activityEventText(const Json& item) {
    const std::wstring source = jsonText(item, "event", L"");
    const std::wstring statusPrefix = L"變更社交狀態：「";
    if (source.rfind(statusPrefix, 0) == 0) {
        const size_t close = source.find(L"」", statusPrefix.size());
        const std::wstring status = close == std::wstring::npos ? source.substr(statusPrefix.size()) : source.substr(statusPrefix.size(), close - statusPrefix.size());
        const std::wstring extra = close == std::wstring::npos ? L"" : source.substr(close + 1);
        if (gUiLanguage == 1) return L"ソーシャル状態を変更：「" + status + L"」" + extra;
        if (gUiLanguage == 2) return L"소셜 상태 변경: 「" + status + L"」" + extra;
        if (gUiLanguage == 3) return L"Changed social status: “" + status + L"”" + extra;
        return source;
    }
    return uiText(source);
}
std::string cachedWorldName(const std::string& worldId, bool fetchIfMissing);
void resolveActivityWorldNamesAsync(const std::vector<std::string>& worldIds, const std::string& accountId);
std::wstring activityWorldColumnText(const Json& item) {
    std::wstring name = jsonText(item, "worldName");
    if (name.empty()) {
        std::string worldId = item.str("worldId");
        if (worldId.empty()) {
            const std::string location = item.str("roomLocation", item.str("location"));
            if (location.rfind("wrld_", 0) == 0) worldId = location.substr(0, location.find(':'));
        }
        if (worldId.rfind("wrld_", 0) == 0) name = utf8ToWide(cachedWorldName(worldId, false));
    }
    if (!name.empty()) return name;
    const std::string location = item.str("roomLocation", item.str("location"));
    if (location == "private") return L"私人房間／位置未公開";
    if (location == "traveling") return L"旅行中";
    if (location.empty() || location == "offline") return L"離線／位置未公開";
    if (location.rfind("wrld_", 0) == 0) return L"世界名稱未快取";
    return utf8ToWide(location);
}

std::wstring columnValue(const Json& item, ViewKind view, int key) {
    const std::wstring id = utf8ToWide(item.str("id"));
    switch (key) {
    case COL_NAME:
        if (view == ViewKind::Worlds || view == ViewKind::FavoriteWorlds || view == ViewKind::UploadedWorlds) return jsonText(item, "name", L"(未命名世界)");
        if (view == ViewKind::FavoriteAvatars || view == ViewKind::UploadedAvatars) return jsonText(item, "name", L"(未命名 Avatar)");
        if (view == ViewKind::Notifications) return describeNotification(item).title;
        if (view == ViewKind::Overview) return jsonText(item, "displayName");
        if (view == ViewKind::PrintsStickers) return jsonText(item, "resourceDisplayName", jsonText(item, "note", L"(未命名項目)"));
        return jsonText(item, "displayName", L"(未命名使用者)");
    case COL_PRESENCE: return uiText(friendPresence(item));
    case COL_SOCIAL_STATUS: return uiText(statusLabel(item));
    case COL_DESCRIPTION: return jsonText(item, "statusDescription");
    case COL_LOCATION: return view == ViewKind::Activity ? activityWorldColumnText(item) : friendLocationText(item);
    case COL_VALUE: return view == ViewKind::Activity ? activityEventText(item) : jsonText(item, "value", jsonText(item, "statusDescription", jsonText(item, "event", L"")));
    case COL_PLATFORM: return friendPlatformText(item);
    case COL_USERNAME: return jsonText(item, "username");
    case COL_AUTHOR: return jsonText(item, "authorName", jsonText(item, "authorId"));
    case COL_CAPACITY: return uiText(L"容量") + L" " + utf8ToWide(item.str("capacity", "?"));
    case COL_RELEASE: return view == ViewKind::PrintsStickers ? jsonText(item, "resourceKind", L"未分類") : jsonText(item, "releaseStatus");
    case COL_SENDER: return describeNotification(item).sender;
    case COL_DATE:
        if (view == ViewKind::Activity) return jsonText(item, "time", L"");
        if (view == ViewKind::UploadedAvatars || view == ViewKind::UploadedWorlds) return uiText(jsonText(item, "created_at", jsonText(item, "updated_at", L"資料未提供")));
        if (view == ViewKind::PrintsStickers) return uiText(jsonText(item, "timestamp", jsonText(item, "createdAt", L"資料未提供")));
        return describeNotification(item).date;
    case COL_MESSAGE: return describeNotification(item).body;
    case COL_TARGET:
        if (view == ViewKind::PrintsStickers) return jsonText(item, "worldName", L"—");
        return describeNotification(item).target;
    case COL_READ_STATE: return uiText(describeNotification(item).readState);
    case COL_ID: return id;
    case COL_FRIEND_ADDED: return friendAddedLocalText(item);
    case COL_DATE_JOINED: return uiText(jsonText(item, "date_joined", L"資料未提供"));
    case COL_VRCPLUS: {
        if (item.has("isVRCPlus")) return uiText(item.str("isVRCPlus") == "true" ? L"是" : L"否");
        const std::wstring tags = arrayStrings(item, "tags", L"|");
        if (tags.find(L"system_supporter") != std::wstring::npos) return uiText(L"是（標記）");
        return uiText(L"未知");
    }
    case COL_FAVORITE: {
        if (view == ViewKind::FavoriteFriends || view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars) return L"是";
        if (item.has("isFavorite")) return item.str("isFavorite") == "true" ? L"是" : L"否";
        if (!item.str("favoriteId").empty()) return L"是";
        const Json* groups = item.get("friendGroupNames");
        if (!groups) groups = item.get("favoriteGroupNames");
        const auto* arr = groups ? groups->array() : nullptr;
        return uiText(arr && !arr->empty() ? L"是" : (groups ? L"否" : L"未知"));
    }
    case COL_FAVORITE_FOLDERS: {
        const std::string keyName = item.has("friendGroupNames") ? "friendGroupNames" : "favoriteGroupNames";
        if (!item.has(keyName)) return uiText(L"資料未提供");
        const std::wstring groups = arrayStrings(item, keyName);
        return groups.empty() ? L"N/A" : groups;
    }
    case COL_LAST_LOGIN: return uiText(jsonText(item, "last_login", L"資料未提供"));
    case COL_DISCORD: {
        if (item.has("discordId")) return item.str("discordId").empty() ? L"未綁定" : L"已綁定";
        const Json* details = item.get("discordDetails");
        if (details && details->has("id")) return uiText(details->str("id").empty() ? L"未綁定" : L"已綁定");
        return uiText(L"資料未提供");
    }
    case COL_STATUS_INDICATOR: return L"";
    case COL_INTIMACY: {
        const Json* value = item.get("localIntimacy");
        const double score = value ? (std::get_if<double>(&value->value) ? *std::get_if<double>(&value->value) : 0.0) : 0.0;
        return formatTrimmedDecimal(score) + L"%";
    }
    default: return L"";
    }
}
void appendOptionalColumns(std::vector<ColumnDef>& cols, bool includeFriendAdded) {
    if (includeFriendAdded && gColumnFriendAdded) cols.push_back({COL_FRIEND_ADDED, L"加入好友時間（本機）", 150});
    if (gColumnDateJoined) cols.push_back({COL_DATE_JOINED, L"加入 VRChat", 135});
    if (gColumnVrcPlus) cols.push_back({COL_VRCPLUS, L"VRC+", 70});
    if (gColumnFavorite) cols.push_back({COL_FAVORITE, L"已收藏", 75});
    if (gColumnFavoriteFolders) cols.push_back({COL_FAVORITE_FOLDERS, L"收藏夾", 180});
    if (gColumnLastLogin) cols.push_back({COL_LAST_LOGIN, L"最後上線", 145});
    if (gColumnDiscord) cols.push_back({COL_DISCORD, L"Discord", 90});
}
std::wstring columnSectionKey(ViewKind view) { return L"View" + std::to_wstring(static_cast<int>(view)); }
void updateSortHeaderIndicator() {
    if (!gList || gColumnDefs.empty()) return;
    const int ix = std::min(15, std::max(0, static_cast<int>(gView)));
    const int selectedKey = gHeaderSortKey[ix];
    for (int i = 0; i < static_cast<int>(gColumnDefs.size()); ++i) {
        std::wstring title = gColumnDefs[i].title;
        if (gColumnDefs[i].key == selectedKey) title += gHeaderSortAscending[ix] ? L"  ▲" : L"  ▼";
        title = uiText(title);
        LVCOLUMNW col{}; col.mask = LVCF_TEXT; col.pszText = const_cast<LPWSTR>(title.c_str());
        ListView_SetColumn(gList, i, &col);
    }
}
void loadColumnSort(ViewKind view) {
    const int ix = std::min(15, std::max(0, static_cast<int>(view)));
    const std::wstring ini = settingsIniPath();
    const std::wstring base = columnSectionKey(view);
    const std::wstring keyName = base + L"SortKey";
    const std::wstring ascName = base + L"SortAscending";
    gHeaderSortKey[ix] = GetPrivateProfileIntW(L"ColumnSort", keyName.c_str(), gHeaderSortKey[ix], ini.c_str());
    gHeaderSortAscending[ix] = GetPrivateProfileIntW(L"ColumnSort", ascName.c_str(), gHeaderSortAscending[ix] ? 1 : 0, ini.c_str()) != 0;
}
void saveColumnSort(ViewKind view) {
    const int ix = std::min(15, std::max(0, static_cast<int>(view)));
    const std::wstring ini = settingsIniPath();
    const std::wstring base = columnSectionKey(view);
    WritePrivateProfileStringW(L"ColumnSort", (base + L"SortKey").c_str(), std::to_wstring(gHeaderSortKey[ix]).c_str(), ini.c_str());
    WritePrivateProfileStringW(L"ColumnSort", (base + L"SortAscending").c_str(), gHeaderSortAscending[ix] ? L"1" : L"0", ini.c_str());
}
void saveCurrentColumnOrder() {
    if (!gList || gColumnDefs.empty()) return;
    const int count = static_cast<int>(gColumnDefs.size());
    std::vector<int> order(count);
    if (!ListView_GetColumnOrderArray(gList, count, order.data())) return;
    std::wstring value;
    for (int i = 0; i < count; ++i) { if (i) value += L","; value += std::to_wstring(order[i]); }
    const std::wstring ini = settingsIniPath();
    WritePrivateProfileStringW(L"ColumnOrder", columnSectionKey(gView).c_str(), value.c_str(), ini.c_str());
}
void setupColumnsForView(ViewKind view) {
    if (!gList) return;
    std::vector<ColumnDef> cols;
    if (view == ViewKind::Overview) cols = {{COL_NAME,L"項目",150},{COL_VALUE,L"內容",520}};
    else if (view == ViewKind::Friends || view == ViewKind::OnlineFriends || view == ViewKind::WebOnlineFriends) {
        cols = {{COL_NAME,L"好友",190},{COL_PRESENCE,L"在線狀態",95},{COL_SOCIAL_STATUS,L"社交狀態",100},
            {COL_DESCRIPTION,L"狀態訊息",180},{COL_LOCATION,L"目前位置",230},{COL_PLATFORM,L"平台",90}};
        appendOptionalColumns(cols, true); cols.push_back({COL_ID,L"使用者 ID",300});
    } else if (view == ViewKind::FriendLocations) {
        // Status LED is painted inside the friend-name cell, immediately before
        // the name. Do not reserve a separate indicator column.
        cols = {{COL_NAME,L"好友",200},{COL_PRESENCE,L"狀態",90},{COL_LOCATION,L"所在房間",230},
            {COL_DATE,L"在此房間時間",110},{COL_PLATFORM,L"平台",90},{COL_INTIMACY,L"親密值（本機）",115},{COL_ID,L"使用者 ID",260}};
    } else if (view == ViewKind::FavoriteFriends) {
        cols = {{COL_NAME,L"收藏好友",190},{COL_PRESENCE,L"在線狀態",95}};
        appendOptionalColumns(cols, true); cols.push_back({COL_ID,L"使用者 ID",300});
    } else if (view == ViewKind::Users) {
        cols = {{COL_NAME,L"使用者",190},{COL_USERNAME,L"帳號名稱",150}};
        appendOptionalColumns(cols, false); cols.push_back({COL_ID,L"使用者 ID",300});
    } else if (view == ViewKind::Worlds || view == ViewKind::FavoriteWorlds) {
        cols = {{COL_NAME,L"世界",230},{COL_AUTHOR,L"作者",160},{COL_CAPACITY,L"容量",90}};
        if (gColumnFavorite) cols.push_back({COL_FAVORITE,L"已收藏",75});
        if (gColumnFavoriteFolders) cols.push_back({COL_FAVORITE_FOLDERS,L"收藏夾",180});
        cols.push_back({COL_ID,L"世界 ID",300});
    } else if (view == ViewKind::FavoriteAvatars) {
        cols = {{COL_NAME,L"Avatar",230},{COL_AUTHOR,L"作者",160},{COL_RELEASE,L"發布狀態",100}};
        if (gColumnFavorite) cols.push_back({COL_FAVORITE,L"已收藏",75});
        if (gColumnFavoriteFolders) cols.push_back({COL_FAVORITE_FOLDERS,L"收藏夾",180});
        cols.push_back({COL_ID,L"Avatar ID",300});
    } else if (view == ViewKind::Notifications) {
        cols = {{COL_NAME,L"通知類型",135},{COL_SENDER,L"寄件者",150},{COL_DATE,L"時間",150},
            {COL_MESSAGE,L"內容",300},{COL_TARGET,L"目標",190},{COL_READ_STATE,L"讀取狀態",90},{COL_ID,L"通知 ID",300}};
    } else if (view == ViewKind::Activity) {
        cols = {{COL_DATE,L"時間",155},{COL_NAME,L"好友",170},{COL_VALUE,L"動態",330},{COL_LOCATION,L"世界名稱",260},{COL_ID,L"使用者 ID",280}};
    } else if (view == ViewKind::UploadedAvatars) {
        cols = {{COL_NAME,L"已上傳 Avatar",230},{COL_AUTHOR,L"作者",160},{COL_RELEASE,L"發布狀態",100},{COL_DATE,L"建立時間",150},{COL_ID,L"Avatar ID",300}};
    } else if (view == ViewKind::UploadedWorlds) {
        cols = {{COL_NAME,L"已上傳世界",230},{COL_AUTHOR,L"作者",160},{COL_CAPACITY,L"容量",90},{COL_RELEASE,L"發布狀態",100},{COL_DATE,L"建立時間",150},{COL_ID,L"世界 ID",300}};
    } else if (view == ViewKind::PrintsStickers) {
        cols = {{COL_NAME,L"拍立得／貼圖",230},{COL_RELEASE,L"類型",90},{COL_TARGET,L"相關世界",190},{COL_DATE,L"時間",150},{COL_ID,L"項目 ID",300}};
    }
    gColumnDefs = std::move(cols);
    // Clear old rows before changing image-list dimensions. Common Controls can
    // otherwise retain the previous 48x36 image-list row height after previews
    // are switched off.
    const bool useSmallImages = resourcePreviewEnabled(view) || friendPreviewEnabled(view);
    ListView_DeleteAllItems(gList);
    ListView_SetImageList(gList, nullptr, LVSIL_SMALL);
    if (useSmallImages) {
        ensureResourceImageList();
        if (gResourceImageList) ListView_SetImageList(gList, gResourceImageList, LVSIL_SMALL);
    } else {
        // An explicit 16x16 list resets the common-control row metric after a
        // 48x36 preview list has been detached; a nullptr leaves stale height.
        ensureCompactListImageList();
        if (gCompactListImageList) ListView_SetImageList(gList, gCompactListImageList, LVSIL_SMALL);
    }
    const VrcThemePalette listPalette = VrcClassicGetThemePalette(gUiTheme);
    const COLORREF nativeListBack = VrcClassicIsCustomTheme(gUiTheme)
        ? listPalette.surface : GetSysColor(COLOR_WINDOW);
    ListView_SetBkColor(gList, nativeListBack);
    ListView_SetTextBkColor(gList, nativeListBack);
    ListView_SetTextColor(gList, VrcClassicIsCustomTheme(gUiTheme)
        ? listPalette.text : GetSysColor(COLOR_WINDOWTEXT));
    while (ListView_DeleteColumn(gList, 0)) {}
    LVCOLUMNW col{}; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM | LVCF_FMT;
    for (int i = 0; i < static_cast<int>(gColumnDefs.size()); ++i) {
        const std::wstring localizedTitle = uiText(gColumnDefs[i].title);
        col.pszText = const_cast<LPWSTR>(localizedTitle.c_str()); col.cx = gColumnDefs[i].width; col.iSubItem = i;
        col.fmt = gColumnDefs[i].key == COL_STATUS_INDICATOR ? LVCFMT_CENTER : LVCFMT_LEFT;
        ListView_InsertColumn(gList, i, &col);
    }
    loadColumnSort(view);
    // Activity is intentionally immutable in sort order: newest event first,
    // newest entry at the top. A saved header-sort preference must not reverse it.
    if (view == ViewKind::Activity) {
        const int ix = std::min(15, std::max(0, static_cast<int>(view)));
        gHeaderSortKey[ix] = COL_DATE;
        gHeaderSortAscending[ix] = false;
        saveColumnSort(view);
    }
    if (!gColumnDefs.empty()) {
        const std::wstring ini = settingsIniPath(); wchar_t saved[512]{};
        GetPrivateProfileStringW(L"ColumnOrder", columnSectionKey(view).c_str(), L"", saved, 512, ini.c_str());
        if (saved[0]) {
            std::vector<int> order; std::wstring raw(saved); size_t pos = 0;
            while (pos < raw.size()) { size_t end = raw.find(L',', pos); if (end == std::wstring::npos) end = raw.size(); int n = _wtoi(raw.substr(pos,end-pos).c_str()); order.push_back(n); pos = end + 1; }
            if (order.size() == gColumnDefs.size()) ListView_SetColumnOrderArray(gList, static_cast<int>(order.size()), order.data());
        }
    }
    DWORD listStyles = LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER | LVS_EX_HEADERDRAGDROP;
    if (useSmallImages) listStyles |= LVS_EX_SUBITEMIMAGES;
    SendMessageW(gList, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_SUBITEMIMAGES, listStyles);
    updateSortHeaderIndicator();
}
void insertDynamicRow(const Json& item, int index, ViewKind view, int groupId = -1) {
    if (gColumnDefs.empty()) setupColumnsForView(view);
    LVITEMW lv{}; lv.mask = LVIF_TEXT; lv.iItem = index;
    if (groupId >= 0) { lv.mask |= LVIF_GROUPID; lv.iGroupId = groupId; }
    const std::wstring first = gColumnDefs.empty() ? L"" : columnValue(item, view, gColumnDefs[0].key);
    lv.pszText = const_cast<LPWSTR>(first.c_str());
    const std::string imageUrl = friendPreviewEnabled(view) ? friendImageUrl(view, item) :
        (resourcePreviewEnabled(view) ? resourceImageUrl(view, item) : std::string());
    if (friendPreviewEnabled(view)) beginFriendBannerFetch(item.str("id"));
    const auto imageIt = imageUrl.empty() ? gResourceImageIndices.end() : gResourceImageIndices.find(imageUrl);
    const int imageIndex = imageIt == gResourceImageIndices.end() ? gResourceImagePlaceholder : imageIt->second;
    const bool showFriendImage = friendPreviewEnabled(view) && gResourceImageList;
    int nameSubItem = 0;
    for (size_t i = 0; i < gColumnDefs.size(); ++i) if (gColumnDefs[i].key == COL_NAME) { nameSubItem = static_cast<int>(i); break; }
    if (gResourceImageList && nameSubItem == 0 && (showFriendImage || !imageUrl.empty())) {
        lv.mask |= LVIF_IMAGE;
        lv.iImage = imageIndex;
    }
    const int row = ListView_InsertItem(gList, &lv);
    if (gResourceImageList && nameSubItem > 0 && (showFriendImage || !imageUrl.empty())) {
        LVITEMW imageItem{}; imageItem.mask = LVIF_IMAGE; imageItem.iItem = row; imageItem.iSubItem = nameSubItem; imageItem.iImage = imageIndex;
        ListView_SetItem(gList, &imageItem);
    }
    if (!imageUrl.empty() && imageIt == gResourceImageIndices.end()) {
        const bool square = (view == ViewKind::PrintsStickers && jsonText(item, "resourceKind") == L"貼圖");
        beginResourceImageDownload(imageUrl, square);
    }
    for (int col = 1; col < static_cast<int>(gColumnDefs.size()); ++col) {
        const std::wstring value = columnValue(item, view, gColumnDefs[col].key);
        ListView_SetItemText(gList, row, col, const_cast<LPWSTR>(value.c_str()));
    }
}
void saveFriendAddedTime(const std::string& userId) {
    if (userId.empty()) return;
    wchar_t existing[128]{}; const std::wstring ini = settingsIniPath();
    const std::wstring key = utf8ToWide(gCurrentUser.str("id") + "_" + userId);
    GetPrivateProfileStringW(L"FriendHistory", key.c_str(), L"", existing, 128, ini.c_str());
    if (existing[0]) return;
    SYSTEMTIME st{}; GetLocalTime(&st);
    wchar_t date[64]{}; swprintf_s(date, L"%04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    WritePrivateProfileStringW(L"FriendHistory", key.c_str(), date, ini.c_str());
}
void sortJsonRows(std::vector<Json>& rows, ViewKind view) {
    const int ix = std::min(15, std::max(0, static_cast<int>(view)));
    const int key = gHeaderSortKey[ix];
    if (key < 0) return;
    const bool asc = gHeaderSortAscending[ix];
    std::stable_sort(rows.begin(), rows.end(), [&](const Json& a, const Json& b) {
        const std::wstring av = lowerCopy(columnValue(a, view, key));
        const std::wstring bv = lowerCopy(columnValue(b, view, key));
        return asc ? av < bv : av > bv;
    });
}
void rebuildCurrentRows() {
    if (!gList) return;
    const int top = ListView_GetTopIndex(gList);
    int selected = ListView_GetNextItem(gList, -1, LVNI_SELECTED);
    std::string selectedId;
    if (selected >= 0 && selected < static_cast<int>(gRows.size())) selectedId = gRows[selected].str("id");
    SendMessageW(gList, WM_SETREDRAW, FALSE, 0); ListView_DeleteAllItems(gList);
    for (int i=0; i<static_cast<int>(gRows.size()); ++i) insertDynamicRow(gRows[i], i, gView);
    if (!selectedId.empty()) for (int i=0;i<static_cast<int>(gRows.size());++i) if (gRows[i].str("id")==selectedId) { ListView_SetItemState(gList,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED); break; }
    if (top >= 0 && ListView_GetItemCount(gList) > 0) {
        const int restore = (std::min)(top, ListView_GetItemCount(gList) - 1);
        ListView_EnsureVisible(gList, restore, FALSE);
        RECT itemRect{};
        if (ListView_GetItemRect(gList, restore, &itemRect, LVIR_BOUNDS) && itemRect.top != 0)
            ListView_Scroll(gList, 0, itemRect.top);
    }
    SendMessageW(gList, WM_SETREDRAW, TRUE, 0); RedrawWindow(gList,nullptr,nullptr,RDW_INVALIDATE|RDW_NOERASE);
}

void addFriendListRow(const Json& friendJson, int index) {
    insertDynamicRow(friendJson, index, gView);
}
void renderFriends(const std::wstring& search = L"", const std::string& selectId = "") {
    clearRows();
    loadFriendSettings();
    ensureFriendOrder();
    std::vector<Json> visible;
    visible.reserve(gAllFriends.size());
    for (const auto& f : gAllFriends) {
        if (gView == ViewKind::OnlineFriends && isWebActive(f)) continue;
        if (gView == ViewKind::WebOnlineFriends && !isWebActive(f)) continue;
        const std::wstring hay = jsonText(f, "displayName") + L" " + jsonText(f, "username") + L" " +
            utf8ToWide(f.str("id")) + L" " + jsonText(f, "statusDescription") + L" " +
            friendLocationText(f) + L" " + friendPlatformText(f) + L" " + friendPresence(f) + L" " + statusLabel(f);
        if (containsInsensitive(hay, search)) visible.push_back(f);
    }
    auto nameKey = [](const Json& j) { return lowerCopy(jsonText(j, "displayName")); };
    if (gFriendSortMode == 0) {
        std::stable_sort(visible.begin(), visible.end(), [](const Json& a, const Json& b) {
            auto ia = std::find(gFriendOrder.begin(), gFriendOrder.end(), a.str("id"));
            auto ib = std::find(gFriendOrder.begin(), gFriendOrder.end(), b.str("id"));
            return ia < ib;
        });
    } else if (gFriendSortMode == 1) {
        std::stable_sort(visible.begin(), visible.end(), [&](const Json& a, const Json& b) { return nameKey(a) < nameKey(b); });
    } else if (gFriendSortMode == 2) {
        std::stable_sort(visible.begin(), visible.end(), [&](const Json& a, const Json& b) {
            int ra = friendPresenceRank(a), rb = friendPresenceRank(b);
            return ra != rb ? ra < rb : nameKey(a) < nameKey(b);
        });
    } else if (gFriendSortMode == 3) {
        std::stable_sort(visible.begin(), visible.end(), [&](const Json& a, const Json& b) { return lowerCopy(friendLocationText(a)) < lowerCopy(friendLocationText(b)); });
    } else if (gFriendSortMode == 4) {
        std::stable_sort(visible.begin(), visible.end(), [&](const Json& a, const Json& b) { return lowerCopy(friendPlatformText(a)) < lowerCopy(friendPlatformText(b)); });
    }
    sortJsonRows(visible, gView);
    int i = 0;
    for (const auto& f : visible) {
        gRows.push_back(f);
        addFriendListRow(f, i);
        if (!selectId.empty() && f.str("id") == selectId) ListView_SetItemState(gList, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        ++i;
    }
    const bool canReorder = gView == ViewKind::Friends && gFriendSortMode == 0 && !visible.empty();
    if (gMoveUp) EnableWindow(gMoveUp, canReorder);
    if (gMoveDown) EnableWindow(gMoveDown, canReorder);
    const wchar_t* category = gView == ViewKind::OnlineFriends ? L"VRChat 線上" :
        (gView == ViewKind::WebOnlineFriends ? L"WEB 線上" : L"所有好友");
    std::wstring status = std::wstring(category) + L"：";
    if (gPageTotalPages > 0) status += L"第 " + std::to_wstring(gCurrentPage + 1) + L" / " + std::to_wstring(gPageTotalPages) + L" 頁，";
    else status += L"第 " + std::to_wstring(gCurrentPage + 1) + L" 頁，";
    status += L"顯示 " + std::to_wstring(i) + L" 位好友。";
    if (gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends)
        status += L"（頁碼依活躍好友來源計算，再按平台分類）";
    if (gPageHasNext) status += L" 可按「下一頁」載入更多。";
    if (!search.empty()) status += L" 搜尋僅篩選目前載入的頁面。";
    status += L" 雙擊好友可查看詳細資料。";
    if (gView == ViewKind::Friends) status += L" 自訂排序可用上移／下移調整。";
    setStatus(status);
    updatePagingControls();
}
void finishFriendDrag(bool commit) {
    if (!gFriendDragActive) return;
    // Copy drag state and clear the active flag BEFORE ReleaseCapture. Win32
    // sends WM_CAPTURECHANGED synchronously, so clearing afterwards can recurse.
    const std::string sourceId = gFriendDragSourceId;
    const int target = gFriendDragTarget;
    gFriendDragActive = false;
    gFriendDragSource = -1; gFriendDragTarget = -1; gFriendDragSourceId.clear();
    if (gFriendDragImage) {
        ImageList_DragLeave(gList);
        ImageList_EndDrag();
        ImageList_Destroy(gFriendDragImage);
        gFriendDragImage = nullptr;
    }
    if (GetCapture() == gMain) ReleaseCapture();
    if (!commit || gView != ViewKind::Friends || gFriendSortMode != 0 || sourceId.empty() || target < 0 || target >= static_cast<int>(gRows.size())) return;
    const std::string targetId = gRows[target].str("id");
    if (targetId.empty() || targetId == sourceId) return;
    auto sourceIt = std::find(gFriendOrder.begin(), gFriendOrder.end(), sourceId);
    auto targetIt = std::find(gFriendOrder.begin(), gFriendOrder.end(), targetId);
    if (sourceIt == gFriendOrder.end() || targetIt == gFriendOrder.end()) return;
    RECT targetRect{}; ListView_GetItemRect(gList, target, &targetRect, LVIR_BOUNDS);
    POINT cursor{}; GetCursorPos(&cursor); ScreenToClient(gList, &cursor);
    const bool placeAfter = cursor.y >= (targetRect.top + targetRect.bottom) / 2;
    std::string moving = *sourceIt;
    gFriendOrder.erase(sourceIt);
    targetIt = std::find(gFriendOrder.begin(), gFriendOrder.end(), targetId);
    if (targetIt == gFriendOrder.end()) gFriendOrder.push_back(moving);
    else if (placeAfter) gFriendOrder.insert(targetIt + 1, moving);
    else gFriendOrder.insert(targetIt, moving);
    saveFriendSettings();
    renderFriends(getText(gSearch), sourceId);
}

void moveSelectedFriend(int direction) {
    if (gView != ViewKind::Friends || gFriendSortMode != 0) return;
    int selected = ListView_GetNextItem(gList, -1, LVNI_SELECTED);
    int target = selected + direction;
    if (selected < 0 || target < 0 || target >= static_cast<int>(gRows.size())) {
        MessageBeep(MB_ICONWARNING); return;
    }
    const std::string a = gRows[selected].str("id"), b = gRows[target].str("id");
    auto ia = std::find(gFriendOrder.begin(), gFriendOrder.end(), a);
    auto ib = std::find(gFriendOrder.begin(), gFriendOrder.end(), b);
    if (ia == gFriendOrder.end() || ib == gFriendOrder.end()) return;
    std::iter_swap(ia, ib);
    saveFriendSettings();
    renderFriends(getText(gSearch), a);
}

std::wstring getText(HWND h) {
    int n = GetWindowTextLengthW(h); std::wstring s(n + 1, L'\0'); GetWindowTextW(h, &s[0], n + 1); s.resize(n); return s;
}
void setStatus(const std::wstring& text) {
    if (gStatus) {
        const std::wstring localized = uiText(text);
        SendMessageW(gStatus, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(localized.c_str()));
    }
}
void applyClassic(HWND h) { if (h) SetWindowTheme(h, L"", L""); }
void setFont(HWND h) { if (h && gFont) SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); }
HFONT createApplicationFont() {
    gUiFontFace = L"MS Shell Dlg";
    if (gUiLanguage == 2) {
        // MS Shell Dlg can resolve to a Japanese-only face on a Japanese Windows 7
        // installation. Probe real Hangul glyph coverage before choosing a face;
        // this prevents the Korean tab labels and controls from becoming black boxes.
        const wchar_t* candidates[] = {L"Malgun Gothic", L"맑은 고딕", L"Gulim", L"굴림", L"Batang", L"바탕", L"Dotum", L"돋움", L"GulimChe", L"Arial Unicode MS"};
        HDC dc = GetDC(nullptr);
        for (const wchar_t* face : candidates) {
            HFONT candidate = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                HANGUL_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE, face);
            if (!candidate) continue;
            HGDIOBJ oldFont = dc ? SelectObject(dc, candidate) : nullptr;
            const wchar_t sample[] = L"한국어 설정";
            WORD glyphs[6]{};
            const DWORD count = dc ? GetGlyphIndicesW(dc, sample, 6, glyphs, GGI_MARK_NONEXISTING_GLYPHS) : GDI_ERROR;
            bool covered = count != GDI_ERROR;
            if (covered) for (WORD glyph : glyphs) if (glyph == 0xFFFF) { covered = false; break; }
            if (dc && oldFont) SelectObject(dc, oldFont);
            if (covered) { gUiFontFace = face; if (dc) ReleaseDC(nullptr, dc); return candidate; }
            DeleteObject(candidate);
        }
        if (dc) ReleaseDC(nullptr, dc);
    }
    return CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        gUiLanguage == 2 ? HANGUL_CHARSET : DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, gUiFontFace.c_str());
}

void postResult(UiResult* r) {
    if (!gMain || !IsWindow(gMain) || !PostMessageW(gMain, WM_APP_RESULT, 0, reinterpret_cast<LPARAM>(r))) delete r;
}
void runAsync(std::function<void()> fn, bool expectLongLocalWait = false, bool oneWayRequest = false) {
    bool expected = false;
    if (!gBusy.compare_exchange_strong(expected, true)) { MessageBeep(MB_ICONWARNING); return; }
    EnableWindow(gLogin, FALSE); EnableWindow(gUser, FALSE); EnableWindow(gPass, FALSE);
    EnableWindow(gRememberAccount, FALSE); EnableWindow(gRememberPassword, FALSE);
    EnableWindow(gSearch, FALSE); EnableWindow(gSearchButton, FALSE); EnableWindow(gRefresh, FALSE);
    EnableWindow(gTree, FALSE); EnableWindow(gList, FALSE);
    EnableWindow(gSort, FALSE); EnableWindow(gMoveUp, FALSE); EnableWindow(gMoveDown, FALSE);
    EnableWindow(gPageSizeCombo, FALSE); EnableWindow(gPagePrevious, FALSE); EnableWindow(gPageNext, FALSE);
    EnableWindow(gPageJumpEdit, FALSE); EnableWindow(gPageJumpButton, FALSE); EnableWindow(gPageJumpBackButton, FALSE);
    gTransferLongLocalWait = expectLongLocalWait;
    gTransferOneWayRequest = oneWayRequest;
    setTransferPanelVisible(true);
    setStatus(L"正在連線至 VRChat API...");
    std::thread([fn = std::move(fn)]() mutable {
        try { fn(); }
        catch (const std::exception& e) { auto* r = new UiResult{ResultKind::Error}; r->message = utf8ToWide(e.what()); postResult(r); }
    }).detach();
}
void restoreSavedSession() {
    const std::wstring username = getText(gUser);
    if (username.empty()) return;
    std::wstring cookie;
    if (!readStoredSessionCookie(username, cookie)) return;
    std::wstring cookieCopy = cookie;
    wipeSecret(cookie);
    runAsync([username, cookieCopy]() mutable {
        try {
            gApi.setCookieString(cookieCopy);
            Json user = gApi.get(L"auth/user");
            if (user.str("id").empty()) throw std::runtime_error("SESSION_EXPIRED: 保存的登入工作階段沒有回傳有效使用者資料");
            const std::wstring refreshed = gApi.cookieString();
            if (!refreshed.empty()) writeStoredSessionCookie(username, refreshed);
            auto* result = new UiResult{ResultKind::Login};
            result->json = std::move(user);
            result->restoredSession = true;
            postResult(result);
        } catch (const std::exception& e) {
            const std::string message = e.what();
            const bool rejected = message.find("HTTP 401") != std::string::npos ||
                message.find("HTTP 403") != std::string::npos ||
                message.find("SESSION_EXPIRED:") != std::string::npos;
            auto* result = new UiResult{rejected ? ResultKind::SessionExpired : ResultKind::Error};
            result->message = utf8ToWide(message);
            if (rejected) {
                gApi.clearCookies();
                deleteStoredSessionCookie(username);
            }
            postResult(result);
        }
        wipeSecret(cookieCopy);
    }, true);
    setStatus(L"正在恢復先前保存的 VRChat 登入工作階段…");
}

std::wstring statusLabel(const Json& j) {
    const std::string state = lowerAscii(j.str("state"));
    const std::string social = lowerAscii(j.str("status"));
    if (state == "offline" || social == "offline") return L"離線";
    // Prefer the social-presence value when it is more specific than the
    // generic online/active state returned alongside it by the API.
    const std::string low = !social.empty() ? social : state;
    if (low == "join me") return L"Join Me";
    if (low == "ask me") return L"Ask Me";
    if (low == "busy") return L"忙碌";
    if (low == "yellow") return L"離開";
    if (low == "green") return L"在線";
    if (low == "orange") return L"忙碌";
    if (low == "red") return L"請勿打擾";
    if (low == "active" || low == "online" || state == "active" || state == "online") return L"線上";
    if (!social.empty()) return utf8ToWide(j.str("status"));
    return state.empty() ? L"—" : utf8ToWide(j.str("state"));
}
void clearRows() {
    if (gList) {
        ListView_DeleteAllItems(gList);
        ListView_RemoveAllGroups(gList);
        ListView_EnableGroupView(gList, FALSE);
    }
    gRows.clear();
}
void renderOverview(const Json& j) {
    if (gView != ViewKind::Overview) { gView = ViewKind::Overview; setupColumnsForView(gView); }
    clearRows();
    const Json* profile = j.get("profile");
    const Json* nestedProfile = profile ? profile->get("profile") : nullptr;
    if (nestedProfile) profile = nestedProfile;
    const Json* avatar = j.get("currentAvatarDetails");
    const Json* world = j.get("currentWorld");
    const Json* instance = j.get("currentInstance");
    const Json* owner = j.get("currentInstanceOwner");
    const Json* represented = j.get("representedGroup");

    std::string bannerUrl = j.str("bannerUrl");
    if (bannerUrl.empty() && profile) bannerUrl = profile->str("bannerUrl", profile->str("bannerCustomUrl"));
    if (bannerUrl != gOverviewBannerUrl) {
        gOverviewBannerUrl = bannerUrl;
        gOverviewBannerBitmap.reset();
        gOverviewBannerError.clear();
        gOverviewBannerPending = false;
        requestOverviewBannerImage(gOverviewBannerUrl);
    }

    // A two-column property list grouped like a classic Windows account/details
    // panel. The joined-groups section starts collapsed to keep the overview tidy.
    bool groupViewAvailable = ListView_EnableGroupView(gList, TRUE) >= 0;
    int bootstrapItem = -1;
    if (groupViewAvailable) {
        LVITEMW bootstrap{}; bootstrap.mask = LVIF_TEXT; bootstrap.iItem = 0;
        bootstrap.pszText = const_cast<LPWSTR>(L"");
        bootstrapItem = ListView_InsertItem(gList, &bootstrap);
        if (bootstrapItem < 0) groupViewAvailable = false;
    }
    struct OverviewGroup { int id; const wchar_t* title; bool collapsed; };
    const OverviewGroup overviewGroups[] = {
        {1, L"帳戶基本資料", false},
        {2, L"目前狀態與位置", false},
        {3, L"個人資料", false},
        {4, L"目前代表的群組", false},
        {5, L"已加入的公開群組", true}
    };
    if (groupViewAvailable) {
        for (const auto& section : overviewGroups) {
            LVGROUP group{}; group.cbSize = sizeof(group);
            group.mask = LVGF_HEADER | LVGF_GROUPID | LVGF_STATE;
            const std::wstring translatedTitle = uiText(section.title);
            group.pszHeader = const_cast<LPWSTR>(translatedTitle.c_str());
            group.iGroupId = section.id;
            group.stateMask = LVGS_COLLAPSIBLE | LVGS_COLLAPSED;
            group.state = LVGS_COLLAPSIBLE | (section.collapsed ? LVGS_COLLAPSED : 0);
            if (ListView_InsertGroup(gList, -1, &group) < 0) { groupViewAvailable = false; break; }
        }
    }
    if (bootstrapItem >= 0) ListView_DeleteItem(gList, bootstrapItem);
    if (!groupViewAvailable) {
        ListView_RemoveAllGroups(gList);
        ListView_EnableGroupView(gList, FALSE);
    }

    int activeGroupId = -1;
    auto addRow = [&](const std::wstring& label, const std::wstring& value,
                      const std::string& id = std::string(), const std::string& entityType = std::string()) {
        Json row;
        Json::Object object;
        object["displayName"] = jsonString(wideToUtf8(uiText(label)));
        object["value"] = jsonString(wideToUtf8(value));
        if (!id.empty()) object["id"] = jsonString(id);
        if (!entityType.empty()) object["entityType"] = jsonString(entityType);
        row.value = std::move(object);
        gRows.push_back(row);
        insertDynamicRow(gRows.back(), static_cast<int>(gRows.size() - 1), ViewKind::Overview,
            groupViewAvailable ? activeGroupId : -1);
    };
    auto section = [&](const std::wstring& label, int groupId) {
        activeGroupId = groupViewAvailable ? groupId : -1;
        if (!groupViewAvailable) addRow(label, L"");
    };
    auto groupIdOf = [](const Json& entry) {
        std::string id = entry.str("groupId");
        const Json* nested = entry.get("group");
        if (id.empty() && nested) id = nested->str("id");
        if (id.empty()) id = entry.str("id");
        return id;
    };
    auto groupNameOf = [](const Json& entry) {
        std::wstring name = jsonText(entry, "groupName");
        if (name.empty()) name = jsonText(entry, "name");
        const Json* nested = entry.get("group");
        if (name.empty() && nested) name = jsonText(*nested, "name");
        if (name.empty()) name = L"未命名群組";
        return name;
    };

    std::wstring language = jsonText(j, "userLanguage", L"");
    if (language.empty()) language = jsonText(j, "userLanguageCode", L"");
    if (language.empty() && profile) language = jsonText(*profile, "userLanguage", L"");
    if (language.empty() && profile) language = jsonText(*profile, "userLanguageCode", L"");
    auto collectLanguages = [&](const Json* source) {
        if (!source) return;
        const Json* tagsValue = source->get("tags");
        if (!tagsValue || !tagsValue->array()) return;
        for (const Json& tag : *tagsValue->array()) {
            const std::string* value = std::get_if<std::string>(&tag.value);
            if (!value || value->rfind("language_", 0) != 0) continue;
            const std::wstring name = utf8ToWide(value->substr(9));
            if (language.find(name) == std::wstring::npos) {
                if (!language.empty()) language += L", ";
                language += name;
            }
        }
    };
    collectLanguages(&j);
    collectLanguages(profile);

    section(L"帳戶基本資料", 1);
    addRow(L"顯示名稱", jsonText(j, "displayName", L"資料未提供"));
    addRow(L"使用者名稱", jsonText(j, "username", L"資料未提供"));
    addRow(L"使用者 ID", utf8ToWide(j.str("id")));
    std::wstring joinedDate = jsonText(j, "date_joined");
    if (joinedDate.empty()) joinedDate = jsonText(j, "dateJoined");
    if (joinedDate.empty()) joinedDate = jsonText(j, "createdAt");
    if (joinedDate.empty()) joinedDate = jsonText(j, "created_at", L"資料未提供");
    addRow(L"加入 VRChat", joinedDate);
    const std::wstring vrcPlus = j.has("isVRCPlus") ? humanValue(j, "isVRCPlus") : humanValue(j, "isVrcPlus", L"資料未提供");
    addRow(L"VRC+", vrcPlus);
    std::wstring lastLogin = jsonText(j, "last_login");
    if (lastLogin.empty()) lastLogin = jsonText(j, "lastLogin", L"資料未提供");
    addRow(L"最後登入", lastLogin);
    std::wstring lastPlatform = jsonText(j, "last_platform");
    if (lastPlatform.empty()) lastPlatform = jsonText(j, "lastPlatform", L"資料未提供");
    addRow(L"上次使用平台", lastPlatform);

    section(L"目前狀態與位置", 2);
    addRow(L"在線狀態", friendPresence(j));
    addRow(L"社交狀態", statusLabel(j));
    addRow(L"狀態訊息", jsonText(j, "statusDescription", L"—"));
    addRow(L"平台", friendPlatformText(j));
    const std::string location = j.str("location");
    const std::string worldId = world ? world->str("id") : (location.rfind("wrld_", 0) == 0 ? location.substr(0, location.find(':')) : std::string());
    std::wstring worldName = world ? jsonText(*world, "name", L"") : L"";
    if (worldName.empty()) worldName = friendLocationText(j);
    if (!worldName.empty() && worldName != L"—") addRow(L"目前世界（雙擊查看）", worldName, worldId, "world");
    if (instance && location.find(':') != std::string::npos) {
        std::wstring roomName = jsonText(*instance, "displayName", jsonText(*instance, "name", L""));
        if (roomName.empty()) roomName = uiText(L"房間 ") + utf8ToWide(location.substr(location.find(':') + 1));
        addRow(L"目前房間（雙擊查看）", roomName, location, "instance");
        addRow(L"房間區域", displayRegion(instance->str("photonRegion", instance->str("region"))));
        addRow(L"房間人數／容量", humanValue(*instance, "n_users", humanValue(*instance, "userCount", L"未提供")) + L" / " + humanValue(*instance, "capacity", L"未提供"));
        if (owner) {
            const std::string ownerId = owner->str("id");
            const std::wstring ownerName = jsonText(*owner, "displayName", jsonText(*owner, "name", L"資料未提供"));
            addRow(L"房主（雙擊查看）", ownerName, ownerId, ownerId.rfind("grp_", 0) == 0 ? "group" : "user");
        }
    } else if (!location.empty()) {
        addRow(L"目前位置", friendLocationText(j));
    }

    section(L"個人資料", 3);
    addRow(L"目前 Avatar（雙擊查看）", avatar ? jsonText(*avatar, "name", L"資料未提供") : L"資料未提供",
        avatar ? avatar->str("id") : j.str("currentAvatar"), "avatar");
    addRow(L"Avatar 作者", avatar ? jsonText(*avatar, "authorName", L"資料未提供") : L"資料未提供");
    std::wstring pronouns = profile ? jsonText(*profile, "pronouns") : L"";
    if (pronouns.empty()) pronouns = jsonText(j, "pronouns", L"資料未提供");
    addRow(L"稱謂", pronouns);
    addRow(L"使用語言", language.empty() ? L"資料未提供或未公開" : language);
    std::wstring bio = profile ? jsonText(*profile, "bio") : L"";
    if (bio.empty()) bio = jsonText(j, "bio", L"沒有提供簡介");
    addRow(L"個人簡介", bio);
    const Json* bioLinksValue = profile ? profile->get("bioLinks") : nullptr;
    if (!bioLinksValue) bioLinksValue = j.get("bioLinks");
    if (bioLinksValue && bioLinksValue->array()) {
        std::wstring links;
        for (const Json& link : *bioLinksValue->array()) {
            const std::string* value = std::get_if<std::string>(&link.value);
            if (!value || value->empty()) continue;
            if (!links.empty()) links += L"  |  ";
            links += utf8ToWide(*value);
        }
        addRow(L"簡介連結", links.empty() ? L"未提供" : links);
    }
    const Json* standing = j.get("accountStanding");
    if (standing) {
        const std::wstring standingText = jsonText(*standing, "text", jsonText(*standing, "message"));
        if (!standingText.empty()) addRow(L"帳戶狀態", standingText);
    }

    section(L"目前代表的群組（雙擊開啟）", 4);
    if (represented && !represented->isNull()) {
        const std::string id = groupIdOf(*represented);
        addRow(groupNameOf(*represented), L"代表中的群組", id, "group");
    } else addRow(L"代表群組", L"沒有代表群組或 API 未提供");

    const Json* joined = j.get("joinedGroups");
    if (!joined) joined = j.get("groups");
    if (!joined) joined = j.get("userGroups");
    const Json::Array* joinedRows = joined ? findResponseArray(*joined) : nullptr;
    int groupCount = 0;
    if (joinedRows) for (const Json& entry : *joinedRows) if (!groupIdOf(entry).empty()) ++groupCount;
    section(L"已加入的公開群組", 5);
    if (joinedRows) for (const Json& entry : *joinedRows) {
        const std::string id = groupIdOf(entry);
        if (id.empty()) continue;
        addRow(groupNameOf(entry), L"已加入的公開群組", id, "group");
    }
    if (!groupCount) addRow(L"群組清單", L"沒有可顯示的公開群組或 API 未提供");

    if (gMain) layout(gMain);
    if (gOverviewBannerControl) InvalidateRect(gOverviewBannerControl, nullptr, FALSE);
    setStatus(L"賬戶資訊：以 Microsoft Classic 屬性清單顯示；已加入群組預設收合，可點擊群組標題展開。可雙擊世界、房間、Avatar 或群組項目開啟詳細資料。");
}

struct SmoothListUpdate {
    bool active = false;
    int topIndex = -1;
    std::string selectedId;
    explicit SmoothListUpdate(bool enabled) {
        if (!enabled || !gList) return;
        active = true;
        topIndex = ListView_GetTopIndex(gList);
        const int selected = ListView_GetNextItem(gList, -1, LVNI_SELECTED);
        if (selected >= 0 && selected < static_cast<int>(gRows.size())) selectedId = gRows[selected].str("id");
        SendMessageW(gList, WM_SETREDRAW, FALSE, 0);
    }
    ~SmoothListUpdate() {
        if (!active || !gList) return;
        if (!selectedId.empty()) {
            for (int i = 0; i < static_cast<int>(gRows.size()); ++i) {
                if (gRows[i].str("id") == selectedId) {
                    ListView_SetItemState(gList, i, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
                    break;
                }
            }
        }
        if (topIndex >= 0 && ListView_GetItemCount(gList) > 0) {
            const int restore = (std::min)(topIndex, ListView_GetItemCount(gList) - 1);
            ListView_EnsureVisible(gList, restore, FALSE);
            RECT itemRect{};
            if (ListView_GetItemRect(gList, restore, &itemRect, LVIR_BOUNDS) && itemRect.top != 0)
                ListView_Scroll(gList, 0, itemRect.top);
        }
        SendMessageW(gList, WM_SETREDRAW, TRUE, 0);
        RedrawWindow(gList, nullptr, nullptr, RDW_INVALIDATE | RDW_NOERASE);
    }
};
struct FriendRoomGroup {
    std::string location;
    std::string worldId;
    std::string instanceId;
    std::string imageUrl;
    int groupId = 0;
    int imageIndex = -1;
    std::wstring label;
    std::vector<Json> friends;
    double averageAffinity = 0.0;
};

int ensureFriendLocationImageIndex(const std::string& location) {
    if (!gFriendLocationGroupImages) {
        gFriendLocationGroupImages = ImageList_Create(44, 28, ILC_COLOR24, 8, 8);
        if (!gFriendLocationGroupImages) return -1;
        HDC screen = GetDC(gMain);
        HDC memory = CreateCompatibleDC(screen);
        HBITMAP bitmap = CreateCompatibleBitmap(screen, 44, 28);
        HGDIOBJ old = bitmap && memory ? SelectObject(memory, bitmap) : nullptr;
        RECT rect{0, 0, 44, 28};
        HBRUSH brush = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surfaceAlt);
        if (memory) FillRect(memory, &rect, brush);
        if (brush) DeleteObject(brush);
        if (old) SelectObject(memory, old);
        int placeholder = bitmap ? ImageList_Add(gFriendLocationGroupImages, bitmap, nullptr) : -1;
        if (bitmap) DeleteObject(bitmap);
        if (memory) DeleteDC(memory);
        if (screen) ReleaseDC(gMain, screen);
        if (placeholder < 0) { ImageList_Destroy(gFriendLocationGroupImages); gFriendLocationGroupImages = nullptr; return -1; }
    }
    auto found = gFriendLocationImageIndices.find(location);
    if (found != gFriendLocationImageIndices.end()) return found->second;
    HDC screen = GetDC(gMain);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, 44, 28);
    HGDIOBJ old = bitmap && memory ? SelectObject(memory, bitmap) : nullptr;
    RECT rect{0, 0, 44, 28};
    HBRUSH brush = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surfaceAlt);
    if (memory) FillRect(memory, &rect, brush);
    if (brush) DeleteObject(brush);
    if (old) SelectObject(memory, old);
    const int index = bitmap ? ImageList_Add(gFriendLocationGroupImages, bitmap, nullptr) : -1;
    if (bitmap) DeleteObject(bitmap);
    if (memory) DeleteDC(memory);
    if (screen) ReleaseDC(gMain, screen);
    if (index >= 0) gFriendLocationImageIndices[location] = index;
    return index;
}
std::wstring displayRegion(const std::string& region);
std::wstring displayInstanceType(const std::string& type, bool canRequestInvite);
void renderFriendLocations(const Json& data, const std::wstring& search = L"") {
    const Json* self = data.get("self");
    const Json* friendsValue = data.get("friends");
    const Json::Array* friends = friendsValue ? friendsValue->array() : nullptr;
    if (!self || !friends) {
        clearRows();
        setStatus(L"好友位置資料格式不正確；保留舊快取並可重新整理。");
        return;
    }
    gCurrentUser = *self;
    gAllFriends = *friends;
    updateFriendAffinitySnapshot(gCurrentUser, gAllFriends);
    std::map<std::string, size_t> indexByLocation;
    std::vector<FriendRoomGroup> rooms;
    std::vector<Json> filteredFriends;
    filteredFriends.reserve(gAllFriends.size());
    for (const Json& user : gAllFriends) {
        const std::wstring searchable = jsonText(user, "displayName") + L" " + jsonText(user, "username") + L" " + utf8ToWide(user.str("id")) + L" " +
            jsonText(user, "locationWorldName") + L" " + jsonText(user, "statusDescription");
        if (!containsInsensitive(searchable, search)) continue;
        filteredFriends.push_back(user);
    }
    for (const Json& user : filteredFriends) {
        // VRChat room identity is always worldId:instanceId from the user's location.
        // Never substitute the user's usr_... ID for the room identifier.
        const std::string location = user.str("location");
        if (location.rfind("wrld_", 0) != 0) continue;
        auto it = indexByLocation.find(location);
        if (it == indexByLocation.end()) {
            FriendRoomGroup room; room.location = location;
            const std::wstring worldName = jsonText(user, "locationWorldName", L"未命名世界");
            const size_t colon = location.find(':');
            if (colon == std::string::npos || colon == 0 || colon + 1 >= location.size()) continue;
            room.worldId = location.substr(0, colon);
            room.instanceId = location.substr(colon + 1);
            room.imageUrl = user.str("locationWorldImageUrl");
            std::string instance = room.instanceId;
            const size_t tilde = instance.find('~');
            if (tilde != std::string::npos) instance.resize(tilde);
            if (instance.size() > 18) instance = instance.substr(0, 8) + "…" + instance.substr(instance.size() - 7);
            room.label = worldName + L"  —  " + uiText(L"房間 ") + utf8ToWide(instance);
            const std::string type = user.str("locationInstanceType", user.str("instanceType"));
            const std::string region = user.str("locationRegion", user.str("photonRegion"));
            if (!type.empty()) room.label += L"  ·  " + displayInstanceType(type, user.str("locationCanRequestInvite") == "true");
            if (!region.empty()) room.label += L"  ·  " + displayRegion(region);
            indexByLocation[location] = rooms.size();
            rooms.push_back(std::move(room));
            it = indexByLocation.find(location);
        }
        rooms[it->second].friends.push_back(user);
    }
    for (auto& room : rooms) {
        double sum = 0.0;
        for (const auto& user : room.friends) {
            const Json* v = user.get("localIntimacy");
            if (v) if (const double* d = std::get_if<double>(&v->value)) sum += *d;
        }
        room.averageAffinity = room.friends.empty() ? 0.0 : sum / static_cast<double>(room.friends.size());
        room.label += L"  （" + std::to_wstring(room.friends.size()) + L" " + uiText(L"位好友") + L"）";
    }
    if (gFriendLocationSortMode == 0) {
        std::stable_sort(rooms.begin(), rooms.end(), [](const FriendRoomGroup& a, const FriendRoomGroup& b) {
            return lowerCopy(a.label) < lowerCopy(b.label);
        });
    } else if (gFriendLocationSortMode == 1) {
        std::stable_sort(rooms.begin(), rooms.end(), [](const FriendRoomGroup& a, const FriendRoomGroup& b) {
            return a.friends.size() > b.friends.size();
        });
    } else {
        std::stable_sort(rooms.begin(), rooms.end(), [](const FriendRoomGroup& a, const FriendRoomGroup& b) {
            return a.averageAffinity > b.averageAffinity;
        });
    }
    int nextGroupId = 1;
    for (auto& room : rooms) {
        room.groupId = nextGroupId++;
        room.imageIndex = gShowRoomImages ? ensureFriendLocationImageIndex(room.location) : -1;
    }
    setupColumnsForView(ViewKind::FriendLocations);
    ListView_SetBkColor(gList, VrcClassicGetThemePalette(gUiTheme).surface);
    ListView_SetTextBkColor(gList, VrcClassicGetThemePalette(gUiTheme).surface);
    ListView_SetTextColor(gList, VrcClassicGetThemePalette(gUiTheme).text);
    clearRows();
    gFriendLocationHeaders.clear();
    // Do not attach the room image list to LVSIL_GROUPHEADER. Common Controls 6
    // can render its 32-bit title-image alpha area as a black block on Win7.
    // Room thumbnails are drawn by FriendLocationListSubclassProc instead.
    ListView_SetImageList(gList, nullptr, LVSIL_GROUPHEADER);
    if (rooms.empty()) {
        ListView_EnableGroupView(gList, FALSE);
        LVITEMW empty{}; empty.mask = LVIF_TEXT; empty.iItem = 0;
        const std::wstring emptyText = uiText(L"目前沒有可見公開房間中的線上好友");
        empty.pszText = const_cast<LPWSTR>(emptyText.c_str());
        ListView_InsertItem(gList, &empty);
        setStatus(L"好友的位置：目前沒有可見公開房間中的線上好友。私人房間、旅行中及離線好友不會列入房間分組。");
        updatePagingControls();
        return;
    }
    const int groupViewResult = ListView_EnableGroupView(gList, TRUE);
    bool groupViewAvailable = groupViewResult >= 0; // -1 means the control lacks group-view support.
    int row = 0;
    int groupId = 1;
    int bootstrapItem = -1;
    if (groupViewAvailable) {
        // LVM_INSERTGROUP fails on an empty ListView. Insert a temporary item,
        // add all groups, then remove the bootstrap item before adding real rows.
        LVITEMW bootstrap{}; bootstrap.mask = LVIF_TEXT; bootstrap.iItem = 0;
        bootstrap.pszText = const_cast<LPWSTR>(L"");
        bootstrapItem = ListView_InsertItem(gList, &bootstrap);
        if (bootstrapItem < 0) groupViewAvailable = false;
    }
    if (groupViewAvailable) {
        gFriendLocationHeaders.reserve(rooms.size());
        for (const auto& room : rooms) {
            FriendRoomHeaderMeta meta;
            meta.groupId = room.groupId;
            meta.location = room.location;
            meta.worldId = room.worldId;
            meta.instanceId = room.instanceId;
            meta.imageUrl = room.imageUrl;
            meta.label = room.label;
            meta.collapsed = gCollapsedFriendRoomLocations.count(room.location) != 0;
            meta.task = meta.collapsed ? L"▶ 展開" : L"▼ 折疊";
            gFriendLocationHeaders.push_back(std::move(meta));
            FriendRoomHeaderMeta& stored = gFriendLocationHeaders.back();
            LVGROUP group{}; group.cbSize = sizeof(group);
            group.mask = LVGF_HEADER | LVGF_GROUPID | LVGF_STATE;
            group.pszHeader = const_cast<LPWSTR>(stored.label.c_str());
            group.iGroupId = stored.groupId;
            ++groupId;
            group.stateMask = LVGS_COLLAPSIBLE | LVGS_COLLAPSED;
            group.state = LVGS_COLLAPSIBLE | (stored.collapsed ? LVGS_COLLAPSED : 0);
            if (ListView_InsertGroup(gList, -1, &group) < 0) {
                groupViewAvailable = false;
                break;
            }
        }
    }
    if (groupViewAvailable) {
        if (bootstrapItem >= 0) ListView_DeleteItem(gList, bootstrapItem);
        groupId = 1;
        for (const auto& room : rooms) {
            for (const Json& user : room.friends) {
                gRows.push_back(user);
                insertDynamicRow(user, row++, ViewKind::FriendLocations, groupId);
            }
            ++groupId;
        }
    } else {
        gFriendLocationHeaders.clear();
        // If Common Controls group mode cannot be enabled, keep every friend
        // actionable in a normal ListView and show the room label in the name.
        ListView_EnableGroupView(gList, FALSE);
        ListView_DeleteAllItems(gList);
        ListView_RemoveAllGroups(gList);
        gRows.clear(); row = 0;
        for (const auto& room : rooms) {
            for (const Json& user : room.friends) {
                Json displayUser = user;
                if (auto* object = std::get_if<Json::Object>(&displayUser.value)) {
                    const std::wstring originalName = jsonText(user, "displayName", L"VRChat 使用者");
                    (*object)["displayName"].value = wideToUtf8(L"[" + room.label + L"] " + originalName);
                }
                gRows.push_back(user);
                insertDynamicRow(displayUser, row++, ViewKind::FriendLocations);
            }
        }
    }
    std::wstring status = uiText(L"好友的位置：") + std::to_wstring(gRows.size()) + L" " +
        uiText(L"位好友，分布於") + L" " + std::to_wstring(rooms.size()) + uiText(L"個房間。");
    if (!groupViewAvailable) status += uiText(L"（目前 Common Controls 不支援群組檢視，已改用房間名稱前綴顯示。）");
    status += uiText(L" 親密值是本機遊戲化指標，非 VRChat 官方資料；登入且開啟自動更新時約每分鐘採樣，程式關閉或停用自動更新期間不計同房時間。");
    setStatus(status);
    if (groupViewAvailable && gShowRoomImages) {
        for (const auto& room : rooms) if (!room.imageUrl.empty()) beginFriendLocationImageDownload(room.location, room.imageUrl);
    }
    updatePagingControls();
}

void renderArray(const Json& j, ViewKind view, bool hasNextPage, int pageIndex, int pageSize, int totalPages, int totalRecords, bool smoothUpdate = false) {
    SmoothListUpdate smooth(smoothUpdate);
    if (view == ViewKind::Overview) { renderOverview(j); return; }
    if (view == ViewKind::FriendLocations) { renderFriendLocations(j, getText(gSearch)); return; }
    if (view == ViewKind::Activity) { renderActivityFeed(); return; }
    if (isPagedView(view)) {
        gPageHasNext = hasNextPage;
        gCurrentPage = pageIndex;
        gPageSize = pageSize;
        gPageTotalPages = totalPages;
        gPageTotalRecords = totalRecords;
        updatePagingControls();
    }
    if (view == ViewKind::Friends || view == ViewKind::OnlineFriends || view == ViewKind::WebOnlineFriends) {
        const auto* a = findResponseArray(j);
        if (!a) { clearRows(); setStatus(L"好友 API 回傳格式不是清單。請重新整理或稍後再試。"); return; }
        gAllFriends = *a;
        loadFriendSettings();
        ensureFriendOrder();
        saveFriendSettings();
        renderFriends(getText(gSearch));
        completePendingPageJump(pageIndex);
        return;
    }
    if (gView != view) setupColumnsForView(view);
    clearRows();
    const auto* a = findResponseArray(j);
    if (!a) {
        setStatus(L"API 回傳的資料不是清單格式（此頁需要清單資料）。");
        return;
    }
    std::vector<Json> displayRows(*a);
    sortJsonRows(displayRows, view);
    int i = 0;
    for (const auto& item : displayRows) {
        gRows.push_back(item);
        insertDynamicRow(item, i, view);
        ++i;
    }
    std::wstring summary;
    if (view == ViewKind::FavoriteFriends || view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars)
        summary = L"收藏夾「" + gCurrentFavoriteGroupDisplayName + L"」：";
    if (gPageTotalPages > 0) summary += L"第 " + std::to_wstring(gCurrentPage + 1) + L" / " + std::to_wstring(gPageTotalPages) + L" 頁；";
    else summary += L"第 " + std::to_wstring(gCurrentPage + 1) + L" 頁；";
    summary += L"本頁顯示 " + std::to_wstring(i) + L" 筆資料。";
    if (gPageHasNext) summary += L" 可按「下一頁」載入更多。";
    summary += L" 雙擊項目可查看詳細資訊。";
    setStatus(summary);
    completePendingPageJump(pageIndex);
}

int countFriendFeed(bool offline) {
    auto existsAt = [&](int offset) -> bool {
        const std::wstring endpoint = L"auth/user/friends?offline=" + std::wstring(offline ? L"true" : L"false") +
            L"&n=1&offset=" + std::to_wstring(offset);
        Json response = gApi.get(endpoint);
        const Json::Array* rows = findResponseArray(response);
        return rows && !rows->empty();
    };
    if (!existsAt(0)) return 0;
    int low = 0, high = 1;
    while (high < (1 << 20) && existsAt(high)) { low = high; high *= 2; }
    while (high - low > 1) {
        const int mid = low + (high - low) / 2;
        if (existsAt(mid)) low = mid;
        else high = mid;
    }
    return low + 1;
}
void ensureFriendFeedCounts(const std::string& accountId, bool needOffline, int& activeCount, int& offlineCount) {
    // Counts are cached per account. Holding this lock across the count probes
    // prevents parallel background refreshes from duplicating the binary search.
    std::lock_guard<std::mutex> guard(gFriendFeedCountsMutex);
    auto it = gFriendFeedCounts.find(accountId);
    if (it == gFriendFeedCounts.end()) it = gFriendFeedCounts.emplace(accountId, std::make_pair(-1, -1)).first;
    if (it->second.first < 0) it->second.first = countFriendFeed(false);
    if (needOffline && it->second.second < 0) it->second.second = countFriendFeed(true);
    activeCount = it->second.first;
    offlineCount = needOffline ? it->second.second : 0;
}
void invalidateFriendFeedCounts(const std::string& accountId) {
    std::lock_guard<std::mutex> guard(gFriendFeedCountsMutex);
    if (accountId.empty()) gFriendFeedCounts.clear();
    else gFriendFeedCounts.erase(accountId);
}
Json fetchFriendFeed(bool offline, int count, int offset) {
    Json::Array merged;
    if (count <= 0) { Json empty; empty.value = std::move(merged); return empty; }
    int fetched = 0;
    while (fetched < count) {
        const int take = std::min(100, count - fetched);
        const std::wstring endpoint = L"auth/user/friends?offline=" + std::wstring(offline ? L"true" : L"false") +
            L"&n=" + std::to_wstring(take) + L"&offset=" + std::to_wstring(offset + fetched);
        Json response = gApi.get(endpoint);
        const Json::Array* rows = findResponseArray(response);
        if (!rows) throw std::runtime_error("好友 API 回傳格式不是清單。");
        for (const Json& row : *rows) merged.push_back(row);
        fetched += static_cast<int>(rows->size());
        if (static_cast<int>(rows->size()) < take) break;
    }
    Json result; result.value = std::move(merged); return result;
}


int birthdayDaysInMonth(int year, int month) {
    static const int days[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if (month < 1 || month > 12) return 0;
    if (month != 2) return days[month - 1];
    const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    return leap ? 29 : 28;
}

bool validBirthdayDate(int month, int day, int year = 2000) {
    return month >= 1 && month <= 12 && day >= 1 && day <= birthdayDaysInMonth(year > 0 ? year : 2000, month);
}

std::wstring birthdayIniPathForAccount(const std::string& accountId) {
    if (accountId.empty()) return L"";
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring root = (n > 0 && n < MAX_PATH) ? appData : L".";
    root += L"\\VRCClassic\\Birthdays";
    if (!CreateDirectoryW(root.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return L"";
    const std::wstring component = VrcClassicSafeStorageComponent(utf8ToWide(accountId));
    if (component.empty()) return L"";
    const std::wstring accountDir = root + L"\\" + component;
    if (!CreateDirectoryW(accountDir.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS) return L"";
    return accountDir + L"\\birthdays.ini";
}

void loadFriendBirthdaysForAccount(const std::string& accountId) {
    gFriendBirthdays.clear();
    gBirthdayAccountId = accountId;
    if (accountId.empty()) return;
    const std::wstring path = birthdayIniPathForAccount(accountId);
    if (path.empty()) return;
    // GetPrivateProfileIntW returns UINT. Keep the cap in the same type, then
    // narrow only after the value is bounded to the supported 500 entries.
    const UINT storedCount = GetPrivateProfileIntW(L"Birthdays", L"Count", 0, path.c_str());
    const int count = static_cast<int>((std::min<UINT>)(500u, storedCount));
    for (int i = 0; i < count; ++i) {
        const std::wstring suffix = std::to_wstring(i);
        wchar_t id[96]{}, name[256]{}, note[512]{};
        GetPrivateProfileStringW(L"Birthdays", (L"FriendId" + suffix).c_str(), L"", id,
            static_cast<DWORD>(std::size(id)), path.c_str());
        GetPrivateProfileStringW(L"Birthdays", (L"Name" + suffix).c_str(), L"", name,
            static_cast<DWORD>(std::size(name)), path.c_str());
        GetPrivateProfileStringW(L"Birthdays", (L"Note" + suffix).c_str(), L"", note,
            static_cast<DWORD>(std::size(note)), path.c_str());
        const int month = GetPrivateProfileIntW(L"Birthdays", (L"Month" + suffix).c_str(), 0, path.c_str());
        const int day = GetPrivateProfileIntW(L"Birthdays", (L"Day" + suffix).c_str(), 0, path.c_str());
        const int year = GetPrivateProfileIntW(L"Birthdays", (L"Year" + suffix).c_str(), 0, path.c_str());
        if (!id[0] || !validBirthdayDate(month, day, year)) continue;
        FriendBirthday entry;
        entry.userId = wideToUtf8(id);
        entry.displayName = name[0] ? name : utf8ToWide(entry.userId);
        entry.month = month; entry.day = day; entry.birthYear = year;
        entry.note = note;
        entry.lastRemindedYear = GetPrivateProfileIntW(L"Birthdays", (L"LastRemindedYear" + suffix).c_str(), 0, path.c_str());
        gFriendBirthdays.push_back(std::move(entry));
    }
}

void saveFriendBirthdays() {
    const std::wstring path = birthdayIniPathForAccount(gBirthdayAccountId);
    if (path.empty()) return;
    WritePrivateProfileStringW(L"Birthdays", L"Count", std::to_wstring(gFriendBirthdays.size()).c_str(), path.c_str());
    for (size_t i = 0; i < gFriendBirthdays.size(); ++i) {
        const std::wstring suffix = std::to_wstring(i);
        const FriendBirthday& entry = gFriendBirthdays[i];
        WritePrivateProfileStringW(L"Birthdays", (L"FriendId" + suffix).c_str(), utf8ToWide(entry.userId).c_str(), path.c_str());
        WritePrivateProfileStringW(L"Birthdays", (L"Name" + suffix).c_str(), entry.displayName.c_str(), path.c_str());
        WritePrivateProfileStringW(L"Birthdays", (L"Month" + suffix).c_str(), std::to_wstring(entry.month).c_str(), path.c_str());
        WritePrivateProfileStringW(L"Birthdays", (L"Day" + suffix).c_str(), std::to_wstring(entry.day).c_str(), path.c_str());
        WritePrivateProfileStringW(L"Birthdays", (L"Year" + suffix).c_str(), std::to_wstring(entry.birthYear).c_str(), path.c_str());
        WritePrivateProfileStringW(L"Birthdays", (L"Note" + suffix).c_str(), entry.note.c_str(), path.c_str());
        WritePrivateProfileStringW(L"Birthdays", (L"LastRemindedYear" + suffix).c_str(), std::to_wstring(entry.lastRemindedYear).c_str(), path.c_str());
    }
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
}

void loadBirthdayReminderSettings() {
    const std::wstring ini = settingsIniPath();
    gBirthdayReminderEnabled = GetPrivateProfileIntW(L"BirthdayReminder", L"Enabled", 1, ini.c_str()) != 0;
    wchar_t path[MAX_PATH * 4]{};
    GetPrivateProfileStringW(L"BirthdayReminder", L"SoundPath", L"", path,
        static_cast<DWORD>(std::size(path)), ini.c_str());
    gBirthdayReminderSoundPath = path;
}

void saveBirthdayReminderSettings() {
    const std::wstring ini = settingsIniPath();
    WritePrivateProfileStringW(L"BirthdayReminder", L"Enabled", gBirthdayReminderEnabled ? L"1" : L"0", ini.c_str());
    WritePrivateProfileStringW(L"BirthdayReminder", L"SoundPath", gBirthdayReminderSoundPath.c_str(), ini.c_str());
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, ini.c_str());
}

void beginBirthdayFriendLoad() {
    const std::string accountId = gCurrentUser.str("id");
    if (accountId.empty() || gBirthdayContactsLoaded || gBirthdayFriendLoadInFlight.exchange(true)) return;
    gCalendarFriendLoadStatus = L"正在載入 VRChat 好友清單…";
    if (gCalendarPage) InvalidateRect(gCalendarPage, nullptr, FALSE);
    std::thread([accountId]() {
        std::unique_ptr<BirthdayFriendLoadResult> result(new BirthdayFriendLoadResult());
        result->accountId = accountId;
        try {
            std::map<std::string, std::wstring> unique;
            const Json active = fetchFriendFeed(false, 10000, 0);
            const Json offline = fetchFriendFeed(true, 10000, 0);
            auto addRows = [&](const Json& feed) {
                if (const Json::Array* rows = feed.array()) {
                    for (const Json& row : *rows) {
                        const std::string id = extractFriendUserId(row);
                        if (id.empty()) continue;
                        std::wstring name = extractFriendDisplayName(row);
                        if (name.empty()) name = utf8ToWide(id);
                        unique.emplace(id, std::move(name));
                    }
                }
            };
            addRows(active); addRows(offline);
            for (auto& pair : unique) result->contacts.push_back({ pair.first, pair.second });
            std::sort(result->contacts.begin(), result->contacts.end(), [](const BirthdayFriendContact& a, const BirthdayFriendContact& b) {
                return _wcsicmp(a.displayName.c_str(), b.displayName.c_str()) < 0;
            });
        } catch (const std::exception& e) {
            result->error = utf8ToWide(e.what());
        } catch (...) {
            result->error = L"無法讀取 VRChat 好友清單。";
        }
        if (!gMain || !IsWindow(gMain) || !PostMessageW(gMain, WM_APP_BIRTHDAY_FRIENDS_READY, 0,
                reinterpret_cast<LPARAM>(result.get()))) {
            gBirthdayFriendLoadInFlight.store(false);
        } else result.release();
    }).detach();
}

// Vista-style in-process calendar page and per-account birthday storage UI.
struct CalendarHitTargets {
    RECT previousMonth{}, nextMonth{}, today{}, addBirthday{}, editBirthday{}, deleteBirthday{};
    RECT dayCells[42]{}, agendaRows[10]{};
    SYSTEMTIME cellDates[42]{};
    int agendaIndices[10]{}, agendaCount = 0;
};
CalendarHitTargets gCalendarHitTargets{};
enum CalendarButtonId {
    CALENDAR_BUTTON_NONE = 0,
    CALENDAR_BUTTON_PREVIOUS_MONTH,
    CALENDAR_BUTTON_NEXT_MONTH,
    CALENDAR_BUTTON_TODAY,
    CALENDAR_BUTTON_ADD_BIRTHDAY,
    CALENDAR_BUTTON_EDIT_BIRTHDAY,
    CALENDAR_BUTTON_DELETE_BIRTHDAY
};
int gCalendarHotButton = CALENDAR_BUTTON_NONE;
int gCalendarPressedButton = CALENDAR_BUTTON_NONE;
bool gCalendarTrackMouseLeave = false;

int calendarButtonAtPoint(POINT point) {
    if (PtInRect(&gCalendarHitTargets.previousMonth, point)) return CALENDAR_BUTTON_PREVIOUS_MONTH;
    if (PtInRect(&gCalendarHitTargets.nextMonth, point)) return CALENDAR_BUTTON_NEXT_MONTH;
    if (PtInRect(&gCalendarHitTargets.today, point)) return CALENDAR_BUTTON_TODAY;
    if (PtInRect(&gCalendarHitTargets.addBirthday, point)) return CALENDAR_BUTTON_ADD_BIRTHDAY;
    if (PtInRect(&gCalendarHitTargets.editBirthday, point)) return CALENDAR_BUTTON_EDIT_BIRTHDAY;
    if (PtInRect(&gCalendarHitTargets.deleteBirthday, point)) return CALENDAR_BUTTON_DELETE_BIRTHDAY;
    return CALENDAR_BUTTON_NONE;
}

void calendarEnsureDate() {
    if (!gCalendarSelectedDate.wYear || !gCalendarSelectedDate.wMonth) GetLocalTime(&gCalendarSelectedDate);
    if (!gCalendarMonth.wYear || !gCalendarMonth.wMonth) { gCalendarMonth = gCalendarSelectedDate; gCalendarMonth.wDay = 1; }
}
SYSTEMTIME calendarDateForMonthDay(int year, int month, int day) {
    SYSTEMTIME value{}; value.wYear = static_cast<WORD>(year); value.wMonth = static_cast<WORD>(month); value.wDay = static_cast<WORD>(day);
    FILETIME ft{}; if (SystemTimeToFileTime(&value, &ft)) FileTimeToSystemTime(&ft, &value);
    return value;
}
int calendarWeekday(int year, int month, int day) {
    const SYSTEMTIME value = calendarDateForMonthDay(year, month, day);
    return static_cast<int>(value.wDayOfWeek);
}
bool birthdayFallsOnDate(const FriendBirthday& birthday, int year, int month, int day) {
    if (birthday.month != month) return false;
    if (birthday.day == day) return true;
    return birthday.month == 2 && birthday.day == 29 && day == 28 &&
        !((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}
int calendarBirthdayIndexForDate(int year, int month, int day) {
    for (size_t i = 0; i < gFriendBirthdays.size(); ++i)
        if (birthdayFallsOnDate(gFriendBirthdays[i], year, month, day)) return static_cast<int>(i);
    return -1;
}
void calendarFillRect(HDC dc, const RECT& rc, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color); if (brush) { FillRect(dc, &rc, brush); DeleteObject(brush); }
}
void calendarFrameRect(HDC dc, const RECT& rc, COLORREF color) {
    HPEN pen = CreatePen(PS_SOLID, 1, color); HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
    SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(pen);
}
void calendarDrawText(HDC dc, const std::wstring& text, RECT rc, COLORREF color,
    UINT flags = DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS) {
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, color);
    DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &rc, flags | DT_NOPREFIX);
}
void calendarDrawButton(HDC dc, RECT rc, const std::wstring& label, const VrcThemePalette& p,
    bool enabled = true, bool primary = false, HICON icon = nullptr,
    bool hot = false, bool pressed = false) {
    if (rc.right <= rc.left || rc.bottom <= rc.top) return;
    const bool down = enabled && hot && pressed;
    if (gUiTheme == VRC_THEME_CLASSIC) {
        // DrawFrameControl's HOT state is subtle and can be visually absent on
        // some classic/non-themed common-control configurations. Draw the
        // bevel explicitly so the held state is always unmistakable.
        RECT inner = rc;
        InflateRect(&inner, -1, -1);
        const COLORREF faceColor = !enabled ? GetSysColor(COLOR_BTNFACE) :
            (down ? GetSysColor(COLOR_3DLIGHT) :
                (hot ? GetSysColor(COLOR_BTNHIGHLIGHT) : GetSysColor(COLOR_BTNFACE)));
        HBRUSH face = CreateSolidBrush(faceColor);
        if (face) { FillRect(dc, &inner, face); DeleteObject(face); }
        RECT edge = rc;
        DrawEdge(dc, &edge, down ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT);
    } else {
        const COLORREF faceColor = !enabled ? p.disabledSurface :
            (down ? p.selection : (hot ? p.borderHighlight : (primary ? p.header : p.surfaceAlt)));
        const COLORREF edgeColor = down ? p.header : (hot ? p.borderHighlight : p.border);
        HBRUSH brush = CreateSolidBrush(faceColor);
        HPEN pen = CreatePen(PS_SOLID, down ? 2 : 1, edgeColor);
        HGDIOBJ oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
        RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, 6, 6);
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(brush); DeleteObject(pen);
    }
    RECT textRc = rc; InflateRect(&textRc, -5, 0);
    if (down) OffsetRect(&textRc, 1, 1);
    if (icon) {
        const int iconSize = 16;
        const int ix = rc.left + 7;
        const int iy = rc.top + ((rc.bottom - rc.top) - iconSize) / 2;
        DrawIconEx(dc, ix, iy, icon, iconSize, iconSize, 0, nullptr, DI_NORMAL);
        textRc.left = ix + iconSize + 3;
    }
    const COLORREF textColor = gUiTheme == VRC_THEME_CLASSIC
        ? (enabled ? GetSysColor(COLOR_BTNTEXT) : GetSysColor(COLOR_GRAYTEXT))
        : (!enabled ? p.disabledText : (down ? p.selectionText : (primary ? p.headerText : p.text)));
    calendarDrawText(dc, label, textRc, textColor,
        DT_SINGLELINE | DT_VCENTER | (icon ? DT_LEFT : DT_CENTER) | DT_END_ELLIPSIS);
}
int calendarDaysUntilBirthday(const FriendBirthday& birthday, const SYSTEMTIME& now) {
    int year = now.wYear, month = birthday.month, day = birthday.day;
    if (month == 2 && day == 29 && birthdayDaysInMonth(year, 2) == 28) day = 28;
    if (month < now.wMonth || (month == now.wMonth && day < now.wDay)) {
        ++year; day = birthday.day;
        if (month == 2 && day == 29 && birthdayDaysInMonth(year, 2) == 28) day = 28;
    }
    SYSTEMTIME today = now; today.wHour = 0; today.wMinute = 0; today.wSecond = 0; today.wMilliseconds = 0;
    SYSTEMTIME target{}; target.wYear = static_cast<WORD>(year); target.wMonth = static_cast<WORD>(month); target.wDay = static_cast<WORD>(day);
    FILETIME a{}, b{}; if (!SystemTimeToFileTime(&today, &a) || !SystemTimeToFileTime(&target, &b)) return 9999;
    ULARGE_INTEGER ua{}, ub{}; ua.LowPart = a.dwLowDateTime; ua.HighPart = a.dwHighDateTime; ub.LowPart = b.dwLowDateTime; ub.HighPart = b.dwHighDateTime;
    const LONGLONG diff = static_cast<LONGLONG>(ub.QuadPart) - static_cast<LONGLONG>(ua.QuadPart);
    return diff <= 0 ? 0 : static_cast<int>((diff + 863999999999LL) / 864000000000LL);
}

void paintValentineClientBackground(HDC dc, const RECT& client);
void paintImportedMainNonClient(HWND hwnd);

void calendarPaintPage(HWND hwnd, HDC dc) {
    calendarEnsureDate(); RECT client{}; GetClientRect(hwnd, &client);
    const int width = client.right, height = client.bottom;
    const VrcThemePalette p = VrcClassicGetThemePalette(gUiTheme);
    if (gUiTheme == VRC_THEME_CLASSIC) calendarFillRect(dc, client, GetSysColor(COLOR_BTNFACE));
    else paintValentineClientBackground(dc, client);
    SetBkMode(dc, TRANSPARENT); if (gFont) SelectObject(dc, gFont);
    gCalendarHitTargets = CalendarHitTargets{};
    const bool nativeUi = gUiTheme == VRC_THEME_CLASSIC;
    RECT header{0,0,width,58}; calendarFillRect(dc, header, nativeUi ? GetSysColor(COLOR_BTNFACE) : p.surface);
    if (nativeUi) DrawEdge(dc, &header, EDGE_RAISED, BF_BOTTOM);
    else { RECT headerLine{0,57,width,58}; calendarFillRect(dc, headerLine, p.border); }
    RECT title{16,8,218,48}; calendarDrawText(dc, L"行事曆", title,
        nativeUi ? GetSysColor(COLOR_BTNTEXT) : p.text, DT_SINGLELINE | DT_VCENTER | DT_LEFT);

    int x = width - 14;
    auto action = [&](int w, const wchar_t* label, RECT& target, bool primary, bool enabled, int id) {
        target = RECT{x-w,14,x,42};
        calendarDrawButton(dc, target, label, p, enabled, primary,
            (label == L"新增生日") ? gBirthdayCakeIcon : nullptr,
            gCalendarHotButton == id, gCalendarPressedButton == id);
        x -= w + 6;
    };
    action(64,L"刪除",gCalendarHitTargets.deleteBirthday,false,gCalendarSelectedBirthday>=0,CALENDAR_BUTTON_DELETE_BIRTHDAY);
    action(64,L"編輯",gCalendarHitTargets.editBirthday,false,gCalendarSelectedBirthday>=0,CALENDAR_BUTTON_EDIT_BIRTHDAY);
    action(94,L"新增生日",gCalendarHitTargets.addBirthday,true,true,CALENDAR_BUTTON_ADD_BIRTHDAY);
    action(64,L"今天",gCalendarHitTargets.today,false,true,CALENDAR_BUTTON_TODAY);
    gCalendarHitTargets.nextMonth = RECT{x-30,14,x,42};
    calendarDrawButton(dc,gCalendarHitTargets.nextMonth,L"›",p,true,false,nullptr,
        gCalendarHotButton == CALENDAR_BUTTON_NEXT_MONTH, gCalendarPressedButton == CALENDAR_BUTTON_NEXT_MONTH); x-=36;
    gCalendarHitTargets.previousMonth = RECT{x-30,14,x,42};
    calendarDrawButton(dc,gCalendarHitTargets.previousMonth,L"‹",p,true,false,nullptr,
        gCalendarHotButton == CALENDAR_BUTTON_PREVIOUS_MONTH, gCalendarPressedButton == CALENDAR_BUTTON_PREVIOUS_MONTH); x-=10;
    RECT monthText{225,8,(std::max)(228,x),48};
    const std::wstring monthLabel = std::to_wstring(gCalendarMonth.wYear)+L" 年 "+std::to_wstring(gCalendarMonth.wMonth)+L" 月";
    calendarDrawText(dc,monthLabel,monthText,p.headerText,DT_SINGLELINE|DT_VCENTER|DT_RIGHT|DT_END_ELLIPSIS);

    const int leftW=(std::max)(390,(std::min)(620,(width-48)*62/100));
    const int gridX=16, gridY=76, gridW=leftW, gridH=(std::max)(250,height-94);
    const int rightX=leftW+30, rightW=(std::max)(180,width-rightX-16);
    RECT card{gridX,gridY,gridX+gridW,gridY+gridH}; calendarFillRect(dc,card,nativeUi ? GetSysColor(COLOR_WINDOW) : p.surface);
    if (nativeUi) DrawEdge(dc, &card, EDGE_SUNKEN, BF_RECT); else calendarFrameRect(dc,card,p.border);
    const wchar_t* weekdays[]={L"日",L"一",L"二",L"三",L"四",L"五",L"六"};
    const int cellW=(gridW-16)/7, weekdayY=gridY+8, weekdayH=28;
    for(int col=0;col<7;++col){ RECT r{gridX+8+col*cellW,weekdayY,gridX+8+(col+1)*cellW,weekdayY+weekdayH}; calendarDrawText(dc,weekdays[col],r,nativeUi ? GetSysColor(COLOR_BTNTEXT) : p.mutedText,DT_SINGLELINE|DT_VCENTER|DT_CENTER); }
    RECT line{gridX+8,weekdayY+weekdayH,gridX+gridW-8,weekdayY+weekdayH+1}; calendarFillRect(dc,line,p.border);
    const int cellsY=line.bottom+2, cellH=(gridH-(cellsY-gridY)-8)/6;
    const int first=calendarWeekday(gCalendarMonth.wYear,gCalendarMonth.wMonth,1);
    const int monthDays=birthdayDaysInMonth(gCalendarMonth.wYear,gCalendarMonth.wMonth);
    SYSTEMTIME now{}; GetLocalTime(&now);
    for(int i=0;i<42;++i){
        const int raw=i-first+1; int yy=gCalendarMonth.wYear, mm=gCalendarMonth.wMonth, dd=raw; bool inMonth=true;
        if(raw<1){ inMonth=false; if(--mm<1){mm=12;--yy;} dd=birthdayDaysInMonth(yy,mm)+raw; }
        else if(raw>monthDays){ inMonth=false; dd=raw-monthDays; if(++mm>12){mm=1;++yy;} }
        const SYSTEMTIME date=calendarDateForMonthDay(yy,mm,dd);
        const int row=i/7,col=i%7;
        RECT cell{gridX+8+col*cellW,cellsY+row*cellH,gridX+8+(col+1)*cellW,cellsY+(row+1)*cellH};
        gCalendarHitTargets.dayCells[i]=cell; gCalendarHitTargets.cellDates[i]=date;
        const bool selected=date.wYear==gCalendarSelectedDate.wYear&&date.wMonth==gCalendarSelectedDate.wMonth&&date.wDay==gCalendarSelectedDate.wDay;
        const bool isToday=date.wYear==now.wYear&&date.wMonth==now.wMonth&&date.wDay==now.wDay;
        if (nativeUi) {
            calendarFillRect(dc, cell, selected ? GetSysColor(COLOR_HIGHLIGHT) : GetSysColor(COLOR_WINDOW));
            if (selected) DrawEdge(dc, &cell, EDGE_SUNKEN, BF_RECT);
            else calendarFrameRect(dc, cell, GetSysColor(COLOR_3DLIGHT));
        } else {
            if(selected) calendarFillRect(dc,cell,p.selection); else if(row%2) calendarFillRect(dc,cell,p.surfaceAlt);
            calendarFrameRect(dc,cell,p.borderHighlight);
        }
        RECT day{cell.left+7,cell.top+4,cell.right-4,cell.top+24};
        calendarDrawText(dc,std::to_wstring(dd),day,selected ? (nativeUi ? GetSysColor(COLOR_HIGHLIGHTTEXT) : p.selectionText)
            : (inMonth ? (nativeUi ? GetSysColor(COLOR_WINDOWTEXT) : p.text) : (nativeUi ? GetSysColor(COLOR_GRAYTEXT) : p.mutedText)));
        if(isToday&&!selected){ HPEN pen=CreatePen(PS_SOLID,1,nativeUi ? GetSysColor(COLOR_HIGHLIGHT) : p.header); HGDIOBJ op=SelectObject(dc,pen), ob=SelectObject(dc,GetStockObject(HOLLOW_BRUSH)); Ellipse(dc,cell.left+4,cell.top+2,cell.left+29,cell.top+27); SelectObject(dc,ob); SelectObject(dc,op); DeleteObject(pen); }
        const int birthdayIndex=calendarBirthdayIndexForDate(yy,mm,dd);
        if(birthdayIndex>=0){
            HBRUSH dot=CreateSolidBrush(selected ? (nativeUi ? GetSysColor(COLOR_HIGHLIGHTTEXT) : p.selectionText)
                : (nativeUi ? GetSysColor(COLOR_HIGHLIGHT) : p.header));
            HGDIOBJ old=SelectObject(dc,dot); Ellipse(dc,cell.right-18,cell.top+9,cell.right-8,cell.top+19);
            SelectObject(dc,old); DeleteObject(dot);
            RECT name{cell.left+6,cell.top+27,cell.right-4,cell.bottom-3};
            calendarDrawText(dc,gFriendBirthdays[static_cast<size_t>(birthdayIndex)].displayName,name,selected?p.selectionText:p.mutedText,DT_SINGLELINE|DT_VCENTER|DT_LEFT|DT_END_ELLIPSIS);
        }
    }

    RECT agenda{rightX,gridY,rightX+rightW,gridY+gridH*58/100};
    calendarFillRect(dc,agenda,nativeUi ? GetSysColor(COLOR_WINDOW) : p.surface);
    if (nativeUi) DrawEdge(dc, &agenda, EDGE_SUNKEN, BF_RECT); else calendarFrameRect(dc,agenda,p.border);
    const std::wstring selectedText=std::to_wstring(gCalendarSelectedDate.wYear)+L" 年 "+std::to_wstring(gCalendarSelectedDate.wMonth)+L" 月 "+std::to_wstring(gCalendarSelectedDate.wDay)+L" 日";
    RECT agendaTitle{rightX+12,gridY+8,rightX+rightW-12,gridY+34};
    calendarDrawText(dc,L"選取日期："+selectedText,agendaTitle,nativeUi ? GetSysColor(COLOR_BTNTEXT) : p.headerText,DT_SINGLELINE|DT_VCENTER|DT_LEFT|DT_END_ELLIPSIS);
    int agendaY=gridY+44; gCalendarHitTargets.agendaCount=0; bool any=false;
    for(size_t i=0;i<gFriendBirthdays.size()&&gCalendarHitTargets.agendaCount<10;++i){
        const auto& entry=gFriendBirthdays[i];
        if(!birthdayFallsOnDate(entry,gCalendarSelectedDate.wYear,gCalendarSelectedDate.wMonth,gCalendarSelectedDate.wDay)) continue;
        any=true; const int rowIndex=gCalendarHitTargets.agendaCount++;
        RECT row{rightX+8,agendaY,rightX+rightW-8,agendaY+34};
        gCalendarHitTargets.agendaRows[rowIndex]=row; gCalendarHitTargets.agendaIndices[rowIndex]=static_cast<int>(i);
        if(gCalendarSelectedBirthday==static_cast<int>(i)) calendarFillRect(dc,row,nativeUi ? GetSysColor(COLOR_HIGHLIGHT) : p.selection);
        RECT name{row.left+8,row.top+3,row.right-8,row.bottom-3};
        calendarDrawText(dc,entry.displayName,name,gCalendarSelectedBirthday==static_cast<int>(i)
            ? (nativeUi ? GetSysColor(COLOR_HIGHLIGHTTEXT) : p.selectionText) : p.text);
        agendaY+=36;
    }
    if(!any){ RECT empty{rightX+14,agendaY+4,rightX+rightW-12,agendaY+42}; calendarDrawText(dc,L"這一天尚未登記好友生日。",empty,p.mutedText,DT_WORDBREAK|DT_LEFT|DT_TOP); }

    RECT upcoming{rightX,agenda.bottom+12,rightX+rightW,gridY+gridH};
    calendarFillRect(dc,upcoming,nativeUi ? GetSysColor(COLOR_WINDOW) : p.surface);
    if (nativeUi) DrawEdge(dc, &upcoming, EDGE_SUNKEN, BF_RECT); else calendarFrameRect(dc,upcoming,p.border);
    RECT upTitle{rightX+12,agenda.bottom+18,rightX+rightW-12,agenda.bottom+44}; calendarDrawText(dc,L"即將到來的生日",upTitle,nativeUi ? GetSysColor(COLOR_BTNTEXT) : p.headerText);
    std::vector<std::pair<int,size_t>> ordered; ordered.reserve(gFriendBirthdays.size());
    for(size_t i=0;i<gFriendBirthdays.size();++i) ordered.push_back({calendarDaysUntilBirthday(gFriendBirthdays[i],now),i});
    std::sort(ordered.begin(),ordered.end(),[](const auto&a,const auto&b){return a.first==b.first?a.second<b.second:a.first<b.first;});
    int yy=upTitle.bottom+4,shown=0;
    for(const auto& item:ordered){ if(shown>=6||yy+26>upcoming.bottom-5) break; const auto& e=gFriendBirthdays[item.second];
        RECT row{rightX+12,yy,rightX+rightW-12,yy+24};
        calendarDrawText(dc,std::to_wstring(e.month)+L"/"+std::to_wstring(e.day),RECT{row.left,row.top,row.left+48,row.bottom},p.mutedText);
        calendarDrawText(dc,e.displayName,RECT{row.left+52,row.top,row.right-64,row.bottom},p.text);
        const std::wstring remaining=item.first==0?L"今天":L"還有 "+std::to_wstring(item.first)+L" 天";
        calendarDrawText(dc,remaining,RECT{row.right-66,row.top,row.right,row.bottom},p.mutedText,DT_SINGLELINE|DT_VCENTER|DT_RIGHT|DT_END_ELLIPSIS);
        yy+=26;++shown;
    }
    if(shown==0){RECT empty{rightX+12,yy+4,rightX+rightW-12,yy+28};calendarDrawText(dc,L"尚未登記任何生日。",empty,p.mutedText);}
    if(!gCalendarFriendLoadStatus.empty()){RECT status{rightX+12,upcoming.bottom-26,rightX+rightW-12,upcoming.bottom-6};calendarDrawText(dc,gCalendarFriendLoadStatus,status,p.mutedText,DT_SINGLELINE|DT_VCENTER|DT_LEFT|DT_END_ELLIPSIS);}
}

void calendarChangeMonth(int delta) {
    calendarEnsureDate(); int year=gCalendarMonth.wYear, month=static_cast<int>(gCalendarMonth.wMonth)+delta;
    while(month<1){month+=12;--year;} while(month>12){month-=12;++year;}
    gCalendarMonth.wYear=static_cast<WORD>(year);gCalendarMonth.wMonth=static_cast<WORD>(month);gCalendarMonth.wDay=1;
    gCalendarSelectedDate.wYear=static_cast<WORD>(year);gCalendarSelectedDate.wMonth=static_cast<WORD>(month);gCalendarSelectedDate.wDay=1;
    gCalendarSelectedBirthday=-1;
}

constexpr int IDC_BDAY_FRIEND=8601, IDC_BDAY_MONTH=8602, IDC_BDAY_DAY=8603,
    IDC_BDAY_YEAR=8604, IDC_BDAY_NOTE=8605, IDC_BDAY_SAVE=8606, IDC_BDAY_CANCEL=8607;
// The birthday editor is defined before the shared secondary-window theme code.
// Declare the helper here so the first CreateWindowEx call sees its prototype.
void applySecondaryWindowTheme(HWND hwnd, bool enable);
void checkFriendBirthdayReminders();

LRESULT CALLBACK BirthdayEditorProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCCREATE){auto* cs=reinterpret_cast<CREATESTRUCTW*>(lp);SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(cs->lpCreateParams));}
    auto* state=reinterpret_cast<BirthdayEditorState*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    switch(msg){
    case WM_CREATE:{
        if(!state)return -1;state->window=hwnd;
        if (gBirthdayCakeIcon) { SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(gBirthdayCakeIcon)); SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(gBirthdayCakeIcon)); }
        auto label=[&](const wchar_t* text,int y){HWND c=CreateWindowW(L"STATIC",text,WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,y,80,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);if(gFont)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(gFont),TRUE);};
        label(L"VRChat 好友：",18);
        HWND friends=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,104,18,350,180,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_FRIEND),GetModuleHandleW(nullptr),nullptr);
        for(size_t i=0;i<gBirthdayFriendContacts.size();++i){std::wstring name=gBirthdayFriendContacts[i].displayName;if(name.empty())name=utf8ToWide(gBirthdayFriendContacts[i].userId);SendMessageW(friends,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name.c_str()));SendMessageW(friends,CB_SETITEMDATA,i,static_cast<LPARAM>(i));}
        label(L"生日：",58);
        HWND months=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,104,58,88,160,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_MONTH),GetModuleHandleW(nullptr),nullptr);
        HWND days=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,202,58,88,160,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_DAY),GetModuleHandleW(nullptr),nullptr);
        for(int i=1;i<=12;++i){auto text=std::to_wstring(i)+L" 月";SendMessageW(months,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));}
        for(int i=1;i<=31;++i){auto text=std::to_wstring(i)+L" 日";SendMessageW(days,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));}
        label(L"出生年份：",98);
        HWND year=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_NUMBER|ES_AUTOHSCROLL,104,98,88,24,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_YEAR),GetModuleHandleW(nullptr),nullptr);
        label(L"備註：",138);
        HWND note=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL,104,138,350,76,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_NOTE),GetModuleHandleW(nullptr),nullptr);
        HWND save=CreateWindowW(L"BUTTON",L"保存",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,270,232,84,30,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_SAVE),GetModuleHandleW(nullptr),nullptr);
        HWND cancel=CreateWindowW(L"BUTTON",L"取消",WS_CHILD|WS_VISIBLE|WS_TABSTOP,366,232,84,30,hwnd,reinterpret_cast<HMENU>(IDC_BDAY_CANCEL),GetModuleHandleW(nullptr),nullptr);
        HWND controls[]={friends,months,days,year,note,save,cancel};for(HWND c:controls)if(c&&gFont)SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(gFont),TRUE);
        int month=state->defaultMonth>0?state->defaultMonth:1,day=state->defaultDay>0?state->defaultDay:1;
        if(state->editIndex>=0&&state->editIndex<static_cast<int>(gFriendBirthdays.size())){
            const auto& entry=gFriendBirthdays[static_cast<size_t>(state->editIndex)];month=entry.month;day=entry.day;
            SetWindowTextW(year,entry.birthYear?std::to_wstring(entry.birthYear).c_str():L"");SetWindowTextW(note,entry.note.c_str());
            int found=-1;for(size_t i=0;i<gBirthdayFriendContacts.size();++i)if(gBirthdayFriendContacts[i].userId==entry.userId){found=static_cast<int>(i);break;}
            if(found<0){gBirthdayFriendContacts.push_back({entry.userId,entry.displayName});found=static_cast<int>(gBirthdayFriendContacts.size()-1);SendMessageW(friends,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(entry.displayName.c_str()));SendMessageW(friends,CB_SETITEMDATA,found,found);}
            SendMessageW(friends,CB_SETCURSEL,found,0);
        }else if(SendMessageW(friends,CB_GETCOUNT,0,0)>0)SendMessageW(friends,CB_SETCURSEL,0,0);
        SendMessageW(months,CB_SETCURSEL,month-1,0);SendMessageW(days,CB_SETCURSEL,day-1,0);
        return 0;
    }
    case WM_COMMAND:
        if(!state)break;
        if(LOWORD(wp)==IDC_BDAY_CANCEL&&HIWORD(wp)==BN_CLICKED){state->done=true;DestroyWindow(hwnd);return 0;}
        if(LOWORD(wp)==IDC_BDAY_SAVE&&HIWORD(wp)==BN_CLICKED){
            HWND friends=GetDlgItem(hwnd,IDC_BDAY_FRIEND);int selected=static_cast<int>(SendMessageW(friends,CB_GETCURSEL,0,0));
            int mi=static_cast<int>(SendMessageW(GetDlgItem(hwnd,IDC_BDAY_MONTH),CB_GETCURSEL,0,0));
            int di=static_cast<int>(SendMessageW(GetDlgItem(hwnd,IDC_BDAY_DAY),CB_GETCURSEL,0,0));
            if(selected<0||selected>=static_cast<int>(gBirthdayFriendContacts.size())||mi<0||di<0){MessageBoxW(hwnd,L"請選擇好友、生日月份及日期。",L"生日資料",MB_OK|MB_ICONINFORMATION);return 0;}
            const int month=mi+1,day=di+1;std::wstring yearText=getText(GetDlgItem(hwnd,IDC_BDAY_YEAR));int year=yearText.empty()?0:_wtoi(yearText.c_str());SYSTEMTIME now{};GetLocalTime(&now);
            if((!yearText.empty()&&(year<1900||year>now.wYear))||!validBirthdayDate(month,day,year)){MessageBoxW(hwnd,L"生日日期或出生年份不正確。出生年份可留空；若填寫，請介於 1900 年至今年。",L"生日資料",MB_OK|MB_ICONWARNING);return 0;}
            const auto& contact=gBirthdayFriendContacts[static_cast<size_t>(selected)];FriendBirthday updated;updated.userId=contact.userId;updated.displayName=contact.displayName;updated.month=month;updated.day=day;updated.birthYear=year;updated.note=getText(GetDlgItem(hwnd,IDC_BDAY_NOTE));
            int existing=-1;for(size_t i=0;i<gFriendBirthdays.size();++i)if(gFriendBirthdays[i].userId==updated.userId){existing=static_cast<int>(i);break;}
            if(state->editIndex>=0&&state->editIndex<static_cast<int>(gFriendBirthdays.size())){
                const auto old=gFriendBirthdays[static_cast<size_t>(state->editIndex)];
                if(old.userId==updated.userId){updated.lastRemindedYear=(old.month==month&&old.day==day)?old.lastRemindedYear:0;gFriendBirthdays[static_cast<size_t>(state->editIndex)]=updated;}
                else {gFriendBirthdays.erase(gFriendBirthdays.begin()+state->editIndex);if(existing==state->editIndex)existing=-1;else if(existing>state->editIndex)--existing;}
            }
            if(existing>=0&&!(state->editIndex>=0&&state->editIndex==existing)){updated.lastRemindedYear=gFriendBirthdays[static_cast<size_t>(existing)].lastRemindedYear;gFriendBirthdays[static_cast<size_t>(existing)]=updated;}
            else if(state->editIndex<0||state->editIndex>=static_cast<int>(gFriendBirthdays.size())||gFriendBirthdays[static_cast<size_t>(state->editIndex)].userId!=updated.userId)gFriendBirthdays.push_back(updated);
            std::stable_sort(gFriendBirthdays.begin(),gFriendBirthdays.end(),[](const FriendBirthday&a,const FriendBirthday&b){if(a.month!=b.month)return a.month<b.month;if(a.day!=b.day)return a.day<b.day;return _wcsicmp(a.displayName.c_str(),b.displayName.c_str())<0;});
            saveFriendBirthdays();gCalendarSelectedBirthday=-1;gCalendarSelectedDate.wMonth=static_cast<WORD>(month);gCalendarSelectedDate.wDay=static_cast<WORD>(day);gCalendarMonth.wMonth=static_cast<WORD>(month);gCalendarMonth.wDay=1;
            for(size_t i=0;i<gFriendBirthdays.size();++i)if(gFriendBirthdays[i].userId==updated.userId){gCalendarSelectedBirthday=static_cast<int>(i);break;}
            state->saved=true;state->done=true;if(gCalendarPage)InvalidateRect(gCalendarPage,nullptr,TRUE);checkFriendBirthdayReminders();DestroyWindow(hwnd);return 0;
        }
        break;
    case WM_CLOSE:if(state)state->done=true;DestroyWindow(hwnd);return 0;
    case WM_NCDESTROY:if(state){state->window=nullptr;state->done=true;}SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);return DefWindowProcW(hwnd,msg,wp,lp);
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

void openBirthdayEditor(HWND owner,int editIndex){
    if(gCurrentUser.str("id").empty()){MessageBoxW(owner,L"請先登入 VRChat，再登記好友生日。",L"VRC Classic 行事曆",MB_OK|MB_ICONINFORMATION);return;}
    if(!gBirthdayContactsLoaded){beginBirthdayFriendLoad();MessageBoxW(owner,L"正在讀取 VRChat 好友清單。完成後請再次按下「新增生日」。",L"VRC Classic 行事曆",MB_OK|MB_ICONINFORMATION);return;}
    if(gBirthdayFriendContacts.empty()){MessageBoxW(owner,gCalendarFriendLoadStatus.empty()?L"目前沒有可用的 VRChat 好友。":gCalendarFriendLoadStatus.c_str(),L"VRC Classic 行事曆",MB_OK|MB_ICONWARNING);return;}
    static bool registered=false;
    if(!registered){WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=BirthdayEditorProc;wc.hInstance=GetModuleHandleW(nullptr);wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);wc.lpszClassName=L"VRCClassicBirthdayEditor";if(!RegisterClassExW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;registered=true;}
    BirthdayEditorState state;state.editIndex=editIndex;calendarEnsureDate();state.defaultMonth=gCalendarSelectedDate.wMonth;state.defaultDay=gCalendarSelectedDate.wDay;
    HWND dialog=CreateWindowExW(WS_EX_DLGMODALFRAME|WS_EX_CONTROLPARENT,L"VRCClassicBirthdayEditor",editIndex>=0?L"編輯好友生日":L"新增好友生日",WS_CAPTION|WS_SYSMENU|WS_POPUP,CW_USEDEFAULT,CW_USEDEFAULT,490,320,owner,nullptr,GetModuleHandleW(nullptr),&state);
    if(!dialog)return;
    if(VrcClassicIsCustomTheme(gUiTheme))applySecondaryWindowTheme(dialog,true);
    RECT r{};GetWindowRect(owner,&r);SetWindowPos(dialog,HWND_TOP,r.left+((r.right-r.left)-490)/2,r.top+((r.bottom-r.top)-320)/2,490,320,SWP_SHOWWINDOW);
    EnableWindow(owner,FALSE);SetForegroundWindow(dialog);UpdateWindow(dialog);MSG m{};
    while(IsWindow(dialog)&&!state.done){BOOL got=GetMessageW(&m,nullptr,0,0);if(got<=0){state.done=true;break;}if(!IsDialogMessageW(dialog,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
    if(IsWindow(dialog))DestroyWindow(dialog);EnableWindow(owner,TRUE);SetActiveWindow(owner);RedrawWindow(owner,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

LRESULT CALLBACK CalendarPageProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps{}; HDC target = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc); const int w = rc.right, h = rc.bottom;
        HDC memory = CreateCompatibleDC(target);
        HBITMAP bitmap = memory ? CreateCompatibleBitmap(target, (std::max)(1, w), (std::max)(1, h)) : nullptr;
        HGDIOBJ old = bitmap ? SelectObject(memory, bitmap) : nullptr;
        if (memory && bitmap) { calendarPaintPage(hwnd, memory); BitBlt(target, 0, 0, w, h, memory, 0, 0, SRCCOPY); }
        else calendarPaintPage(hwnd, target);
        if (old && old != HGDI_ERROR) SelectObject(memory, old);
        if (bitmap) DeleteObject(bitmap);
        if (memory) DeleteDC(memory);
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_MOUSEMOVE: {
        POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        if (!gCalendarTrackMouseLeave) {
            TRACKMOUSEEVENT track{}; track.cbSize = sizeof(track);
            track.dwFlags = TME_LEAVE; track.hwndTrack = hwnd;
            gCalendarTrackMouseLeave = TrackMouseEvent(&track) != FALSE;
        }
        const int oldHot = gCalendarHotButton;
        gCalendarHotButton = calendarButtonAtPoint(point);
        if (oldHot != gCalendarHotButton) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSELEAVE:
        gCalendarTrackMouseLeave = false;
        if (gCalendarHotButton != CALENDAR_BUTTON_NONE) {
            gCalendarHotButton = CALENDAR_BUTTON_NONE;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONDOWN: {
        POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        const int button = calendarButtonAtPoint(point);
        if (button != CALENDAR_BUTTON_NONE) {
            gCalendarPressedButton = button;
            gCalendarHotButton = button;
            SetCapture(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP:{
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        const int pressedButton = gCalendarPressedButton;
        const int releasedButton = calendarButtonAtPoint(pt);
        if (GetCapture() == hwnd) ReleaseCapture();
        gCalendarPressedButton = CALENDAR_BUTTON_NONE;
        gCalendarHotButton = releasedButton;
        if (pressedButton != CALENDAR_BUTTON_NONE) {
            if (pressedButton == releasedButton) {
                switch (pressedButton) {
                case CALENDAR_BUTTON_PREVIOUS_MONTH: calendarChangeMonth(-1); break;
                case CALENDAR_BUTTON_NEXT_MONTH: calendarChangeMonth(1); break;
                case CALENDAR_BUTTON_TODAY:
                    GetLocalTime(&gCalendarSelectedDate); gCalendarMonth=gCalendarSelectedDate;
                    gCalendarMonth.wDay=1; gCalendarSelectedBirthday=-1; break;
                case CALENDAR_BUTTON_ADD_BIRTHDAY: openBirthdayEditor(hwnd,-1); break;
                case CALENDAR_BUTTON_EDIT_BIRTHDAY:
                    if (gCalendarSelectedBirthday >= 0) openBirthdayEditor(hwnd,gCalendarSelectedBirthday);
                    break;
                case CALENDAR_BUTTON_DELETE_BIRTHDAY:
                    if (gCalendarSelectedBirthday>=0&&gCalendarSelectedBirthday<static_cast<int>(gFriendBirthdays.size())) {
                        const auto entry=gFriendBirthdays[static_cast<size_t>(gCalendarSelectedBirthday)];
                        const std::wstring prompt=L"確定要刪除「"+entry.displayName+L"」的生日登記嗎？";
                        if(MessageBoxW(hwnd,prompt.c_str(),L"刪除生日登記",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)==IDYES){
                            gFriendBirthdays.erase(gFriendBirthdays.begin()+gCalendarSelectedBirthday);
                            gCalendarSelectedBirthday=-1; saveFriendBirthdays();
                        }
                    }
                    break;
                }
            }
            InvalidateRect(hwnd,nullptr,TRUE); return 0;
        }
        // A mouse-up over a button without a matching button-down must not
        // activate it; non-button clicks continue to select dates and agenda rows.
        if (releasedButton != CALENDAR_BUTTON_NONE) { InvalidateRect(hwnd,nullptr,FALSE); return 0; }
        auto hit=[&](const RECT&r){return PtInRect(&r,pt)!=FALSE;};
        bool selected=false;
        for(int i=0;i<42;++i)if(hit(gCalendarHitTargets.dayCells[i])){
            gCalendarSelectedDate=gCalendarHitTargets.cellDates[i];
            if(gCalendarSelectedDate.wMonth!=gCalendarMonth.wMonth||gCalendarSelectedDate.wYear!=gCalendarMonth.wYear){gCalendarMonth=gCalendarSelectedDate;gCalendarMonth.wDay=1;}
            gCalendarSelectedBirthday=calendarBirthdayIndexForDate(gCalendarSelectedDate.wYear,gCalendarSelectedDate.wMonth,gCalendarSelectedDate.wDay);
            selected=true;break;
        }
        if(!selected)for(int i=0;i<gCalendarHitTargets.agendaCount;++i)if(hit(gCalendarHitTargets.agendaRows[i])){gCalendarSelectedBirthday=gCalendarHitTargets.agendaIndices[i];break;}
        InvalidateRect(hwnd,nullptr,TRUE);return 0;}
    case WM_CANCELMODE:
        if (GetCapture() == hwnd) ReleaseCapture();
        gCalendarPressedButton = CALENDAR_BUTTON_NONE;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_CAPTURECHANGED:
        gCalendarPressedButton = CALENDAR_BUTTON_NONE;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDBLCLK:{POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};for(int i=0;i<gCalendarHitTargets.agendaCount;++i)if(PtInRect(&gCalendarHitTargets.agendaRows[i],pt)){gCalendarSelectedBirthday=gCalendarHitTargets.agendaIndices[i];openBirthdayEditor(hwnd,gCalendarSelectedBirthday);return 0;}return 0;}
    case WM_MOUSEWHEEL:calendarChangeMonth(GET_WHEEL_DELTA_WPARAM(wp)<0?1:-1);InvalidateRect(hwnd,nullptr,TRUE);return 0;
    case WM_KEYDOWN:if(wp==VK_LEFT)calendarChangeMonth(-1);else if(wp==VK_RIGHT)calendarChangeMonth(1);else if(wp==VK_HOME){GetLocalTime(&gCalendarSelectedDate);gCalendarMonth=gCalendarSelectedDate;gCalendarMonth.wDay=1;}InvalidateRect(hwnd,nullptr,TRUE);return 0;
    case WM_SIZE:InvalidateRect(hwnd,nullptr,TRUE);return 0;
    case WM_NCDESTROY:if(gCalendarPage==hwnd)gCalendarPage=nullptr;return DefWindowProcW(hwnd,msg,wp,lp);
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

void registerCalendarPageClass(HINSTANCE instance){
    static bool registered=false;if(registered)return;WNDCLASSEXW wc{sizeof(wc)};wc.lpfnWndProc=CalendarPageProc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=nullptr;wc.lpszClassName=L"VRCClassicCalendarPage";if(RegisterClassExW(&wc)||GetLastError()==ERROR_CLASS_ALREADY_EXISTS)registered=true;
}

void checkFriendBirthdayReminders(){
    if(!gBirthdayReminderEnabled||gBirthdayAccountId.empty()||gBirthdayAccountId!=gCurrentUser.str("id")||gFriendBirthdays.empty())return;
    SYSTEMTIME now{};GetLocalTime(&now);bool changed=false,queued=false;
    for(auto& entry:gFriendBirthdays){
        if(!birthdayFallsOnDate(entry,now.wYear,now.wMonth,now.wDay)||entry.lastRemindedYear==now.wYear)continue;
        std::wstring body=entry.displayName+L" 今天生日！";if(!entry.note.empty())body+=L"\n"+entry.note;
        if(gNotificationPopupQueue.size()>=12)gNotificationPopupQueue.pop_front();gNotificationPopupQueue.push_back({L"好友生日提醒",body,NS_OTHER,true});
        entry.lastRemindedYear=now.wYear;changed=true;queued=true;
    }
    if(changed)saveFriendBirthdays();if(queued&&gMain&&IsWindow(gMain))SetTimer(gMain,IDT_NOTIFICATION_POPUP,1800,nullptr);
}

std::string cachedWorldName(const std::string& worldId, bool fetchIfMissing = true) {
    {
        std::lock_guard<std::mutex> guard(gWorldNameCacheMutex);
        auto it = gWorldNameCache.find(worldId);
        if (it != gWorldNameCache.end()) return it->second;
    }
    if (!fetchIfMissing) return "";
    std::string name, imageUrl;
    try {
        Json world = gApi.get(L"worlds/" + utf8ToWide(worldId));
        name = world.str("name");
        imageUrl = world.str("imageUrl");
        if (imageUrl.empty()) imageUrl = world.str("thumbnailImageUrl");
    } catch (...) { name.clear(); imageUrl.clear(); }
    {
        std::lock_guard<std::mutex> guard(gWorldNameCacheMutex);
        gWorldNameCache.emplace(worldId, name);
        gWorldImageUrlCache[worldId] = imageUrl;
    }
    return name;
}
void resolveActivityWorldNamesAsync(const std::vector<std::string>& worldIds, const std::string& accountId) {
    std::vector<std::string> pending;
    {
        std::lock_guard<std::mutex> guard(gActivityWorldNamePendingMutex);
        for (const std::string& worldId : worldIds) {
            if (worldId.rfind("wrld_", 0) != 0 || gActivityWorldNamePending.count(worldId)) continue;
            gActivityWorldNamePending.insert(worldId);
            pending.push_back(worldId);
        }
    }
    if (pending.empty()) return;
    std::thread([pending = std::move(pending), accountId]() {
        bool updated = false;
        for (const std::string& worldId : pending) {
            std::string name, imageUrl;
            try {
                Json world = gApi.get(L"worlds/" + utf8ToWide(worldId));
                name = world.str("name");
                imageUrl = world.str("imageUrl");
                if (imageUrl.empty()) imageUrl = world.str("thumbnailImageUrl");
            } catch (...) { /* Keep the ID and retry on a later explicit refresh. */ }
            if (!name.empty()) {
                std::lock_guard<std::mutex> cacheGuard(gWorldNameCacheMutex);
                gWorldNameCache[worldId] = name;
                gWorldImageUrlCache[worldId] = imageUrl;
                updated = true;
            }
            std::lock_guard<std::mutex> pendingGuard(gActivityWorldNamePendingMutex);
            gActivityWorldNamePending.erase(worldId);
        }
        if (updated && gMain && IsWindow(gMain) && gCurrentUser.str("id") == accountId)
            PostMessageW(gMain, WM_APP_ACTIVITY_WORLD_NAMES_READY, 0, 0);
    }).detach();
}
std::string cachedWorldImageUrl(const std::string& worldId) {
    std::lock_guard<std::mutex> guard(gWorldNameCacheMutex);
    auto it = gWorldImageUrlCache.find(worldId);
    return it == gWorldImageUrlCache.end() ? std::string() : it->second;
}
int pageCountFor(int records, int pageSize) {
    if (records <= 0 || pageSize <= 0) return 0;
    return (records + pageSize - 1) / pageSize;
}
Json fetchFriendLocations(bool resolveWorldNames) {
    Json self = gApi.get(L"auth/user");
    Json::Array online;
    Json::Array allFriends;
    std::set<std::string> seenAll;
    auto addAll = [&](const Json& user) {
        const std::string id = user.str("id");
        if (!id.empty() && seenAll.insert(id).second) allFriends.push_back(user);
    };
    for (int offset = 0; offset < 20000; offset += 100) {
        Json page = gApi.get(L"auth/user/friends?offline=false&n=100&offset=" + std::to_wstring(offset));
        const Json::Array* rows = findResponseArray(page);
        if (!rows) throw std::runtime_error("好友位置 API 回傳格式不是清單。");
        for (const Json& source : *rows) {
            const std::string id = source.str("id");
            std::string location = source.str("location");
            if (location.empty()) {
                const std::string worldId = source.str("worldId");
                const std::string instanceId = source.str("instanceId");
                if (worldId.rfind("wrld_", 0) == 0 && !instanceId.empty()) location = worldId + ":" + instanceId;
            }
            Json copy = source;
            if (!location.empty()) if (auto* object = std::get_if<Json::Object>(&copy.value)) (*object)["location"].value = location;
            if (!id.empty() && location.rfind("wrld_", 0) == 0) {
                const size_t colon = location.find(':');
                const std::string worldId = location.substr(0, colon);
                const std::string worldName = cachedWorldName(worldId, true);
                if (auto* object = std::get_if<Json::Object>(&copy.value)) {
                    (*object)["locationWorldName"].value = worldName;
                    (*object)["locationWorldImageUrl"].value = cachedWorldImageUrl(worldId);
                }
                online.push_back(copy);
            }
            addAll(copy);
        }
        if (rows->size() < 100) break;
    }
    // The offline=true feed is used only for the local activity timeline; if a server
    // version does not expose it, the online location view still remains usable.
    try {
        for (int offset = 0; offset < 20000; offset += 100) {
            Json page = gApi.get(L"auth/user/friends?offline=true&n=100&offset=" + std::to_wstring(offset));
            const Json::Array* rows = findResponseArray(page);
            if (!rows) break;
            for (const Json& source : *rows) {
                Json copy = source;
                std::string location = source.str("location");
                if (location.empty()) {
                    const std::string worldId = source.str("worldId"), instanceId = source.str("instanceId");
                    if (worldId.rfind("wrld_", 0) == 0 && !instanceId.empty()) location = worldId + ":" + instanceId;
                }
                if (!location.empty()) if (auto* object = std::get_if<Json::Object>(&copy.value)) (*object)["location"].value = location;
                if (location.rfind("wrld_", 0) == 0) {
                    const std::string worldId = location.substr(0, location.find(':'));
                    const std::string worldName = cachedWorldName(worldId, true);
                    if (auto* object = std::get_if<Json::Object>(&copy.value)) {
                        (*object)["locationWorldName"].value = worldName;
                        (*object)["locationWorldImageUrl"].value = cachedWorldImageUrl(worldId);
                    }
                }
                addAll(copy);
            }
            if (rows->size() < 100) break;
        }
    } catch (...) { /* Activity feed continues with the active-friends snapshot. */ }
    Json result;
    result.value = Json::Object{{"self", std::move(self)}, {"friends", Json{std::move(online)}},
        {"allFriends", Json{std::move(allFriends)}}};
    return result;
}

std::wstring activityRootDirectory() {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring root = (n > 0 && n < MAX_PATH) ? appData : L".";
    root += L"\\VRCClassic\\Activity";
    CreateDirectoryW((root.substr(0, root.find_last_of(L"\\/"))).c_str(), nullptr);
    CreateDirectoryW(root.c_str(), nullptr);
    return root;
}
std::wstring activityAccountDirectory(const std::string& accountId) {
    std::wstring dir = activityRootDirectory() + L"\\" + utf8ToWide(accountId.empty() ? "unknown" : accountId);
    CreateDirectoryW(dir.c_str(), nullptr);
    return dir;
}
std::wstring activityEventsPath(const std::string& accountId) { return activityAccountDirectory(accountId) + L"\\events.jsonl"; }
std::wstring activitySnapshotPath(const std::string& accountId) { return activityAccountDirectory(accountId) + L"\\snapshot.json"; }
std::wstring activityTimeText(long long timestamp) {
    const std::time_t value = static_cast<std::time_t>(timestamp);
    std::tm local{};
    if (localtime_s(&local, &value) != 0) return L"";
    wchar_t buffer[64]{};
    swprintf_s(buffer, L"%04d-%02d-%02d %02d:%02d:%02d", local.tm_year + 1900, local.tm_mon + 1,
        local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec);
    return buffer;
}
void appendActivityEvent(const std::string& accountId, const std::string& userId,
    const std::wstring& displayName, const std::wstring& eventText, const std::wstring& location,
    const Json* sourceUser = nullptr) {
    if (accountId.empty()) return;
    Json item; Json::Object object;
    const long long now = static_cast<long long>(std::time(nullptr));
    object["timestamp"] = jsonNumber(static_cast<double>(now));
    object["time"] = jsonString(wideToUtf8(activityTimeText(now)));
    object["id"] = jsonString(userId);
    object["displayName"] = jsonString(wideToUtf8(displayName));
    object["event"] = jsonString(wideToUtf8(eventText));
    object["location"] = jsonString(wideToUtf8(location));
    if (sourceUser) {
        std::string room = sourceUser->str("location");
        if (room.empty() || room == "offline" || room == "private" || room == "traveling") room.clear();
        const std::string worldId = sourceUser->str("worldId").empty() && room.rfind("wrld_", 0) == 0
            ? room.substr(0, room.find(':')) : sourceUser->str("worldId");
        std::string instanceId = sourceUser->str("instanceId");
        const size_t colon = room.find(':');
        if (instanceId.empty() && colon != std::string::npos) instanceId = room.substr(colon + 1);
        object["roomLocation"] = jsonString(room);
        object["worldId"] = jsonString(worldId);
        object["instanceId"] = jsonString(instanceId);
        std::string worldName = sourceUser->str("locationWorldName", sourceUser->str("worldName"));
        if (worldName.empty() && worldId.rfind("wrld_", 0) == 0) worldName = cachedWorldName(worldId, true);
        object["worldName"] = jsonString(worldName);
    }
    item.value = std::move(object);
    const std::string bytes = serializeJson(item) + "\n";
    FILE* file = nullptr;
    if (_wfopen_s(&file, activityEventsPath(accountId).c_str(), L"ab") != 0 || !file) return;
    fwrite(bytes.data(), 1, bytes.size(), file);
    fflush(file);
    fclose(file);
}
bool activityOnline(const Json& user) {
    const std::string location = user.str("location");
    if (location == "offline") return false;
    const std::string status = lowerAscii(user.str("status"));
    const std::string platform = lowerAscii(user.str("last_platform", user.str("platform")));
    return status != "offline" && (!location.empty() || platform == "web" || status == "active" || status == "busy" || status == "ask me" || status == "join me");
}
std::wstring activityLocationLabel(const Json& user) {
    const std::string location = user.str("location");
    if (location.empty() || location == "offline") return L"離線／位置未公開";
    if (location == "private") return L"私人房間／位置未公開";
    if (location == "traveling") return L"旅行中";
    const std::string worldName = user.str("locationWorldName", user.str("worldName"));
    if (!worldName.empty()) return utf8ToWide(worldName);
    return utf8ToWide(location);
}
void writeActivitySnapshot(const std::string& accountId, const Json& snapshot) {
    const std::string bytes = serializeJson(snapshot);
    const std::wstring path = activitySnapshotPath(accountId);
    const std::wstring temp = path + L".tmp";
    FILE* file = nullptr;
    if (_wfopen_s(&file, temp.c_str(), L"wb") != 0 || !file) return;
    const size_t written = fwrite(bytes.data(), 1, bytes.size(), file);
    fflush(file); fclose(file);
    if (written == bytes.size()) MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    else DeleteFileW(temp.c_str());
}
void recordFriendActivitySnapshot(const std::string& accountId, const Json::Array& users) {
    if (accountId.empty()) return;
    Json previous;
    {
        std::ifstream in(activitySnapshotPath(accountId), std::ios::binary);
        if (in) {
            std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            std::string error; JsonParser parser(bytes); parser.parse(previous, error);
        }
    }
    const Json* previousFriends = previous.get("friends");
    const Json::Object* previousMap = previousFriends ? previousFriends->object() : nullptr;
    Json::Object nextMap;
    const bool hasBaseline = previousMap != nullptr;
    for (const Json& user : users) {
        const std::string id = user.str("id");
        if (id.empty()) continue;
        const std::wstring name = jsonText(user, "displayName", L"VRChat 使用者");
        auto it = previousMap ? previousMap->find(id) : Json::Object::const_iterator{};
        const Json* old = (previousMap && it != previousMap->end()) ? &it->second : nullptr;
        if (hasBaseline && old) {
            const bool wasOnline = activityOnline(*old), isOnline = activityOnline(user);
            const std::string oldPlatform = lowerAscii(old->str("last_platform", old->str("platform")));
            const std::string newPlatform = lowerAscii(user.str("last_platform", user.str("platform")));
            if (!wasOnline && isOnline) appendActivityEvent(accountId, id, name,
                newPlatform == "web" ? L"WEB 活躍" : L"VRChat 上線", activityLocationLabel(user), &user);
            else if (wasOnline && !isOnline) appendActivityEvent(accountId, id, name, L"離線", activityLocationLabel(*old), old);
            if (old->str("location") != user.str("location")) {
                if (old->str("location").rfind("wrld_", 0) == 0)
                    appendActivityEvent(accountId, id, name, L"離開世界／房間", activityLocationLabel(*old), old);
                if (user.str("location").rfind("wrld_", 0) == 0)
                    appendActivityEvent(accountId, id, name, L"前往世界／房間", activityLocationLabel(user), &user);
            }
            if (old->str("status") != user.str("status") || old->str("statusDescription") != user.str("statusDescription"))
                appendActivityEvent(accountId, id, name, L"變更社交狀態：「" + utf8ToWide(user.str("status")) + L"」 " + jsonText(user, "statusDescription"), activityLocationLabel(user), &user);
            if (old->str("currentAvatar") != user.str("currentAvatar") && !user.str("currentAvatar").empty())
                appendActivityEvent(accountId, id, name, L"更換 Avatar", activityLocationLabel(user), &user);
            if (old->str("displayName") != user.str("displayName"))
                appendActivityEvent(accountId, id, name, L"變更顯示名稱", activityLocationLabel(user), &user);
        }
        nextMap[id] = user;
    }
    Json snapshot; snapshot.value = Json::Object{{"updatedAt", jsonNumber(static_cast<double>(std::time(nullptr)))},
        {"friends", Json{std::move(nextMap)}}};
    writeActivitySnapshot(accountId, snapshot);
    gActivitySnapshotAccount = accountId;
}
bool activityMatchesFilter(const Json& item, int filter) {
    if (filter <= 0) return true;
    const std::wstring event = lowerCopy(jsonText(item, "event", L""));
    if (filter == 1) return event.find(L"上線") != std::wstring::npos || event.find(L"離線") != std::wstring::npos || event.find(L"活躍") != std::wstring::npos;
    if (filter == 2) return event.find(L"世界") != std::wstring::npos || event.find(L"房間") != std::wstring::npos || event.find(L"位置") != std::wstring::npos;
    if (filter == 3) return event.find(L"狀態") != std::wstring::npos;
    if (filter == 4) return event.find(L"avatar") != std::wstring::npos || event.find(L"角色") != std::wstring::npos;
    if (filter == 5) return event.find(L"名稱") != std::wstring::npos;
    return true;
}
bool activityMatchesSearch(const Json& item, const std::wstring& query) {
    if (query.empty()) return true;
    const std::wstring haystack = lowerCopy(jsonText(item,"displayName") + L" " + jsonText(item,"event") + L" " +
        jsonText(item,"location") + L" " + utf8ToWide(item.str("id")) + L" " + jsonText(item,"time"));
    return haystack.find(query) != std::wstring::npos;
}
void renderActivityFeed() {
    if (!gList || gCurrentUser.str("id").empty()) { if (gList) clearRows(); setStatus(L"請先登入 VRChat 才能查看資訊與動態。"); return; }
    if (gView != ViewKind::Activity || gColumnDefs.empty() || gColumnDefs[0].key != COL_DATE) setupColumnsForView(ViewKind::Activity);
    clearRows();
    const std::wstring search = lowerCopy(getText(gSearch));
    const std::string path = wideToUtf8(activityEventsPath(gCurrentUser.str("id")));
    std::ifstream in(activityEventsPath(gCurrentUser.str("id")), std::ios::binary);
    struct ActivityOffset { std::streamoff offset = 0; long long timestamp = 0; size_t sequence = 0; };
    std::vector<ActivityOffset> matches;
    std::string line;
    size_t sequence = 0;
    auto parseActivityTime = [](const std::string& value) -> long long {
        if (value.empty()) return 0;
        // Numeric Unix timestamps may be seconds or milliseconds. Require the
        // complete string to be numeric; strtoll's partial-prefix behaviour
        // would otherwise mistake an ISO date such as 2026-11-26T... for 2026.
        char* end = nullptr;
        const long double numeric = std::strtold(value.c_str(), &end);
        if (end && end != value.c_str() && *end == '\0' && std::isfinite(static_cast<double>(numeric))) {
            long double seconds = numeric;
            if (std::fabs(seconds) >= 100000000000.0L) seconds /= 1000.0L;
            if (seconds > 0 && seconds < 32503680000.0L) return static_cast<long long>(seconds);
        }
        int year = 0, month = 0, day = 0, hour = 0, minute = 0, second = 0;
        char separator = ' ';
        if (value.size() < 19 || sscanf_s(value.c_str(), "%d-%d-%d%c%d:%d:%d", &year, &month, &day,
                &separator, static_cast<unsigned>(sizeof(separator)), &hour, &minute, &second) != 7 ||
                (separator != 'T' && separator != 't' && separator != ' ')) return 0;
        if (year < 1970 || year > 3000 || month < 1 || month > 12 || day < 1 || day > 31 ||
            hour < 0 || hour > 23 || minute < 0 || minute > 59 || second < 0 || second > 60) return 0;
        std::tm parsed{}; parsed.tm_year = year - 1900; parsed.tm_mon = month - 1; parsed.tm_mday = day;
        parsed.tm_hour = hour; parsed.tm_min = minute; parsed.tm_sec = second; parsed.tm_isdst = -1;
        const std::string zone = value.size() > 19 ? value.substr(19) : std::string();
        if (!zone.empty() && (zone[0] == 'Z' || zone[0] == 'z' || zone[0] == '+' || zone[0] == '-')) {
            const std::time_t utc = _mkgmtime(&parsed);
            if (utc == static_cast<std::time_t>(-1)) return 0;
            long long offset = 0;
            if (zone[0] == '+' || zone[0] == '-') {
                int zh = 0, zm = 0;
                if (sscanf_s(zone.c_str() + 1, "%2d:%2d", &zh, &zm) == 2 && zh <= 23 && zm <= 59)
                    offset = static_cast<long long>(zh * 60 + zm) * 60 * (zone[0] == '+' ? 1 : -1);
            }
            return static_cast<long long>(utc) - offset;
        }
        const std::time_t local = std::mktime(&parsed);
        return local == static_cast<std::time_t>(-1) ? 0 : static_cast<long long>(local);
    };
    while (in) {
        const std::streamoff offset = static_cast<std::streamoff>(in.tellg());
        if (!std::getline(in, line)) break;
        const size_t currentSequence = sequence++;
        if (line.empty()) continue;
        Json row; std::string error; JsonParser parser(line);
        if (!parser.parse(row, error)) continue;
        if (activityMatchesFilter(row, gActivityFilterMode) && activityMatchesSearch(row, search)) {
            long long timestamp = 0;
            if (const Json* value = row.get("timestamp")) {
                if (const double* number = std::get_if<double>(&value->value)) {
                    long double seconds = static_cast<long double>(*number);
                    if (std::isfinite(*number)) {
                        if (std::fabs(seconds) >= 100000000000.0L) seconds /= 1000.0L;
                        if (seconds > 0 && seconds < 32503680000.0L) timestamp = static_cast<long long>(seconds);
                    }
                } else if (const std::string* text = std::get_if<std::string>(&value->value)) timestamp = parseActivityTime(*text);
            }
            // Older local history may only contain `time` (local or ISO-8601).
            if (timestamp == 0) timestamp = parseActivityTime(row.str("time"));
            matches.push_back({offset, timestamp, currentSequence});
        }
    }
    // Sort the complete filtered history before pagination: page 1 and the
    // first visible row are always the newest event. File sequence breaks ties
    // for legacy rows which share a second or have no usable timestamp.
    std::stable_sort(matches.begin(), matches.end(), [](const ActivityOffset& a, const ActivityOffset& b) {
        if (a.timestamp != b.timestamp) return a.timestamp > b.timestamp;
        return a.sequence > b.sequence;
    });
    gPageTotalRecords = static_cast<int>(std::min<size_t>(matches.size(), static_cast<size_t>((std::numeric_limits<int>::max)())));
    gPageTotalPages = pageCountFor(gPageTotalRecords, gPageSize);
    if (gPageTotalPages == 0) gCurrentPage = 0;
    else if (gCurrentPage >= gPageTotalPages) gCurrentPage = gPageTotalPages - 1;
    const size_t begin = std::min(matches.size(), static_cast<size_t>(gCurrentPage) * static_cast<size_t>(gPageSize));
    const size_t end = std::min(matches.size(), begin + static_cast<size_t>(gPageSize));
    std::vector<std::string> missingWorldNames;
    for (size_t index = begin; index < end; ++index) {
        in.clear(); in.seekg(matches[index].offset, std::ios::beg);
        if (!std::getline(in, line)) continue;
        Json row; std::string error; JsonParser parser(line);
        if (!parser.parse(row, error)) continue;
        std::string worldId = row.str("worldId");
        if (worldId.empty()) {
            const std::string location = row.str("roomLocation", row.str("location"));
            if (location.rfind("wrld_", 0) == 0) worldId = location.substr(0, location.find(':'));
        }
        if (row.str("worldName").empty() && worldId.rfind("wrld_", 0) == 0) {
            const std::string cached = cachedWorldName(worldId, false);
            if (cached.empty() && std::find(missingWorldNames.begin(), missingWorldNames.end(), worldId) == missingWorldNames.end())
                missingWorldNames.push_back(worldId);
        }
        gRows.push_back(row);
        insertDynamicRow(row, static_cast<int>(gRows.size() - 1), ViewKind::Activity);
    }
    if (!missingWorldNames.empty()) resolveActivityWorldNamesAsync(missingWorldNames, gCurrentUser.str("id"));
    // Always return the list to its first row after a full Activity refresh.
    if (ListView_GetItemCount(gList) > 0) ListView_EnsureVisible(gList, 0, FALSE);
    gPageHasNext = gCurrentPage + 1 < gPageTotalPages;
    updatePagingControls();
    std::wstring filterText = L"全部活動";
    const wchar_t* labels[] = {L"全部活動",L"上線／離線",L"世界／房間",L"社交狀態",L"Avatar",L"顯示名稱"};
    if (gActivityFilterMode >= 0 && gActivityFilterMode < 6) filterText = labels[gActivityFilterMode];
    std::wstring activityStatus;
    if (gUiLanguage == 1) activityStatus = L"アクティビティ：" + std::to_wstring(gPageTotalRecords) + L" 件／" + std::to_wstring(gCurrentPage + 1) + L" / " + std::to_wstring(gPageTotalPages) + L" ページ（" + uiText(filterText) + L"）。履歴はこの PC に保存され、自動削除されません。フレンドの項目をダブルクリックするとプロフィールを表示します。";
    else if (gUiLanguage == 2) activityStatus = L"활동 기록: " + std::to_wstring(gPageTotalRecords) + L"건 · " + std::to_wstring(gCurrentPage + 1) + L" / " + std::to_wstring(gPageTotalPages) + L"페이지(" + uiText(filterText) + L"). 기록은 이 PC에 저장되며 자동으로 삭제되지 않습니다. 친구 항목을 두 번 클릭하면 프로필을 볼 수 있습니다.";
    else if (gUiLanguage == 3) activityStatus = L"Activity: " + std::to_wstring(gPageTotalRecords) + L" matches · page " + std::to_wstring(gCurrentPage + 1) + L" of " + std::to_wstring(gPageTotalPages) + L" (" + uiText(filterText) + L"). History is stored locally and is not deleted automatically. Double-click a friend to open their profile.";
    else activityStatus = L"資訊與動態：符合條件 " + std::to_wstring(gPageTotalRecords) + L" 筆；目前顯示第 " +
        std::to_wstring(gCurrentPage + 1) + L" / " + std::to_wstring(gPageTotalPages) + L" 頁（" + filterText + L"）。紀錄保存在本機，不會自動清除。雙擊好友動態可開啟個人資料。";
    setStatus(activityStatus);
}

bool gActivityDeleteArmed = false;
bool gActivityDeleteReady = false;
DWORD gActivityDeleteStartedAt = 0;
void resetActivityDeleteArm() {
    if (gSettingsWindow && IsWindow(gSettingsWindow)) {
        KillTimer(gSettingsWindow, IDT_ACTIVITY_DELETE_ARM);
        HWND button = GetDlgItem(gSettingsWindow, IDC_CFG_CLEAR_ACTIVITY);
        if (button) {
            SetWindowTextW(button, uiText(L"永久刪除本機資訊與動態歷史…").c_str());
            EnableWindow(button, TRUE);
        }
    }
    gActivityDeleteArmed = false;
    gActivityDeleteReady = false;
    gActivityDeleteStartedAt = 0;
}

void clearActivityHistoryFiles() {
    const std::wstring root = activityRootDirectory();
    WIN32_FIND_DATAW data{};
    HANDLE find = FindFirstFileW((root + L"\\*").c_str(), &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            if (!(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0) continue;
            const std::wstring dir = root + L"\\" + data.cFileName;
            DeleteFileW((dir + L"\\events.jsonl").c_str());
            DeleteFileW((dir + L"\\snapshot.json").c_str());
            DeleteFileW((dir + L"\\snapshot.json.tmp").c_str());
            RemoveDirectoryW(dir.c_str());
        } while (FindNextFileW(find, &data));
        FindClose(find);
    }
    gActivitySnapshotAccount.clear();
    if (gView == ViewKind::Activity) renderActivityFeed();
    setStatus(L"已刪除所有本機資訊與動態歷史；既有資料快取與圖片快取未受影響。");
}

void clearActivityHistoryWithTripleWarning(HWND owner) {
    const HWND warningOwner = (gSettingsWindow && IsWindow(gSettingsWindow)) ? gSettingsWindow : owner;
    if (MessageBoxW(warningOwner, uiText(L"這會刪除本機保存的「資訊與動態」事件歷史。此操作不會刪除 VRChat 伺服器資料，也不會清除好友、世界、通知等 JSON／資料快取。\n\n要繼續嗎？").c_str(), uiText(L"刪除資訊與動態歷史").c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    if (MessageBoxW(warningOwner, uiText(L"事件檔案採追加式保存，刪除後無法由 VRC Classic 還原。請確認你要永久刪除所有登入帳號的本機動態歷史。\n\n要繼續嗎？").c_str(), uiText(L"永久刪除確認").c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    if (!gSettingsWindow || !IsWindow(gSettingsWindow)) {
        MessageBoxW(warningOwner, uiText(L"請先開啟程式設定視窗，再執行此操作。").c_str(), kAppName, MB_OK | MB_ICONINFORMATION);
        return;
    }
    resetActivityDeleteArm();
    gActivityDeleteArmed = true;
    gActivityDeleteReady = false;
    gActivityDeleteStartedAt = GetTickCount();
    HWND button = GetDlgItem(gSettingsWindow, IDC_CFG_CLEAR_ACTIVITY);
    if (button) {
        SetWindowTextW(button, uiText(L"請稍候…（3）").c_str());
        EnableWindow(button, FALSE);
    }
    SetTimer(gSettingsWindow, IDT_ACTIVITY_DELETE_ARM, 100, nullptr);
    SetActiveWindow(gSettingsWindow);
    setStatus(L"最後確認已在設定視窗內啟動；按鈕將在 3 秒後啟用。");
}

std::unique_ptr<UiResult> fetchViewResult(ViewKind view, const std::string& q, int pageIndex, int pageSize,
                                                const std::string& favoriteGroupName, int favoriteGroupCount, const std::string& accountId,
                                                bool exactOnlineCount = false, bool resolveWorldNames = true) {
    Json result;
    bool hasNextPage = false;
    int totalRecords = -1;
    int totalPages = -1;
    if ((view == ViewKind::FavoriteFriends || view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars) && favoriteGroupName.empty()) {
        const wchar_t* type = view == ViewKind::FavoriteFriends ? L"friend" : (view == ViewKind::FavoriteWorlds ? L"world" : L"avatar");
        auto r = std::make_unique<UiResult>(UiResult{ResultKind::FavoriteGroups});
        r->json = gApi.get(std::wstring(L"favorites/groups/") + type);
        r->message = std::to_wstring(static_cast<int>(view));
        return r;
    }
    if (view == ViewKind::FriendLocations) {
        result = fetchFriendLocations(resolveWorldNames);
    }
    else if (view == ViewKind::Friends || view == ViewKind::OnlineFriends || view == ViewKind::WebOnlineFriends) {
        Json::Array merged;
        std::set<std::string> seen;
        int activeCount = 0, offlineCount = 0;
        const bool needOffline = (view == ViewKind::Friends);
        const int globalOffset = pageIndex * pageSize;
        if (view == ViewKind::Friends) {
            ensureFriendFeedCounts(accountId, true, activeCount, offlineCount);
            totalRecords = activeCount + offlineCount;
            totalPages = pageCountFor(totalRecords, pageSize);
            int remaining = pageSize;
            if (globalOffset < activeCount) {
                const int take = std::min(remaining, activeCount - globalOffset);
                Json activeJson = fetchFriendFeed(false, take, globalOffset);
                const Json::Array* activeRows = findResponseArray(activeJson);
                if (!activeRows) throw std::runtime_error("好友 API（線上／活躍）回傳格式不是清單。");
                for (const auto& f : *activeRows) {
                    const std::string id = f.str("id");
                    if (!id.empty() && seen.insert(id).second) merged.push_back(f);
                }
                remaining -= static_cast<int>(activeRows->size());
            }
            const int offlineOffset = std::max(0, globalOffset - activeCount);
            if (remaining > 0 && offlineOffset < offlineCount) {
                const int take = std::min(remaining, offlineCount - offlineOffset);
                Json offlineJson = fetchFriendFeed(true, take, offlineOffset);
                const Json::Array* offlineRows = findResponseArray(offlineJson);
                if (!offlineRows) throw std::runtime_error("好友 API（離線）回傳格式不是清單。");
                for (const auto& f : *offlineRows) {
                    const std::string id = f.str("id");
                    if (!id.empty() && seen.insert(id).second) merged.push_back(f);
                }
            }
        } else {
            // Background polling only needs the active-feed page. When this view is
            // explicitly opened, count once so the page label can show an exact total.
            if (exactOnlineCount) {
                ensureFriendFeedCounts(accountId, false, activeCount, offlineCount);
                totalRecords = activeCount;
                totalPages = pageCountFor(totalRecords, pageSize);
            }
            Json activeJson = fetchFriendFeed(false, pageSize, globalOffset);
            const Json::Array* activeRows = findResponseArray(activeJson);
            if (!activeRows) throw std::runtime_error("好友 API（線上／活躍）回傳格式不是清單。");
            for (const auto& f : *activeRows) merged.push_back(f);
            hasNextPage = static_cast<int>(activeRows->size()) == pageSize;
            if (totalPages >= 0) hasNextPage = pageIndex + 1 < totalPages;
        }
        if (view == ViewKind::Friends) hasNextPage = pageIndex + 1 < totalPages;
        for (auto& f : merged) {
            std::string loc = f.str("location");
            if (loc.rfind("wrld_", 0) != 0) continue;
            const size_t colon = loc.find(':');
            const std::string worldId = loc.substr(0, colon);
            const std::string worldName = cachedWorldName(worldId, resolveWorldNames);
            if (auto* o = std::get_if<Json::Object>(&f.value)) (*o)["locationWorldName"].value = worldName;
        }
        result.value = std::move(merged);
    }
    else if (view == ViewKind::FavoriteFriends || view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars) {
        const wchar_t* type = view == ViewKind::FavoriteFriends ? L"friend" : (view == ViewKind::FavoriteWorlds ? L"world" : L"avatar");
        const std::wstring tag = utf8ToWide(urlEncode(favoriteGroupName));
        const int offset = pageIndex * pageSize;
        Json::Array favoriteRows;
        int favoriteFetched = 0;
        while (favoriteFetched < pageSize) {
            const int take = std::min(100, pageSize - favoriteFetched);
            Json favPage = gApi.get(std::wstring(L"favorites?type=") + type + L"&tag=" + tag +
                L"&n=" + std::to_wstring(take) + L"&offset=" + std::to_wstring(offset + favoriteFetched));
            const auto* pageRows = findResponseArray(favPage);
            if (!pageRows) throw std::runtime_error("收藏 API 回傳格式不是清單。");
            for (const Json& row : *pageRows) favoriteRows.push_back(row);
            favoriteFetched += static_cast<int>(pageRows->size());
            if (static_cast<int>(pageRows->size()) < take) break;
        }
        const Json::Array* fa = &favoriteRows;
        totalRecords = favoriteGroupCount;
        totalPages = totalRecords >= 0 ? pageCountFor(totalRecords, pageSize) : -1;
        hasNextPage = totalPages >= 0 ? pageIndex + 1 < totalPages : static_cast<int>(fa->size()) == pageSize;
        Json::Array objects;
        objects.reserve(fa->size());
        for (const auto& fav : *fa) {
            std::string id = fav.str("favoriteId");
            if (id.empty()) continue;
            try {
                std::wstring path = (view == ViewKind::FavoriteFriends ? L"users/" : (view == ViewKind::FavoriteWorlds ? L"worlds/" : L"avatars/")) + utf8ToWide(id);
                Json object = gApi.get(path);
                if (auto* fields = std::get_if<Json::Object>(&object.value)) {
                    Json::Array folderNames;
                    if (!favoriteGroupName.empty()) folderNames.push_back(jsonString(favoriteGroupName));
                    (*fields)["favoriteGroupNames"].value = std::move(folderNames);
                    (*fields)["isFavorite"].value = true;
                    (*fields)["favoriteRecordId"].value = fav.str("id");
                    if (const Json* tags = fav.get("tags")) (*fields)["favoriteTags"] = *tags;
                }
                objects.push_back(std::move(object));
            } catch (...) { /* deleted/inaccessible favorite: keep the page offset consumed */ }
        }
        result.value = std::move(objects);
    }
    else if (view == ViewKind::UploadedAvatars || view == ViewKind::UploadedWorlds) {
        const std::wstring endpoint = view == ViewKind::UploadedAvatars ? L"avatars?user=me&releaseStatus=all" : L"worlds?user=me&releaseStatus=all";
        Json::Array collected;
        const int offset = pageIndex * pageSize;
        int fetched = 0;
        while (fetched < pageSize) {
            const int take = std::min(100, pageSize - fetched);
            std::wstring path = endpoint + L"&n=" + std::to_wstring(take) + L"&offset=" + std::to_wstring(offset + fetched);
            if (!q.empty()) path += L"&search=" + utf8ToWide(urlEncode(q));
            Json page = gApi.get(path);
            const Json::Array* rows = findResponseArray(page);
            if (!rows) throw std::runtime_error("個人上傳資源 API 回傳格式不是清單。");
            for (const Json& row : *rows) collected.push_back(row);
            const int got = static_cast<int>(rows->size());
            fetched += got;
            if (got < take) break;
        }
        hasNextPage = static_cast<int>(collected.size()) == pageSize;
        result.value = std::move(collected);
    }
    else if (view == ViewKind::PrintsStickers) {
        Json::Array resources;
        const std::string selfId = accountId;
        if (!selfId.empty()) {
            try {
                Json prints = gApi.get(L"prints/user/" + utf8ToWide(selfId));
                const Json::Array* rows = findResponseArray(prints);
                if (rows) for (const Json& source : *rows) {
                    Json item = source;
                    if (auto* object = std::get_if<Json::Object>(&item.value)) {
                        (*object)["resourceKind"] = jsonString("拍立得");
                        std::string name = source.str("note");
                        if (name.empty()) name = source.str("worldName", "拍立得");
                        (*object)["resourceDisplayName"] = jsonString(name);
                        const Json* files = source.get("files");
                        if (files && source.str("imageUrl").empty()) {
                            std::string image = files->str("image");
                            if (!image.empty()) (*object)["imageUrl"] = jsonString(image);
                        }
                    }
                    resources.push_back(std::move(item));
                }
            } catch (...) { /* Prints may be unavailable for this account or API session. */ }
        }
        try {
            Json inventory = gApi.get(L"inventory?types=sticker&n=100&offset=0");
            const Json::Array* rows = findResponseArray(inventory);
            if (!rows) { const Json* data = inventory.get("data"); rows = data ? data->array() : nullptr; }
            if (rows) for (const Json& source : *rows) {
                Json item = source;
                if (auto* object = std::get_if<Json::Object>(&item.value)) {
                    (*object)["resourceKind"] = jsonString("貼圖");
                    std::string name = source.str("name"); if (name.empty()) name = source.str("id", "貼圖");
                    (*object)["resourceDisplayName"] = jsonString(name);
                }
                resources.push_back(std::move(item));
            }
        } catch (...) { /* Inventory permissions differ; keep accessible prints. */ }
        const std::wstring query = lowerCopy(utf8ToWide(q));
        const int typeFilter = gPrintStickerFilterMode.load();
        std::vector<Json> filtered;
        for (const Json& item : resources) {
            const std::string kind = item.str("resourceKind");
            if (typeFilter == 1 && kind != "拍立得") continue;
            if (typeFilter == 2 && kind != "貼圖") continue;
            if (!query.empty()) {
                const std::wstring haystack = lowerCopy(jsonText(item,"resourceDisplayName") + L" " + jsonText(item,"note") + L" " + jsonText(item,"worldName") + L" " + utf8ToWide(item.str("id")));
                if (haystack.find(query) == std::wstring::npos) continue;
            }
            filtered.push_back(item);
        }
        totalRecords = static_cast<int>(filtered.size());
        totalPages = pageCountFor(totalRecords, pageSize);
        const size_t begin = std::min(filtered.size(), static_cast<size_t>(pageIndex) * static_cast<size_t>(pageSize));
        const size_t end = std::min(filtered.size(), begin + static_cast<size_t>(pageSize));
        Json::Array pageRows;
        for (size_t i = begin; i < end; ++i) pageRows.push_back(std::move(filtered[i]));
        hasNextPage = pageIndex + 1 < totalPages;
        result.value = std::move(pageRows);
    }
    else if (view == ViewKind::Users) result = gApi.get(L"users?search=" + utf8ToWide(urlEncode(q)) + L"&n=50&offset=0");
    else if (view == ViewKind::Worlds) result = gApi.get(L"worlds?search=" + utf8ToWide(urlEncode(q)) + L"&n=50&offset=0");
    else if (view == ViewKind::Notifications) result = fetchNotifications();
    else {
        result = gApi.get(L"auth/user");
        if (view == ViewKind::Overview) {
            const std::string selfId = result.str("id");
            if (!selfId.empty()) {
                // /auth/user is intentionally compact. VRCX also reads the
                // profile endpoint with asSelf=true for the signed-in account;
                // merge the richer /users/{id} record as a fallback instead of
                // silently showing blanks when one endpoint omits a field.
                try {
                    Json fullUser = gApi.get(L"users/" + utf8ToWide(selfId));
                    if (auto* destination = std::get_if<Json::Object>(&result.value)) {
                        static const char* fallbackFields[] = {
                            "username", "displayName", "date_joined", "dateJoined", "createdAt",
                            "isVRCPlus", "isVrcPlus", "currentAvatar", "bio", "bioLinks",
                            "pronouns", "userLanguage", "userLanguageCode", "tags", "status", "statusDescription",
                            "state", "last_login", "lastLogin", "last_platform", "lastPlatform",
                            "profilePicOverride", "profilePicOverrideThumbnail", "userIcon",
                            "currentAvatarImageUrl", "currentAvatarThumbnailImageUrl", "bannerUrl"
                        };
                        for (const char* field : fallbackFields) {
                            const Json* source = fullUser.get(field);
                            if (!source || source->isNull()) continue;
                            auto existing = destination->find(field);
                            bool missing = existing == destination->end() || existing->second.isNull();
                            if (!missing) {
                                if (const auto* text = std::get_if<std::string>(&existing->second.value)) missing = text->empty();
                            }
                            if (missing) (*destination)[field] = *source;
                        }
                        (*destination)["fullUser"] = fullUser;
                    }
                } catch (...) { /* auth/user remains the authoritative session record */ }
                try {
                    Json profile = gApi.get(L"profile/" + utf8ToWide(selfId) + L"?asSelf=true");
                    // Some compatible API gateways wrap profile data in a `profile` member;
                    // normalize both shapes so the account page reads the same fields.
                    const Json* nestedProfile = profile.get("profile");
                    if (auto* object = std::get_if<Json::Object>(&result.value))
                        (*object)["profile"] = nestedProfile ? *nestedProfile : std::move(profile);
                } catch (...) {
                    // Keep auth/user fields; renderOverview has field-by-field fallbacks.
                }
                try {
                    Json standing = gApi.get(L"auth/user/accountStanding");
                    if (auto* object = std::get_if<Json::Object>(&result.value)) (*object)["accountStanding"] = std::move(standing);
                } catch (...) { /* Account standing is optional for older API versions. */ }
                const std::string avatarId = result.str("currentAvatar");
                if (!avatarId.empty()) try { Json avatar = gApi.get(L"avatars/" + utf8ToWide(avatarId)); if (auto* object = std::get_if<Json::Object>(&result.value)) (*object)["currentAvatarDetails"] = std::move(avatar); } catch (...) {}
                try { Json represented = gApi.get(L"users/" + utf8ToWide(selfId) + L"/groups/represented"); if (auto* object = std::get_if<Json::Object>(&result.value)) (*object)["representedGroup"] = std::move(represented); } catch (...) {}
                try { Json joined = gApi.get(L"users/" + utf8ToWide(selfId) + L"/groups"); if (auto* object = std::get_if<Json::Object>(&result.value)) (*object)["joinedGroups"] = std::move(joined); } catch (...) {}
                const std::string location = result.str("location");
                if (location.rfind("wrld_", 0) == 0) {
                    const size_t colon = location.find(':');
                    const std::string worldId = location.substr(0, colon);
                    try { Json world = gApi.get(L"worlds/" + utf8ToWide(worldId)); if (auto* object = std::get_if<Json::Object>(&result.value)) (*object)["currentWorld"] = std::move(world); } catch (...) {}
                    if (colon != std::string::npos) try {
                        Json instance = gApi.get(L"instances/" + utf8ToWide(location));
                        std::string ownerId = instance.str("ownerId", instance.str("creatorId"));
                        Json owner;
                        try {
                            if (ownerId.rfind("usr_", 0) == 0) owner = gApi.get(L"users/" + utf8ToWide(ownerId));
                            else if (ownerId.rfind("grp_", 0) == 0) owner = gApi.get(L"groups/" + utf8ToWide(ownerId));
                        } catch (...) {}
                        if (auto* object = std::get_if<Json::Object>(&result.value)) {
                            (*object)["currentInstance"] = std::move(instance);
                            if (!owner.isNull()) (*object)["currentInstanceOwner"] = std::move(owner);
                        }
                    } catch (...) {}
                }
            }
        }
    }
    auto r = std::make_unique<UiResult>(UiResult{view == ViewKind::Overview ? ResultKind::Overview : ResultKind::Rows});
    r->json = std::move(result);
    r->message = std::to_wstring(static_cast<int>(view));
    r->hasNextPage = hasNextPage;
    r->pageIndex = pageIndex;
    r->pageSize = pageSize;
    r->totalPages = totalPages;
    r->totalRecords = totalRecords;
    return r;
}
void applyCachedViewResult(const UiResult& result, bool smooth) {
    if (result.kind == ResultKind::Rows) {
        int v = _wtoi(result.message.c_str());
        renderArray(result.json, static_cast<ViewKind>(v), result.hasNextPage, result.pageIndex,
                    result.pageSize, result.totalPages, result.totalRecords, smooth);
    } else if (result.kind == ResultKind::FavoriteGroups) {
        handleFavoriteGroups(static_cast<ViewKind>(_wtoi(result.message.c_str())), result.json, true);
    } else if (result.kind == ResultKind::Overview) {
        gCurrentUser = result.json; renderOverview(gCurrentUser);
    }
}
void postBackgroundResult(UiResult* result) {
    if (!gMain || !IsWindow(gMain) || !PostMessageW(gMain, WM_APP_BACKGROUND_RESULT, 0, reinterpret_cast<LPARAM>(result))) delete result;
}
void startBackgroundRefresh(const std::string& accountId, const std::string& key, unsigned long long generation,
                            std::function<std::unique_ptr<UiResult>()> fetch) {
    if (key.empty()) return;
    {
        std::lock_guard<std::mutex> guard(gBackgroundMutex);
        if (!gBackgroundInFlight.insert(key).second) return;
    }
    std::thread([accountId, key, generation, fetch = std::move(fetch)]() mutable {
        std::unique_ptr<UiResult> result;
        try {
            result = fetch();
            CacheTask taskForKey;
            if (parseCacheTaskKey(key, taskForKey) && result->kind == ResultKind::FavoriteGroups) {
                const ViewKind favoriteView = static_cast<ViewKind>(_wtoi(result->message.c_str()));
                if (favoriteView == ViewKind::FavoriteFriends || favoriteView == ViewKind::FavoriteWorlds || favoriteView == ViewKind::FavoriteAvatars) {
                    const Json::Array* groups = findResponseArray(result->json);
                    if (groups) for (const auto& group : *groups) {
                        const std::string groupName = group.str("name");
                        if (groupName.empty()) continue;
                        registerCacheTask(accountId, makeAccountViewCacheKey(accountId, favoriteView, "", 0, taskForKey.pageSize, groupName));
                    }
                }
            }
            UiResult previous{ResultKind::Rows};
            if (parseCacheTaskKey(key, taskForKey) && taskForKey.view == ViewKind::Notifications &&
                readCachedResult(accountId, key, previous) && result->kind == ResultKind::Rows)
                result->newNotifications = findNewUnseenNotifications(previous, result->json);
            result->cacheKey = key;
            result->generation = generation;
            result->background = true;
            saveCachedResult(accountId, *result);
            {
                std::lock_guard<std::mutex> backoffGuard(gRefreshBackoffMutex);
                const DWORD successTick = GetTickCount();
                if (gRefreshBackoffUntil == 0 || static_cast<LONG>(successTick - gRefreshBackoffUntil) >= 0) {
                    gRefreshBackoffMs = 60000;
                    gRefreshBackoffUntil = 0;
                }
            }
            postBackgroundResult(result.release());
        } catch (const std::exception& e) {
            const std::string message = e.what();
            if (message.find("429") != std::string::npos) {
                const DWORD now = GetTickCount();
                std::lock_guard<std::mutex> backoffGuard(gRefreshBackoffMutex);
                gRefreshBackoffUntil = now + gRefreshBackoffMs;
                gRefreshBackoffMs = std::min<DWORD>(gRefreshBackoffMs * 2, 15 * 60 * 1000);
            }
            auto* error = new UiResult{ResultKind::Error};
            error->message = utf8ToWide(message); error->cacheKey = key;
            error->generation = generation; error->background = true;
            postBackgroundResult(error);
        }
        {
            std::lock_guard<std::mutex> guard(gBackgroundMutex);
            gBackgroundInFlight.erase(key);
        }
    }).detach();
}
void loadView(const std::wstring& search = L"") {
    const ViewKind view = gView;
    if (view == ViewKind::Activity) { renderActivityFeed(); return; }
    const std::string q = wideToUtf8(search);
    const int pageIndex = isPagedView(view) ? gCurrentPage : 0;
    const int pageSize = isPagedView(view) ? gPageSize : 50;
    const std::string favoriteGroupName = gCurrentFavoriteGroupName;
    const int favoriteGroupCount = gCurrentFavoriteGroupCount;
    const std::string accountId = gCurrentUser.str("id");
    const std::string key = makeViewCacheKey(view, q, pageIndex, pageSize, favoriteGroupName);
    const unsigned long long generation = ++gCurrentGeneration;
    gCurrentCacheKey = key;
    UiResult cached{ResultKind::Rows};
    const bool hit = !accountId.empty() && readCachedResult(accountId, key, cached);
    if (hit) {
        applyCachedViewResult(cached, true);
        setStatus(L"已從快取載入；正在背景確認最新資料……");
        startBackgroundRefresh(accountId, key, generation, [accountId, view, q, pageIndex, pageSize, favoriteGroupName, favoriteGroupCount]() {
            return fetchViewResult(view, q, pageIndex, pageSize, favoriteGroupName, favoriteGroupCount, accountId, true, false);
        });
        return;
    }
    runAsync([accountId, key, generation, view, q, pageIndex, pageSize, favoriteGroupName, favoriteGroupCount]() {
        auto result = fetchViewResult(view, q, pageIndex, pageSize, favoriteGroupName, favoriteGroupCount, accountId, true);
        result->cacheKey = key; result->generation = generation;
        saveCachedResult(accountId, *result);
        postResult(result.release());
    }, pageSize >= 100 && (view == ViewKind::FavoriteFriends || view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars));
}
DWORD jitteredRefreshDelay(DWORD baseDelay, const std::string& salt) {
    // Randomize intervals by up to 20% so clients do not poll in lockstep.
    // The seed changes on each scheduling decision and is mixed with account/view.
    const std::string seed = salt + "|" + std::to_string(GetTickCount());
    const DWORD spread = std::max<DWORD>(1, baseDelay / 5);
    return baseDelay + static_cast<DWORD>(fnv1a64(seed) % spread);
}
bool refreshDue(DWORD now, DWORD nextAt) {
    return nextAt == 0 || static_cast<LONG>(now - nextAt) >= 0;
}
void refreshVisibleViewInBackground() {
    if (!gAutoRefreshEnabled || gAwaitingTwoFactor || gCurrentUser.str("id").empty()) return;
    const DWORD now = GetTickCount();
    {
        std::lock_guard<std::mutex> backoffGuard(gRefreshBackoffMutex);
        if (gRefreshBackoffUntil && static_cast<LONG>(now - gRefreshBackoffUntil) < 0) return;
    }
    const bool friends = gView == ViewKind::Friends || gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends;
    const DWORD interval = friends ? 60000u : 300000u;
    const std::string accountId = gCurrentUser.str("id");
    // Keep the notification inbox warm even while the user is viewing another section.
    if (refreshDue(now, gNextNotificationRefreshAt)) {
        gNextNotificationRefreshAt = now + jitteredRefreshDelay(10000u, accountId + "|notifications");
        const std::string notificationKey = makeAccountViewCacheKey(accountId, ViewKind::Notifications, "", 0, 50, "");
        const unsigned long long notificationGeneration = gCurrentGeneration;
        startBackgroundRefresh(accountId, notificationKey, notificationGeneration, [accountId]() {
            return fetchViewResult(ViewKind::Notifications, "", 0, 50, "", -1, accountId, false, false);
        });
    }
    // Notifications are polled even while a foreground list/detail request is busy.
    // Other page refreshes wait until the foreground action has released the API client.
    if (gBusy.load()) return;
    // Keep a lightweight location snapshot running while signed in, even when
    // another view is selected. The local affinity meter depends on observing
    // same-room presence over time; it is not a VRChat-provided value.
    if (refreshDue(now, gNextFriendLocationsRefreshAt)) {
        gNextFriendLocationsRefreshAt = now + jitteredRefreshDelay(60000u, accountId + "|friend-locations");
        const std::string locationKey = makeAccountViewCacheKey(accountId, ViewKind::FriendLocations, "", 0, 50, "");
        const unsigned long long locationGeneration = gCurrentGeneration;
        startBackgroundRefresh(accountId, locationKey, locationGeneration, [accountId]() {
            return fetchViewResult(ViewKind::FriendLocations, "", 0, 50, "", -1, accountId, false, true);
        });
    }
    // Keep the first page of active friends warm even while another section is open.
    if (refreshDue(now, gNextOnlineFriendRefreshAt)) {
        gNextOnlineFriendRefreshAt = now + jitteredRefreshDelay(60000u, accountId + "|online-friends");
        const int onlinePageSize = gPageSize;
        const bool countOnlinePages = gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends;
        const std::string onlineKey = makeViewCacheKey(ViewKind::OnlineFriends, "", 0, onlinePageSize, "");
        const std::string webKey = makeViewCacheKey(ViewKind::WebOnlineFriends, "", 0, onlinePageSize, "");
        const unsigned long long onlineGeneration = gCurrentGeneration;
        startBackgroundRefresh(accountId, onlineKey, onlineGeneration,
            [accountId, onlinePageSize, webKey, onlineGeneration, countOnlinePages]() {
                auto online = fetchViewResult(ViewKind::OnlineFriends, "", 0, onlinePageSize, "", -1, accountId, countOnlinePages, false);
                UiResult web = *online;
                web.message = std::to_wstring(static_cast<int>(ViewKind::WebOnlineFriends));
                web.cacheKey = webKey;
                web.generation = onlineGeneration;
                web.background = true;
                bool reserveWebKey = false;
                {
                    std::lock_guard<std::mutex> backgroundGuard(gBackgroundMutex);
                    reserveWebKey = gBackgroundInFlight.insert(webKey).second;
                }
                if (reserveWebKey) {
                    saveCachedResult(accountId, web);
                    postBackgroundResult(new UiResult(web));
                    std::lock_guard<std::mutex> backgroundGuard(gBackgroundMutex);
                    gBackgroundInFlight.erase(webKey);
                }
                return online;
            });
    }
    if (!refreshDue(now, gNextAutoRefreshAt)) return;
    gNextAutoRefreshAt = now + jitteredRefreshDelay(interval, accountId + "|view|" + std::to_string(static_cast<int>(gView)));
    const ViewKind view = gView;
    const std::string q = wideToUtf8((view == ViewKind::Users || view == ViewKind::Worlds || view == ViewKind::UploadedAvatars || view == ViewKind::UploadedWorlds || view == ViewKind::PrintsStickers || view == ViewKind::FriendLocations) ? getText(gSearch) : L"");
    const int pageIndex = isPagedView(view) ? gCurrentPage : 0;
    const int pageSize = isPagedView(view) ? gPageSize : 50;
    const std::string favoriteGroupName = gCurrentFavoriteGroupName;
    const int favoriteGroupCount = gCurrentFavoriteGroupCount;
    const std::string key = makeViewCacheKey(view, q, pageIndex, pageSize, favoriteGroupName);
    const unsigned long long generation = gCurrentGeneration;
    const bool coveredByOnlineWarmup = (view == ViewKind::OnlineFriends || view == ViewKind::WebOnlineFriends) && pageIndex == 0;
    if (!coveredByOnlineWarmup) {
        startBackgroundRefresh(accountId, key, generation, [accountId, view, q, pageIndex, pageSize, favoriteGroupName, favoriteGroupCount]() {
            return fetchViewResult(view, q, pageIndex, pageSize, favoriteGroupName, favoriteGroupCount, accountId, true, false);
        });
    }
    // Favorite-folder definitions change less often than presence. Refresh all
    // three category indexes in the background every ten minutes, so their
    // cached tree nodes are already current when the user opens another category.
    if (refreshDue(now, gNextFavoriteGroupsRefreshAt)) {
        gNextFavoriteGroupsRefreshAt = now + jitteredRefreshDelay(600000u, accountId + "|favorite-groups");
        for (ViewKind favoriteView : {ViewKind::FavoriteFriends, ViewKind::FavoriteWorlds, ViewKind::FavoriteAvatars}) {
            const std::string groupKey = makeViewCacheKey(favoriteView, "", 0, pageSize, "");
            startBackgroundRefresh(accountId, groupKey, generation, [accountId, favoriteView, pageSize]() {
                return fetchViewResult(favoriteView, "", 0, pageSize, "", -1, accountId);
            });
        }
    }
}

const wchar_t* notificationSoundKeys[NS_COUNT] = {
    L"FriendRequest", L"Invite", L"InviteResponse", L"RequestInvite", L"RequestInviteResponse", L"Boop", L"Other"
};
const wchar_t* notificationSoundLabels[NS_COUNT] = {
    L"好友請求", L"收到世界邀請", L"邀請回覆", L"收到邀請請求", L"邀請請求回覆", L"Boop", L"其他通知"
};
const wchar_t* builtinSoundFiles[NS_COUNT] = {
    L"friend_request.wav", L"invite.wav", L"invite_response.wav", L"request_invite.wav",
    L"request_invite_response.wav", L"boop.wav", L"boop.wav"
};
std::wstring builtinSoundPath(int category) {
    wchar_t module[MAX_PATH]{}; GetModuleFileNameW(nullptr, module, MAX_PATH);
    std::wstring path(module); const size_t slash = path.find_last_of(L"\\/");
    if (slash != std::wstring::npos) path.resize(slash + 1); else path.clear();
    path += L"sounds\\builtin\\";
    path += builtinSoundFiles[std::max(0, std::min(category, NS_COUNT - 1))];
    return path;
}
void loadNotificationSoundSettings() {
    const std::wstring ini = settingsIniPath();
    for (int i = 0; i < NS_COUNT; ++i) {
        std::wstring modeKey = std::wstring(notificationSoundKeys[i]) + L"Mode";
        gNotificationSoundModes[i] = static_cast<int>(GetPrivateProfileIntW(L"NotificationSounds", modeKey.c_str(), 0, ini.c_str()));
        if (gNotificationSoundModes[i] < 0 || gNotificationSoundModes[i] > 2) gNotificationSoundModes[i] = 0;
        std::wstring pathKey = std::wstring(notificationSoundKeys[i]) + L"Path";
        wchar_t path[MAX_PATH]{}; GetPrivateProfileStringW(L"NotificationSounds", pathKey.c_str(), L"", path, MAX_PATH, ini.c_str());
        gNotificationSoundPaths[i] = path;
    }
}
void saveNotificationSoundSettings() {
    const std::wstring ini = settingsIniPath();
    for (int i = 0; i < NS_COUNT; ++i) {
        const std::wstring modeKey = std::wstring(notificationSoundKeys[i]) + L"Mode";
        WritePrivateProfileStringW(L"NotificationSounds", modeKey.c_str(), std::to_wstring(gNotificationSoundModes[i]).c_str(), ini.c_str());
        const std::wstring pathKey = std::wstring(notificationSoundKeys[i]) + L"Path";
        WritePrivateProfileStringW(L"NotificationSounds", pathKey.c_str(), gNotificationSoundPaths[i].c_str(), ini.c_str());
    }
}
void playMediaFile(const std::wstring& path, const wchar_t* alias) {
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
void playBirthdayReminderSound() {
    const std::wstring& path = gBirthdayReminderSoundPath;
    const DWORD attributes = path.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(path.c_str());
    const size_t dot = path.find_last_of(L'.');
    std::wstring extension = dot == std::wstring::npos ? L"" : path.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });
    if (attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY) &&
        (extension == L".wav" || extension == L".mp3"))
        playMediaFile(path, L"VRCClassicBirthdayReminder");
    else
        PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
}
std::wstring tcBuiltinSoundPath(int index) {
    static const wchar_t* files[] = {L"message_in.wav",L"message_out.wav",L"call_out.wav",L"call_in.wav",L"call_error.wav",L"message_error.wav"};
    if (index < 0 || index >= 6) return L"";
    wchar_t module[MAX_PATH]{}; const DWORD length = GetModuleFileNameW(nullptr, module, MAX_PATH);
    if (!length || length >= MAX_PATH) return L"";
    std::wstring base(module, length); const size_t slash = base.find_last_of(L"\\/");
    if (slash != std::wstring::npos) base.resize(slash);
    return base + L"\\TC\\sounds\\" + files[index];
}
void playTcSettingsSound(int index, const std::wstring& selectedPath) {
    if (index < 0 || index >= 6) return;
    playMediaFile(selectedPath.empty() ? tcBuiltinSoundPath(index) : selectedPath,
        L"VRCClassicTCSettingsPreview");
}
void playNotificationSound(int category) {
    category = std::max(0, std::min(category, NS_COUNT - 1));
    const int mode = gNotificationSoundModes[category];
    if (mode == 2) {
        const std::wstring& path = gNotificationSoundPaths[category];
        if (!path.empty()) { playMediaFile(path, L"VRCClassicNotificationAudio"); return; }
    } else if (mode == 1) {
        playMediaFile(builtinSoundPath(category), L"VRCClassicNotificationAudio"); return;
    } else {
        const wchar_t* aliases[NS_COUNT] = { L"SystemExclamation", L"SystemAsterisk", L"SystemAsterisk", L"SystemQuestion", L"SystemAsterisk", L"SystemAsterisk", L"SystemAsterisk" };
        PlaySoundW(aliases[category], nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
        return;
    }
    PlaySoundW(L"SystemAsterisk", nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
}
void addTrayNotificationIcon(HWND hwnd) {
    NOTIFYICONDATAW nid{}; nid.cbSize = sizeof(nid); nid.hWnd = hwnd; nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP; nid.uCallbackMessage = WM_APP_TRAY_CALLBACK;
    nid.hIcon = gAppIconSmall ? gAppIconSmall : LoadIconW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP_VALENTINE));
    if (!nid.hIcon) nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wcscpy_s(nid.szTip, L"VRC Classic");
    gTrayIconAdded = Shell_NotifyIconW(NIM_ADD, &nid) == TRUE;
    if (gTrayIconAdded) { nid.uVersion = NOTIFYICON_VERSION_4; Shell_NotifyIconW(NIM_SETVERSION, &nid); }
}
void showNativeNotification(const NotificationPopup& popup) {
    if (!gTrayIconAdded || !gMain) return;
    NOTIFYICONDATAW nid{}; nid.cbSize = sizeof(nid); nid.hWnd = gMain; nid.uID = 1; nid.uFlags = NIF_INFO;
    wcsncpy_s(nid.szInfoTitle, popup.title.c_str(), _TRUNCATE);
    wcsncpy_s(nid.szInfo, popup.body.c_str(), _TRUNCATE);
    if (popup.birthday && gBirthdayCakeIcon) {
        nid.dwInfoFlags = NIIF_USER | NIIF_NOSOUND;
        nid.hBalloonIcon = gBirthdayCakeIcon;
    } else {
        nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
    }
    Shell_NotifyIconW(NIM_MODIFY, &nid);
    if (popup.birthday) playBirthdayReminderSound();
    else playNotificationSound(popup.soundCategory);
}
void queueNotificationPopups(const std::vector<Json>& notifications) {
    for (const auto& item : notifications) {
        const NotificationDisplay d = describeNotification(item);
        if (gNotificationPopupQueue.size() >= 12) gNotificationPopupQueue.pop_front();
        gNotificationPopupQueue.push_back({ d.title, d.body, d.soundCategory });
    }
    if (!gNotificationPopupQueue.empty()) SetTimer(gMain, IDT_NOTIFICATION_POPUP, 1800, nullptr);
}
void refreshOneCachedPageInBackground() {
    if (!gAutoRefreshEnabled || gBusy.load() || gAwaitingTwoFactor || gCurrentUser.str("id").empty()) return;
    const DWORD now = GetTickCount();
    if (gNextCacheSweepAt && !refreshDue(now, gNextCacheSweepAt)) return;
    {
        std::lock_guard<std::mutex> guard(gRefreshBackoffMutex);
        if (gRefreshBackoffUntil && static_cast<LONG>(now - gRefreshBackoffUntil) < 0) return;
    }
    const std::string accountId = gCurrentUser.str("id");
    std::vector<std::pair<std::string, CacheTask>> tasks;
    {
        std::lock_guard<std::mutex> guard(gCacheCatalogMutex);
        for (const auto& item : gCacheCatalog) tasks.push_back(item);
    }
    if (tasks.empty()) return;
    gNextCacheSweepAt = now + jitteredRefreshDelay(20000u, accountId + "|cache-sweep");
    for (size_t attempt = 0; attempt < tasks.size(); ++attempt) {
        const size_t index = (gCacheSweepCursor + attempt) % tasks.size();
        const std::string key = tasks[index].first;
        const CacheTask task = tasks[index].second;
        if (key == gCurrentCacheKey) continue; // visible page has its own faster refresh clock
        UiResult cached{ResultKind::Rows};
        const bool hasCached = readCachedResult(accountId, key, cached);
        int groupCount = hasCached ? cached.totalRecords : -1;
        if ((task.view == ViewKind::FavoriteFriends || task.view == ViewKind::FavoriteWorlds || task.view == ViewKind::FavoriteAvatars) &&
            !task.favoriteGroupName.empty() && groupCount < 0) {
            const std::string groupsKey = makeAccountViewCacheKey(accountId, task.view, "", 0, task.pageSize, "");
            UiResult groupsCache{ResultKind::FavoriteGroups};
            if (readCachedResult(accountId, groupsKey, groupsCache)) {
                const Json::Array* groups = findResponseArray(groupsCache.json);
                if (groups) for (const auto& group : *groups) if (group.str("name") == task.favoriteGroupName) {
                    groupCount = std::max(0, _wtoi(utf8ToWide(group.str("numFavorites", "0")).c_str())); break;
                }
            }
        }
        gCacheSweepCursor = (index + 1) % tasks.size();
        startBackgroundRefresh(accountId, key, gCurrentGeneration,
            [accountId, task, groupCount]() {
                if (task.detail) return fetchDetailResult(utf8ToWide(task.detailId), task.view);
                return fetchViewResult(task.view, task.query, task.pageIndex, task.pageSize,
                    task.favoriteGroupName, groupCount, accountId, false, false);
            });
        break; // one catalog page per sweep interval keeps API traffic bounded
    }
}
void updateLoggedInUi() {
    const bool logged = !gCurrentUser.str("id").empty();
    const bool showLogin = !logged && !gAwaitingTwoFactor;
    ShowWindow(gUser, showLogin ? SW_SHOW : SW_HIDE);
    ShowWindow(gPass, showLogin ? SW_SHOW : SW_HIDE);
    ShowWindow(gLogin, showLogin ? SW_SHOW : SW_HIDE);
    ShowWindow(gRememberAccount, showLogin ? SW_SHOW : SW_HIDE);
    ShowWindow(gRememberPassword, showLogin ? SW_SHOW : SW_HIDE);
    ShowWindow(gAccount, logged ? SW_SHOW : SW_HIDE);
    if (gSignalIndicator) ShowWindow(gSignalIndicator, logged ? SW_SHOW : SW_HIDE);
    ShowWindow(gOtpLabel, gAwaitingTwoFactor ? SW_SHOW : SW_HIDE);
    ShowWindow(gOtpCode, gAwaitingTwoFactor ? SW_SHOW : SW_HIDE);
    ShowWindow(gOtpVerify, gAwaitingTwoFactor ? SW_SHOW : SW_HIDE);
    ShowWindow(gOtpCancel, gAwaitingTwoFactor ? SW_SHOW : SW_HIDE);
    if (logged) SetWindowTextW(gAccount, (uiText(L"已登入：") + jsonText(gCurrentUser, "displayName") + L"  |  " + utf8ToWide(gCurrentUser.str("username"))).c_str());
    else SetWindowTextW(gAccount, uiText(L"未登入").c_str());
}

void setTwoFactorUi(bool show, bool email) {
    gAwaitingTwoFactor = show;
    gEmailOtp = email;
    if (show) {
        SetWindowTextW(gOtpLabel, uiText(email ? L"Email 驗證碼：" : L"Authenticator 驗證碼：").c_str());
        SetWindowTextW(gOtpCode, L"");
    }
    updateLoggedInUi();
    if (show) {
        setStatus(email
            ? L"VRChat 已寄出 Email 驗證碼。請在上方輸入郵件中的驗證碼，再按「驗證」。"
            : L"請開啟 Authenticator，輸入目前的一次性驗證碼，再按「驗證」。");
        SetFocus(gOtpCode);
    }
}

void cancelTwoFactor() {
    gApi.clearCookies();
    wipeSecret(gPendingLoginPassword); gPendingLoginUser.clear();
    SetWindowTextW(gOtpCode, L"");
    setTwoFactorUi(false, false);
    setStatus(L"已取消雙重驗證。請重新登入。 ");
}

void submitTwoFactor() {
    if (!gAwaitingTwoFactor || gBusy.load()) return;
    std::wstring code = getText(gOtpCode);
    code.erase(std::remove_if(code.begin(), code.end(), [](wchar_t c) { return iswspace(c) != 0; }), code.end());
    if (code.empty()) {
        { const std::wstring message = uiText(L"請先輸入郵件或 Authenticator 中的驗證碼。"); MessageBoxW(gMain, message.c_str(), kAppName, MB_OK | MB_ICONINFORMATION); }
        SetFocus(gOtpCode);
        return;
    }
    const bool email = gEmailOtp;
    EnableWindow(gOtpCode, FALSE);
    EnableWindow(gOtpVerify, FALSE);
    EnableWindow(gOtpCancel, FALSE);
    runAsync([email, code]() {
        gApi.verify2fa(email, code);
        Json user = gApi.get(L"auth/user");
        if (user.has("requiresTwoFactorAuth")) {
            throw std::runtime_error("VRChat 尚未確認雙重驗證。請檢查驗證碼是否正確，並重新輸入最新的驗證碼。");
        }
        auto* r = new UiResult{ResultKind::Login};
        r->json = std::move(user);
        postResult(r);
    });
}

void doLogin() {
    std::wstring username = getText(gUser), password = getText(gPass);
    if (username.empty() || password.empty()) { MessageBoxW(gMain, uiText(L"請輸入 VRChat 使用者名稱及密碼。").c_str(), kAppName, MB_ICONINFORMATION); return; }
    gApi.clearCookies();
    wipeSecret(gPendingLoginUser); wipeSecret(gPendingLoginPassword);
    gPendingLoginUser = username; gPendingLoginPassword = password;
    runAsync([username, password]() mutable {
        try {
            Json user = gApi.login(username, password);
            const Json* need = user.get("requiresTwoFactorAuth");
            if (need) {
                bool email = false;
                if (auto arr = need->array()) for (const auto& item : *arr) if (auto p = std::get_if<std::string>(&item.value); p && *p == "emailOtp") email = true;
                auto* r = new UiResult{ResultKind::NeedTwoFactor};
                r->emailOtp = email;
                wipeSecret(password);
                postResult(r);
                return;
            }
            auto* r = new UiResult{ResultKind::Login}; r->json = std::move(user);
            wipeSecret(password);
            postResult(r);
        } catch (...) {
            wipeSecret(password);
            throw;
        }
    });
    wipeSecret(password);
}
std::unique_ptr<UiResult> fetchDetailResult(const std::wstring& id, ViewKind view) {
    const bool isAvatar = view == ViewKind::FavoriteAvatars || view == ViewKind::UploadedAvatars;
    const bool isUser = view == ViewKind::Friends || view == ViewKind::OnlineFriends ||
        view == ViewKind::WebOnlineFriends || view == ViewKind::FavoriteFriends || view == ViewKind::Users ||
        view == ViewKind::FriendLocations;
    Json details = gApi.get((isUser ? L"users/" : (isAvatar ? L"avatars/" : L"worlds/")) + id);
    if (isUser) {
        const std::string avatarId = details.str("currentAvatar");
        if (!avatarId.empty()) { try { Json avatar = gApi.get(L"avatars/" + utf8ToWide(avatarId)); if (auto* o = std::get_if<Json::Object>(&details.value)) (*o)["currentAvatarDetails"] = std::move(avatar); } catch (...) {} }
        std::string worldId = details.str("worldId");
        std::string loc = details.str("location");
        if (worldId.empty() && loc.rfind("wrld_", 0) == 0) {
            const size_t colon = loc.find(':'); worldId = loc.substr(0, colon);
        }
        if (!worldId.empty() && worldId.rfind("wrld_", 0) == 0) {
            try { Json world = gApi.get(L"worlds/" + utf8ToWide(worldId)); if (auto* o = std::get_if<Json::Object>(&details.value)) (*o)["currentWorld"] = std::move(world); } catch (...) {}
        }
        if (loc.rfind("wrld_", 0) == 0 && loc.find(':') != std::string::npos) {
            try {
                Json instance = gApi.get(L"instances/" + utf8ToWide(loc));
                std::string ownerId = instance.str("ownerId");
                if (ownerId.empty()) ownerId = instance.str("creatorId");
                Json owner;
                try {
                    if (ownerId.rfind("usr_", 0) == 0) owner = gApi.get(L"users/" + utf8ToWide(ownerId));
                    else if (ownerId.rfind("grp_", 0) == 0) owner = gApi.get(L"groups/" + utf8ToWide(ownerId));
                } catch (...) { /* owner may be private, deleted, or inaccessible */ }
                if (auto* o = std::get_if<Json::Object>(&details.value)) {
                    (*o)["currentInstance"] = std::move(instance);
                    if (!owner.isNull()) (*o)["currentInstanceOwner"] = std::move(owner);
                }
            } catch (...) { /* current world/profile remain useful if instance lookup is unavailable */ }
        }
        try {
            Json profile = gApi.get(L"profile/" + id);
            if (auto* o = std::get_if<Json::Object>(&details.value)) (*o)["profile"] = std::move(profile);
        } catch (...) { /* user endpoint remains useful if the profile is unavailable */ }
        try {
            Json relation = gApi.get(L"user/" + id + L"/friendStatus");
            if (auto* o = std::get_if<Json::Object>(&details.value)) (*o)["friendStatus"] = std::move(relation);
        } catch (...) { /* friendship relation is supplemental */ }
    }
    auto result = std::make_unique<UiResult>(UiResult{ResultKind::Detail});
    result->json = std::move(details);
    result->message = isUser ? L"USER" : (isAvatar ? L"AVATAR" : L"WORLD");
    return result;
}
std::wstring normalizeEditLineEndings(const std::wstring& text);

struct InboxDetailAction {
    int actionCode = 0;
    std::string responseType;
    std::string responseData;
    std::wstring label;
};
struct NotificationDetailWindowPayload {
    std::wstring content;
    Json notification;
    bool hasNotification = false;
    bool compactWindow = false;
    std::vector<InboxDetailAction> actions;
};
constexpr int IDC_INBOX_ACTION_BASE = 8800;
void addInboxAction(NotificationDetailWindowPayload& payload, int action, const std::wstring& label,
    const std::string& responseType = std::string(), const std::string& responseData = std::string()) {
    payload.actions.push_back({action, responseType, responseData, label});
}
void applyOneControlTheme(HWND child, bool enable);
void applyPopupMenuTheme(HMENU menu);
void installThemeCbtHook();
void uninstallThemeCbtHook();

LRESULT CALLBACK NotificationDetailWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return TRUE;
    }
    case WM_CREATE: {
        auto* payload = reinterpret_cast<NotificationDetailWindowPayload*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        const std::wstring normalizedPayload = payload ? normalizeEditLineEndings(payload->content) : std::wstring();
        HWND edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", normalizedPayload.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL,
            10, 10, 720, 430, hwnd, reinterpret_cast<HMENU>(1), GetModuleHandleW(nullptr), nullptr);
        if (edit && gFont) SendMessageW(edit, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
        if (payload && payload->hasNotification) {
            for (size_t i = 0; i < payload->actions.size(); ++i) {
                const int columns = payload->compactWindow ? 2 : 6;
                const int buttonWidth = payload->compactWindow ? 150 : 116;
                const int x = 10 + static_cast<int>(i % columns) * (buttonWidth + 4);
                const int y = 0;
                HWND button = CreateWindowW(L"BUTTON", payload->actions[i].label.c_str(),
                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, x, y, buttonWidth, 26, hwnd,
                    reinterpret_cast<HMENU>(IDC_INBOX_ACTION_BASE + static_cast<int>(i)), GetModuleHandleW(nullptr), nullptr);
                if (button && gFont) SendMessageW(button, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            }
        }
        return 0;
    }
    case WM_SIZE: {
        auto* payload = reinterpret_cast<NotificationDetailWindowPayload*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        const int width = std::max(100, static_cast<int>(LOWORD(lp)) - 20);
        const int columns = payload && payload->compactWindow ? 2 : 6;
        const int actionRows = payload && payload->hasNotification
            ? static_cast<int>((payload->actions.size() + static_cast<size_t>(columns - 1)) / static_cast<size_t>(columns)) : 0;
        const int actionHeight = actionRows ? actionRows * 32 + 8 : 0;
        HWND edit = GetDlgItem(hwnd, 1);
        if (edit) MoveWindow(edit, 10, 10, width, std::max(80, static_cast<int>(HIWORD(lp)) - 20 - actionHeight), TRUE);
        if (payload && payload->hasNotification) {
            for (size_t i = 0; i < payload->actions.size(); ++i) {
                HWND button = GetDlgItem(hwnd, IDC_INBOX_ACTION_BASE + static_cast<int>(i));
                if (!button) continue;
                const int columns = payload->compactWindow ? 2 : 6;
                const int buttonWidth = payload->compactWindow ? 150 : 116;
                const int x = 10 + static_cast<int>(i % columns) * (buttonWidth + 4);
                const int y = static_cast<int>(HIWORD(lp)) - actionHeight + 4 + static_cast<int>(i / columns) * 32;
                MoveWindow(button, x, y, std::min(buttonWidth, std::max(72, width - x)), 26, TRUE);
            }
        }
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        if (id >= IDC_INBOX_ACTION_BASE) {
            auto* payload = reinterpret_cast<NotificationDetailWindowPayload*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            const size_t index = static_cast<size_t>(id - IDC_INBOX_ACTION_BASE);
            if (!payload || !payload->hasNotification || index >= payload->actions.size()) return 0;
            const InboxDetailAction action = payload->actions[index];
            if (action.actionCode == 0 && action.responseType == "open_sender") {
                const std::string senderId = payload->notification.str("senderUserId");
                if (!senderId.empty()) {
                    Json user; user.value = Json::Object{{"id", jsonString(senderId)}};
                    showDetail(user, ViewKind::Friends);
                }
            } else if (action.actionCode == 0 && action.responseType == "open_world") {
                const Json details = notificationDetails(payload->notification);
                std::string worldId = details.str("worldId");
                std::string instanceId = details.str("instanceId");
                const std::string location = details.str("location");
                if (worldId.empty() && location.rfind("wrld_", 0) == 0) worldId = location.substr(0, location.find(':'));
                if (instanceId.empty() && location.find(':') != std::string::npos) instanceId = location.substr(location.find(':') + 1);
                if (!worldId.empty() && !instanceId.empty()) openInstanceInfoCard(worldId + ":" + instanceId);
                else if (!worldId.empty()) { Json world; world.value = Json::Object{{"id", jsonString(worldId)}}; showDetail(world, ViewKind::Worlds); }
            } else {
                startNotificationAction(action.actionCode, payload->notification, action.responseType, action.responseData, -1, hwnd);
            }
            return 0;
        }
        break;
    }
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_NCDESTROY: {
        auto* payload = reinterpret_cast<NotificationDetailWindowPayload*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0); delete payload;
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
void openNotificationDetailWindow(const std::wstring& title, const std::wstring& content) {
    static bool registered = false;
    const wchar_t* className = L"VRCClassicNotificationDetailWindow";
    if (!registered) {
        WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc); wc.lpfnWndProc = NotificationDetailWndProc;
        wc.hInstance = GetModuleHandleW(nullptr); wc.hCursor = LoadCursorW(nullptr, IDC_IBEAM);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1); wc.lpszClassName = className;
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            MessageBoxW(gMain, content.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION); return;
        }
        registered = true;
    }
    auto* payload = new (std::nothrow) NotificationDetailWindowPayload();
    if (!payload) { MessageBoxW(gMain, content.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION); return; }
    payload->content = content;
    HWND window = CreateWindowExW(WS_EX_APPWINDOW, className, title.c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 760, 560, gMain, nullptr, GetModuleHandleW(nullptr), payload);
    if (!window) { delete payload; MessageBoxW(gMain, content.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION); return; }
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window, SW_SHOW); UpdateWindow(window);
}
void openInboxDetailWindow(const std::wstring& title, const std::wstring& content, const Json& item) {
    static bool registered = false;
    const wchar_t* className = L"VRCClassicNotificationDetailWindow";
    if (!registered) {
        WNDCLASSEXW wc{}; wc.cbSize = sizeof(wc); wc.lpfnWndProc = NotificationDetailWndProc;
        wc.hInstance = GetModuleHandleW(nullptr); wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1); wc.lpszClassName = className;
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            MessageBoxW(gMain, content.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION); return;
        }
        registered = true;
    }
    auto* payload = new (std::nothrow) NotificationDetailWindowPayload();
    if (!payload) return;
    payload->content = content; payload->notification = item; payload->hasNotification = true; payload->compactWindow = true;
    const std::string type = lowerAscii(item.str("type"));
    const bool v2 = item.has("createdAt") || item.has("version") || item.str("apiVersion") == "2";
    const Json details = notificationDetails(item);
    if (!item.str("senderUserId").empty()) addInboxAction(*payload, 0, L"寄件者資料", "open_sender");
    if (details.str("worldId").rfind("wrld_", 0) == 0 || details.str("location").rfind("wrld_", 0) == 0)
        addInboxAction(*payload, 0, L"查看世界／房間", "open_world");
    if (v2) {
        const Json* responseList = details.get("responses");
        if (!responseList) responseList = item.get("responses");
        if (responseList && responseList->array()) {
            for (const Json& response : *responseList->array()) {
                const std::string responseType = response.str("responseType", response.str("type"));
                if (responseType.empty()) continue;
                std::wstring label = jsonText(response, "label", jsonText(response, "name", utf8ToWide(responseType)));
                const Json* responseData = response.get("responseData");
                addInboxAction(*payload, IDM_NOTIFICATION_RESPONSE, label, responseType,
                    responseData ? serializeJson(*responseData) : std::string());
                if (payload->actions.size() >= 6) break;
            }
        }
    } else if (type == "friendrequest" || type == "friend-request") {
        addInboxAction(*payload, IDM_NOTIFICATION_ACCEPT, uiText(L"接受好友請求").c_str());
        addInboxAction(*payload, IDM_NOTIFICATION_REJECT, L"拒絕請求");
    } else if (type == "invite") {
        addInboxAction(*payload, IDM_NOTIFICATION_JOIN, L"加入此世界");
    } else if (type == "requestinvite" || type == "request-invite") {
        addInboxAction(*payload, IDM_NOTIFICATION_SEND_INVITE, L"發送邀請");
    }
    if (item.str("seen") != "true") addInboxAction(*payload, IDM_NOTIFICATION_SEE, uiText(L"標記為已讀").c_str());
    addInboxAction(*payload, IDM_NOTIFICATION_HIDE, uiText(L"隱藏通知").c_str());
    HWND window = CreateWindowExW(WS_EX_APPWINDOW, className, title.c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 340, 350, gMain, nullptr, GetModuleHandleW(nullptr), payload);
    if (!window) { delete payload; MessageBoxW(gMain, content.c_str(), title.c_str(), MB_OK | MB_ICONINFORMATION); return; }
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window, SW_SHOW); UpdateWindow(window);
}

LRESULT CALLBACK ProfileWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK ProfilePreviewWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

enum class ProfileImageKind { ProfilePicture, Banner, CurrentAvatar, WorldThumbnail, GroupThumbnail };

struct ProfileField {
    std::wstring label;
    std::wstring value;
    bool section = false;
    bool hyperlink = false;
    bool avatarLink = false;
    bool expandable = false;
    bool worldLocation = false;
    int linkType = 0; // 1=URL, 2=world card, 3=group card
    std::string linkId;
    std::string imageUrl;
    std::wstring linkUrl;
};

enum class ProfileEntityKind { User, World, Group, Instance };

struct ProfileWindowState {
    HWND window = nullptr;
    ProfileEntityKind entityKind = ProfileEntityKind::User;
    std::string entityId;
    bool entityLoading = false;
    Json entityData;
    Json currentWorldData;
    Json currentInstanceData;
    std::string currentWorldId;
    std::string worldThumbnailUrl;
    std::unique_ptr<Gdiplus::Bitmap> worldThumbnail;
    bool worldImagePending = false;
    bool worldImageFailed = false;
    std::map<std::string, std::unique_ptr<Gdiplus::Bitmap>> groupThumbnails;
    std::set<std::string> groupImagePending;
    std::set<std::string> groupImageFailed;
    std::wstring worldThumbnailStatus;
    std::wstring bannerUrlWide;
    std::vector<std::pair<RECT, size_t>> fieldLinkRects;
    size_t groupsRowsAdded = 0;
    HWND tabControl = nullptr;
    HWND mutualList = nullptr;
    HWND mutualRefresh = nullptr;
    std::wstring title;
    std::string accountId;
    std::string userId;
    std::string profileUrl;
    std::string bannerUrl;
    std::string currentAvatarUrl;
    std::wstring discordUrl;
    Json sourceUser;
    // Decoded images are owned by the profile window state and shared by
    // its paint, preview, context-menu, and click handlers.
    std::unique_ptr<Gdiplus::Bitmap> profilePicture;
    std::unique_ptr<Gdiplus::Bitmap> banner;
    std::unique_ptr<Gdiplus::Bitmap> currentAvatar;
    std::wstring profileStatus = L"正在下載圖片…";
    std::wstring bannerStatus = L"正在下載圖片…";
    std::wstring currentAvatarStatus = L"正在下載圖片…";
    Json currentAvatarDetails;
    Json representedGroup;
    std::vector<Json> joinedGroups;
    std::vector<Json> mutualFriends;
    std::vector<ProfileField> fields;
    std::vector<int> fieldHeights;
    std::vector<RECT> pendingImageRedrawRects;
    int contentHeight = 0;
    int scrollY = 0;
    int activeTab = 0;
    unsigned loadingFrame = 0;
    bool layoutDirty = true;
    bool openPreviewWhenLoaded = false;
    bool mutualLoading = false;
    bool mutualLoaded = false;
    bool representedLoading = false;
    bool groupsExpanded = false;
    bool groupsLoading = false;
    bool groupsLoaded = false;
    std::wstring mutualError;
    std::wstring groupsError;
    std::wstring representedFieldValue;
    size_t representedFieldIndex = static_cast<size_t>(-1);
    size_t groupsFieldIndex = static_cast<size_t>(-1);
    RECT bannerRect{};
    RECT statusStripRect{};
    RECT profileRect{};
    RECT objectIconRect{};
    RECT avatarDetailRowRect{};
    RECT discordLinkRect{};
    RECT groupsToggleRect{};
    RECT worldThumbnailRect{};
    RECT worldNameRect{};
};

struct ProfilePreviewPayload {
    std::shared_ptr<ProfileWindowState> state;
    ProfileImageKind kind = ProfileImageKind::ProfilePicture;
};

std::vector<std::shared_ptr<ProfileWindowState>> gPendingResourcePreviews;

struct ProfileImageReady {
    std::weak_ptr<ProfileWindowState> target;
    ProfileImageKind kind = ProfileImageKind::ProfilePicture;
    std::string entityId;
    std::vector<unsigned char> bytes;
    std::wstring error;
};

Gdiplus::Bitmap* profileBitmap(ProfileWindowState& state, ProfileImageKind kind) {
    switch (kind) {
    case ProfileImageKind::ProfilePicture:
        return state.profilePicture ? state.profilePicture.get() : state.currentAvatar.get();
    case ProfileImageKind::Banner: return state.banner.get();
    case ProfileImageKind::CurrentAvatar: return state.currentAvatar.get();
    case ProfileImageKind::WorldThumbnail: return state.worldThumbnail.get();
    case ProfileImageKind::GroupThumbnail: return nullptr;
    }
    return nullptr;
}

const std::wstring& profileImageStatus(const ProfileWindowState& state, ProfileImageKind kind) {
    switch (kind) {
    case ProfileImageKind::ProfilePicture: return state.profileStatus;
    case ProfileImageKind::Banner: return state.bannerStatus;
    case ProfileImageKind::CurrentAvatar: return state.currentAvatarStatus;
    case ProfileImageKind::WorldThumbnail: return state.worldThumbnailStatus;
    case ProfileImageKind::GroupThumbnail: return state.profileStatus;
    }
    return state.profileStatus;
}

std::wstring imageCacheDirectory() {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    std::wstring root = (n > 0 && n < MAX_PATH) ? appData : L".";
    root += L"\\VRCClassic";
    CreateDirectoryW(root.c_str(), nullptr);
    root += L"\\ImageCache";
    CreateDirectoryW(root.c_str(), nullptr);
    return root;
}
std::wstring imageCachePathForUrl(const std::string& url) {
    wchar_t filename[40]{};
    swprintf_s(filename, L"%016llx.bin", static_cast<unsigned long long>(fnv1a64(url)));
    return imageCacheDirectory() + L"\\" + filename;
}
struct ImageCacheEntry {
    std::wstring path;
    unsigned long long size = 0;
    FILETIME lastUse{};
};
void trimImageCacheUnlocked() {
    const unsigned long long limit = gImageCacheMaxBytes.load();
    if (limit == 0) return;
    const std::wstring directory = imageCacheDirectory();
    WIN32_FIND_DATAW fd{};
    HANDLE find = FindFirstFileW((directory + L"\\*.bin").c_str(), &fd);
    if (find == INVALID_HANDLE_VALUE) return;
    std::vector<ImageCacheEntry> files;
    unsigned long long total = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        ImageCacheEntry entry;
        entry.path = directory + L"\\" + fd.cFileName;
        entry.size = (static_cast<unsigned long long>(fd.nFileSizeHigh) << 32) | fd.nFileSizeLow;
        entry.lastUse = (fd.ftLastAccessTime.dwLowDateTime || fd.ftLastAccessTime.dwHighDateTime)
            ? fd.ftLastAccessTime : fd.ftLastWriteTime;
        total += entry.size;
        files.push_back(std::move(entry));
    } while (FindNextFileW(find, &fd));
    FindClose(find);
    std::stable_sort(files.begin(), files.end(), [](const ImageCacheEntry& a, const ImageCacheEntry& b) {
        return CompareFileTime(&a.lastUse, &b.lastUse) < 0;
    });
    for (const ImageCacheEntry& entry : files) {
        if (total <= limit) break;
        if (DeleteFileW(entry.path.c_str())) total = entry.size > total ? 0 : total - entry.size;
    }
}
void trimImageCache() {
    std::lock_guard<std::mutex> guard(gImageCacheMutex);
    trimImageCacheUnlocked();
}
bool readImageCache(const std::string& url, std::vector<unsigned char>& bytes) {
    if (!gImageCacheEnabled.load() || url.empty()) return false;
    std::lock_guard<std::mutex> guard(gImageCacheMutex);
    const std::wstring path = imageCachePathForUrl(url);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ | FILE_WRITE_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart <= 0 || size.QuadPart > 16ll * 1024ll * 1024ll) {
        CloseHandle(file); DeleteFileW(path.c_str()); return false;
    }
    bytes.resize(static_cast<size_t>(size.QuadPart));
    size_t offset = 0;
    bool ok = true;
    while (offset < bytes.size()) {
        DWORD read = 0;
        const DWORD wanted = static_cast<DWORD>((std::min)(bytes.size() - offset, static_cast<size_t>(1024u * 1024u)));
        if (!ReadFile(file, bytes.data() + offset, wanted, &read, nullptr) || read == 0) { ok = false; break; }
        offset += read;
    }
    FILETIME now{}; GetSystemTimeAsFileTime(&now);
    SetFileTime(file, nullptr, &now, nullptr);
    CloseHandle(file);
    if (!ok || bytes.empty()) { bytes.clear(); DeleteFileW(path.c_str()); return false; }
    return true;
}
void writeImageCache(const std::string& url, const std::vector<unsigned char>& bytes) {
    if (!gImageCacheEnabled.load() || url.empty() || bytes.empty() || bytes.size() > 16u * 1024u * 1024u) return;
    std::lock_guard<std::mutex> guard(gImageCacheMutex);
    const std::wstring path = imageCachePathForUrl(url);
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE | FILE_WRITE_ATTRIBUTES,
        FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    size_t offset = 0;
    bool ok = true;
    while (offset < bytes.size()) {
        DWORD written = 0;
        const DWORD wanted = static_cast<DWORD>((std::min)(bytes.size() - offset, static_cast<size_t>(1024u * 1024u)));
        if (!WriteFile(file, bytes.data() + offset, wanted, &written, nullptr) || written == 0) { ok = false; break; }
        offset += written;
    }
    FILETIME now{}; GetSystemTimeAsFileTime(&now);
    SetFileTime(file, nullptr, &now, nullptr);
    CloseHandle(file);
    if (!ok) DeleteFileW(path.c_str());
    trimImageCacheUnlocked();
}

bool downloadProfileImage(const std::string& url, std::vector<unsigned char>& bytes, std::wstring& error) {
    if (url.empty()) { error = L"沒有圖片網址"; return false; }
    if (readImageCache(url, bytes)) return true;
    const std::wstring wideUrl = utf8ToWide(url);
    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = static_cast<DWORD>(-1);
    parts.dwHostNameLength = static_cast<DWORD>(-1);
    parts.dwUrlPathLength = static_cast<DWORD>(-1);
    parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wideUrl.c_str(), 0, 0, &parts) || !parts.lpszHostName || !parts.dwHostNameLength) {
        error = L"圖片網址格式不正確"; return false;
    }
    const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::wstring path = parts.dwUrlPathLength ? std::wstring(parts.lpszUrlPath, parts.dwUrlPathLength) : L"/";
    if (parts.dwExtraInfoLength && parts.lpszExtraInfo) {
        std::wstring extra(parts.lpszExtraInfo, parts.dwExtraInfoLength);
        const size_t fragment = extra.find(L'#');
        if (fragment != std::wstring::npos) extra.resize(fragment);
        path += extra;
    }
    const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
    if (!secure && parts.nScheme != INTERNET_SCHEME_HTTP) { error = L"不支援的圖片網址協定"; return false; }

    DWORD sessionError = ERROR_SUCCESS;
    HINTERNET session = openConfiguredHttpSession(L"VRCClassic/0.5.37", sessionError);
    if (!session) { error = L"無法建立圖片連線（WinHTTP " + std::to_wstring(sessionError) + L"）"; return false; }
    WinHttpSetTimeouts(session, 12000, 12000, 12000, 12000);
    HINTERNET connect = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
    if (!connect) { WinHttpCloseHandle(session); error = L"無法連接圖片伺服器"; return false; }
    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    if (!request) {
        WinHttpCloseHandle(connect); WinHttpCloseHandle(session);
        error = L"無法建立圖片要求"; return false;
    }
    const wchar_t headers[] = L"Accept: image/avif,image/webp,image/apng,image/*,*/*;q=0.8\r\n";
    bool ok = WinHttpAddRequestHeaders(request, headers, static_cast<DWORD>(-1), WINHTTP_ADDREQ_FLAG_ADD) != FALSE;
    DWORD statusCode = 0, requestError = ERROR_SUCCESS;
    if (ok) ok = sendHttpRequestWithProxyAuth(request, nullptr, 0, statusCode, requestError);
    if (!ok || statusCode < 200 || statusCode >= 300) {
        if (ok) error = L"圖片伺服器回應 HTTP " + std::to_wstring(statusCode);
        else error = L"圖片下載失敗（WinHTTP " + std::to_wstring(requestError ? requestError : GetLastError()) + L"）";
    } else {
        constexpr size_t kMaxImageBytes = 16u * 1024u * 1024u;
        for (;;) {
            DWORD available = 0;
            if (!WinHttpQueryDataAvailable(request, &available)) { error = L"讀取圖片資料失敗"; bytes.clear(); break; }
            if (!available) break;
            if (bytes.size() + static_cast<size_t>(available) > kMaxImageBytes) {
                error = L"圖片檔案過大（上限 16 MB）"; bytes.clear(); break;
            }
            std::vector<unsigned char> chunk(available);
            DWORD received = 0;
            if (!WinHttpReadData(request, chunk.data(), available, &received)) {
                error = L"下載圖片內容時發生錯誤"; bytes.clear(); break;
            }
            chunk.resize(received);
            bytes.insert(bytes.end(), chunk.begin(), chunk.end());
            if (!received) break;
        }
        if (bytes.empty() && error.empty()) error = L"圖片伺服器沒有傳回資料";
    }
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    if (!bytes.empty() && error.empty()) writeImageCache(url, bytes);
    return !bytes.empty() && error.empty();
}


struct ResourceImageReady {
    std::string url;
    bool square = false;
    std::vector<unsigned char> bytes;
    std::wstring error;
};

bool isHttpImageUrl(const std::string& url) {
    return url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0;
}

std::string resourceStringField(const Json* object, const char* key) {
    if (!object || !key) return {};
    const Json* value = object->get(key);
    if (!value) return {};
    if (const auto* text = std::get_if<std::string>(&value->value)) return *text;
    return {};
}

bool resourcePreviewEnabled(ViewKind view) {
    if (view == ViewKind::PrintsStickers) return gShowPrintStickerPreviews;
    return gShowResourcePreviews &&
        (view == ViewKind::FavoriteWorlds || view == ViewKind::FavoriteAvatars ||
         view == ViewKind::UploadedWorlds || view == ViewKind::UploadedAvatars);
}

struct FriendBannerReady { std::string userId; std::string url; bool requestSucceeded = false; };

bool friendPreviewEnabled(ViewKind view) {
    return gShowFriendImages && (view == ViewKind::Friends || view == ViewKind::OnlineFriends ||
        view == ViewKind::WebOnlineFriends || view == ViewKind::FavoriteFriends || view == ViewKind::FriendLocations);
}

std::string friendImageUrl(ViewKind view, const Json& item) {
    if (!friendPreviewEnabled(view)) return {};
    const Json* profile = item.get("profile");
    const Json* currentAvatar = item.get("currentAvatar");
    const std::string userId = item.str("id");
    if (!userId.empty()) {
        std::lock_guard<std::mutex> guard(gFriendBannerQueueMutex);
        auto cached = gFriendBannerUrlCache.find(userId);
        if (cached != gFriendBannerUrlCache.end() && isHttpImageUrl(cached->second)) return cached->second;
    }
    if (profile) {
        std::string banner = profile->str("bannerUrl", profile->str("bannerCustomUrl"));
        if (isHttpImageUrl(banner)) return banner;
    }
    const char* fields[] = {"userIcon", "profilePicOverride", "profilePictureUrl", "currentAvatarThumbnailImageUrl", "currentAvatarImageUrl"};
    for (const char* key : fields) {
        std::string value = item.str(key);
        if (value.empty() && profile) value = profile->str(key);
        if (value.empty() && currentAvatar) value = currentAvatar->str(key);
        if (isHttpImageUrl(value)) return value;
    }
    if (profile) {
        std::string value = profile->str("userIcon", profile->str("profilePicOverride"));
        if (isHttpImageUrl(value)) return value;
    }
    return {};
}

void friendBannerDownloadWorker() {
    for (;;) {
        std::string userId;
        {
            std::lock_guard<std::mutex> guard(gFriendBannerQueueMutex);
            if (gFriendBannerQueue.empty()) { if (gFriendBannerWorkerCount) --gFriendBannerWorkerCount; return; }
            userId = std::move(gFriendBannerQueue.front()); gFriendBannerQueue.pop_front();
        }
        std::string bannerUrl;
        bool requestSucceeded = false;
        try {
            Json profile = gApi.get(L"profile/" + utf8ToWide(userId));
            requestSucceeded = true;
            bannerUrl = profile.str("bannerUrl", profile.str("bannerCustomUrl"));
            if (bannerUrl.empty()) {
                const Json* nested = profile.get("profile");
                if (nested) bannerUrl = nested->str("bannerUrl", nested->str("bannerCustomUrl"));
            }
            if (!isHttpImageUrl(bannerUrl)) bannerUrl.clear();
        } catch (...) { /* a missing or private profile banner is not fatal */ }
        std::unique_ptr<FriendBannerReady> ready(new (std::nothrow) FriendBannerReady());
        if (ready) {
            ready->userId = userId; ready->url = bannerUrl; ready->requestSucceeded = requestSucceeded;
            HWND mainWindow = gMain;
            if (mainWindow && IsWindow(mainWindow) && PostMessageW(mainWindow, WM_APP_FRIEND_BANNER_READY, 0,
                reinterpret_cast<LPARAM>(ready.get()))) ready.release();
        }
    }
}

void beginFriendBannerFetch(const std::string& userId) {
    if (userId.empty()) return;
    bool startWorker = false;
    {
        std::lock_guard<std::mutex> guard(gFriendBannerQueueMutex);
        if (gFriendBannerUrlCache.find(userId) != gFriendBannerUrlCache.end() || !gFriendBannerPending.insert(userId).second) return;
        gFriendBannerQueue.push_back(userId);
        if (gFriendBannerWorkerCount < 2) { ++gFriendBannerWorkerCount; startWorker = true; }
    }
    if (startWorker) {
        try { std::thread(friendBannerDownloadWorker).detach(); }
        catch (...) { friendBannerDownloadWorker(); }
    }
}

std::string resourceImageUrl(ViewKind view, const Json& item) {
    std::vector<std::string> candidates;
    auto add = [&](const Json* obj, const char* key) {
        const std::string value = resourceStringField(obj, key);
        if (!value.empty()) candidates.push_back(value);
    };
    if (view == ViewKind::PrintsStickers) {
        add(&item, "imageUrl");
        add(&item, "thumbnailImageUrl");
        add(&item, "thumbnailUrl");
        add(&item, "image");
        add(&item, "url");
        const Json* files = item.get("files");
        add(files, "image");
        add(files, "thumbnail");
        add(files, "imageUrl");
        add(files, "thumbnailImageUrl");
        const Json* sticker = item.get("sticker");
        add(sticker, "imageUrl");
        add(sticker, "thumbnailImageUrl");
    } else {
        add(&item, "thumbnailImageUrl");
        add(&item, "imageUrl");
        add(&item, "previewImageUrl");
        add(&item, "assetUrl");
        const Json* nested = item.get("world");
        if (!nested) nested = item.get("avatar");
        add(nested, "thumbnailImageUrl");
        add(nested, "imageUrl");
    }
    for (const auto& value : candidates) if (isHttpImageUrl(value)) return value;
    return {};
}

void ensureCompactListImageList() {
    if (gCompactListImageList) return;
    gCompactListImageList = ImageList_Create(16, 16, ILC_COLOR32 | ILC_MASK, 1, 1);
    if (!gCompactListImageList) return;
    HDC reference = GetDC(gMain ? gMain : nullptr);
    HBITMAP bitmap = reference ? CreateCompatibleBitmap(reference, 16, 16) : nullptr;
    HDC memory = bitmap ? CreateCompatibleDC(reference) : nullptr;
    if (memory && bitmap) {
        HGDIOBJ old = SelectObject(memory, bitmap);
        RECT area{0, 0, 16, 16};
        HBRUSH magenta = CreateSolidBrush(RGB(255, 0, 255));
        FillRect(memory, &area, magenta);
        DeleteObject(magenta);
        SelectObject(memory, old);
        ImageList_AddMasked(gCompactListImageList, bitmap, RGB(255, 0, 255));
    }
    if (memory) DeleteDC(memory);
    if (bitmap) DeleteObject(bitmap);
    if (reference) ReleaseDC(gMain ? gMain : nullptr, reference);
}

void ensureResourceImageList() {
    if (gResourceImageList) return;
    gResourceImageList = ImageList_Create(48, 36, ILC_COLOR32 | ILC_MASK, 16, 16);
    if (!gResourceImageList) return;
    HDC reference = GetDC(gMain ? gMain : nullptr);
    if (!reference) { ImageList_Destroy(gResourceImageList); gResourceImageList = nullptr; return; }
    HBITMAP placeholder = CreateCompatibleBitmap(reference, 48, 36);
    HDC memory = placeholder ? CreateCompatibleDC(reference) : nullptr;
    if (placeholder && memory) {
        HGDIOBJ old = SelectObject(memory, placeholder);
        RECT area{0, 0, 48, 36};
        HBRUSH background = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surfaceAlt);
        FillRect(memory, &area, background);
        DeleteObject(background);
        HPEN pen = CreatePen(PS_SOLID, 1, VrcClassicGetThemePalette(gUiTheme).border);
        HGDIOBJ oldPen = SelectObject(memory, pen);
        HGDIOBJ oldBrush = SelectObject(memory, GetStockObject(NULL_BRUSH));
        Rectangle(memory, 1, 1, 47, 35);
        SelectObject(memory, oldBrush);
        SelectObject(memory, oldPen);
        DeleteObject(pen);
        SelectObject(memory, old);
    }
    if (placeholder) {
        const int added = ImageList_Add(gResourceImageList, placeholder, nullptr);
        if (added >= 0) gResourceImagePlaceholder = added;
        DeleteObject(placeholder);
    }
    if (memory) DeleteDC(memory);
    ReleaseDC(gMain ? gMain : nullptr, reference);
    if (gResourceImagePlaceholder < 0) {
        ImageList_Destroy(gResourceImageList);
        gResourceImageList = nullptr;
    }
}

HBITMAP createThemePlaceholderBitmap(int width, int height, const VrcThemePalette& palette) {
    if (width <= 0 || height <= 0) return nullptr;
    HWND owner = gMain;
    HDC reference = GetDC(owner);
    if (!reference) { owner = nullptr; reference = GetDC(nullptr); }
    if (!reference) return nullptr;
    HBITMAP bitmap = CreateCompatibleBitmap(reference, width, height);
    HDC memory = bitmap ? CreateCompatibleDC(reference) : nullptr;
    if (memory && bitmap) {
        HGDIOBJ oldBitmap = SelectObject(memory, bitmap);
        RECT area{0, 0, width, height};
        HBRUSH background = CreateSolidBrush(palette.surfaceAlt);
        FillRect(memory, &area, background);
        DeleteObject(background);
        HPEN pen = CreatePen(PS_SOLID, 1, palette.border);
        HGDIOBJ oldPen = SelectObject(memory, pen);
        HGDIOBJ oldBrush = SelectObject(memory, GetStockObject(HOLLOW_BRUSH));
        Rectangle(memory, 0, 0, width, height);
        SelectObject(memory, oldBrush);
        SelectObject(memory, oldPen);
        DeleteObject(pen);
        SelectObject(memory, oldBitmap);
        DeleteDC(memory);
    } else {
        if (memory) DeleteDC(memory);
        if (bitmap) { DeleteObject(bitmap); bitmap = nullptr; }
    }
    ReleaseDC(owner, reference);
    return bitmap;
}

void refreshThemePlaceholderImages() {
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    if (gResourceImageList && gResourceImagePlaceholder >= 0) {
        HBITMAP bitmap = createThemePlaceholderBitmap(48, 36, palette);
        if (bitmap) {
            ImageList_Replace(gResourceImageList, gResourceImagePlaceholder, bitmap, nullptr);
            DeleteObject(bitmap);
        }
    }
    if (gFriendLocationGroupImages) {
        HBITMAP bitmap = createThemePlaceholderBitmap(44, 28, palette);
        if (bitmap) {
            // Index zero is the generic placeholder; other indices are replaced only
            // while their room thumbnail has not finished downloading.
            ImageList_Replace(gFriendLocationGroupImages, 0, bitmap, nullptr);
            for (const auto& item : gFriendLocationImageIndices) {
                if (gFriendLocationImageLoaded.count(item.first)) continue;
                ImageList_Replace(gFriendLocationGroupImages, item.second, bitmap, nullptr);
            }
            DeleteObject(bitmap);
        }
    }
}

void resourceImageDownloadWorker() {
    for (;;) {
        std::pair<std::string, bool> task;
        {
            std::lock_guard<std::mutex> guard(gResourceImageQueueMutex);
            if (gResourceImageQueue.empty()) {
                if (gResourceImageWorkerCount) --gResourceImageWorkerCount;
                return;
            }
            task = std::move(gResourceImageQueue.front());
            gResourceImageQueue.pop_front();
        }
        std::unique_ptr<ResourceImageReady> ready(new (std::nothrow) ResourceImageReady());
        if (!ready) {
            std::lock_guard<std::mutex> guard(gResourceImageQueueMutex);
            gResourceImagePending.erase(task.first);
            continue;
        }
        ready->url = task.first;
        ready->square = task.second;
        try {
            if (!downloadProfileImage(task.first, ready->bytes, ready->error) && ready->error.empty())
                ready->error = L"圖片下載失敗";
        } catch (const std::exception& e) {
            ready->error = utf8ToWide(e.what());
        } catch (...) {
            ready->error = L"圖片下載時發生未預期錯誤";
        }
        HWND target = gMain;
        if (target && IsWindow(target) && PostMessageW(target, WM_APP_RESOURCE_IMAGE_READY, 0,
                reinterpret_cast<LPARAM>(ready.get()))) {
            ready.release();
        } else {
            std::lock_guard<std::mutex> guard(gResourceImageQueueMutex);
            gResourceImagePending.erase(task.first);
        }
    }
}

void beginResourceImageDownload(const std::string& url, bool square) {
    if (url.empty() || !isHttpImageUrl(url)) return;
    {
        std::lock_guard<std::mutex> guard(gResourceImageQueueMutex);
        if (gResourceImageIndices.find(url) != gResourceImageIndices.end() ||
            gResourceImagePending.find(url) != gResourceImagePending.end()) return;
        gResourceImagePending.insert(url);
        gResourceImageQueue.emplace_back(url, square);
        while (gResourceImageWorkerCount < 2 && !gResourceImageQueue.empty()) {
            ++gResourceImageWorkerCount;
            try {
                std::thread(resourceImageDownloadWorker).detach();
            } catch (...) {
                --gResourceImageWorkerCount;
                gResourceImagePending.erase(url);
                break;
            }
        }
    }
}

struct FriendRoomImageTask { std::string location; std::string url; };
struct FriendRoomImageReady { std::string location; std::vector<unsigned char> bytes; std::wstring error; };
std::mutex gFriendRoomImageQueueMutex;
std::deque<FriendRoomImageTask> gFriendRoomImageQueue;
unsigned gFriendRoomImageWorkerCount = 0;
void friendRoomImageDownloadWorker() {
    for (;;) {
        FriendRoomImageTask task;
        {
            std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex);
            if (gFriendRoomImageQueue.empty()) { if (gFriendRoomImageWorkerCount) --gFriendRoomImageWorkerCount; return; }
            task = std::move(gFriendRoomImageQueue.front());
            gFriendRoomImageQueue.pop_front();
        }
        std::unique_ptr<FriendRoomImageReady> ready(new (std::nothrow) FriendRoomImageReady());
        if (!ready) continue;
        ready->location = task.location;
        try { if (!downloadProfileImage(task.url, ready->bytes, ready->error) && ready->error.empty()) ready->error = L"圖片下載失敗"; }
        catch (...) { ready->error = L"圖片下載時發生未預期錯誤"; }
        HWND target = gMain;
        if (target && IsWindow(target) && PostMessageW(target, WM_APP_ROOM_IMAGE_READY, 0, reinterpret_cast<LPARAM>(ready.get()))) ready.release();
        else { std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex); gFriendLocationImagePending.erase(task.location); }
    }
}
void beginFriendLocationImageDownload(const std::string& location, const std::string& url) {
    if (!gShowRoomImages || location.empty() || url.empty()) return;
    {
        std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex);
        if (gFriendLocationImagePending.count(location) || gFriendLocationImageFailed.count(location)) return;
        auto loaded = gFriendLocationImageIndices.find(location);
        if (loaded != gFriendLocationImageIndices.end() && gFriendLocationImageLoaded.count(location)) return;
        gFriendLocationImagePending.insert(location);
        gFriendRoomImageQueue.push_back(FriendRoomImageTask{location, url});
        while (gFriendRoomImageWorkerCount < 2 && !gFriendRoomImageQueue.empty()) {
            ++gFriendRoomImageWorkerCount;
            try { std::thread(friendRoomImageDownloadWorker).detach(); }
            catch (...) { --gFriendRoomImageWorkerCount; break; }
        }
    }
}

std::unique_ptr<Gdiplus::Bitmap> decodeProfileImage(const std::vector<unsigned char>& bytes) {
    if (bytes.empty() || bytes.size() > 16u * 1024u * 1024u) return nullptr;
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (!memory) return nullptr;
    void* destination = GlobalLock(memory);
    if (!destination) { GlobalFree(memory); return nullptr; }
    std::memcpy(destination, bytes.data(), bytes.size());
    GlobalUnlock(memory);
    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(memory, TRUE, &stream))) { GlobalFree(memory); return nullptr; }

    std::unique_ptr<Gdiplus::Bitmap> copy;
    {
        Gdiplus::Bitmap source(stream, FALSE);
        if (source.GetLastStatus() == Gdiplus::Ok) {
            const UINT width = source.GetWidth(), height = source.GetHeight();
            if (width > 0 && height > 0 && width <= 8192 && height <= 8192 &&
                static_cast<unsigned long long>(width) * height <= 40000000ull) {
                // Gdiplus::Bitmap inherits GdiplusBase's class-specific operator new;
                // that overload does not accept std::nothrow_t. Use ordinary new and
                // handle allocation/constructor exceptions here instead.
                try {
                    copy.reset(new Gdiplus::Bitmap(width, height, PixelFormat32bppARGB));
                } catch (...) {
                    // Leave copy empty; release the stream normally below.
                    copy.reset();
                }
                if (copy && copy->GetLastStatus() == Gdiplus::Ok) {
                    Gdiplus::Graphics graphics(copy.get());
                    if (graphics.DrawImage(&source, 0, 0, static_cast<INT>(width), static_cast<INT>(height)) != Gdiplus::Ok)
                        copy.reset();
                } else copy.reset();
            }
        }
    }
    stream->Release();
    return copy;
}

HBITMAP makeRoomHeaderBitmap(Gdiplus::Bitmap& source) {
    Gdiplus::Bitmap scaled(44, 28, PixelFormat32bppARGB);
    if (scaled.GetLastStatus() != Gdiplus::Ok) return nullptr;
    Gdiplus::Graphics graphics(&scaled);
    graphics.Clear(Gdiplus::Color(255, 224, 228, 232));
    graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics.DrawImage(&source, 0, 0, 44, 28);
    HBITMAP bitmap = nullptr;
    if (scaled.GetHBITMAP(Gdiplus::Color(255, 224, 228, 232), &bitmap) != Gdiplus::Ok) return nullptr;
    return bitmap;
}

struct ProfileImageTask {
    std::weak_ptr<ProfileWindowState> target;
    ProfileImageKind kind = ProfileImageKind::ProfilePicture;
    std::string url;
    std::string entityId;
};
std::mutex gProfileImageQueueMutex;
std::deque<ProfileImageTask> gProfileImageQueue;
unsigned gProfileImageWorkerCount = 0;

void profileImageDownloadWorker() {
    for (;;) {
        ProfileImageTask task;
        {
            std::lock_guard<std::mutex> guard(gProfileImageQueueMutex);
            if (gProfileImageQueue.empty()) {
                if (gProfileImageWorkerCount > 0) --gProfileImageWorkerCount;
                return;
            }
            task = std::move(gProfileImageQueue.front());
            gProfileImageQueue.pop_front();
        }
        if (task.target.expired()) continue;
        std::unique_ptr<ProfileImageReady> result(new (std::nothrow) ProfileImageReady());
        if (!result) continue;
        result->target = task.target;
        result->kind = task.kind;
        result->entityId = task.entityId;
        try {
            if (!downloadProfileImage(task.url, result->bytes, result->error) && result->error.empty())
                result->error = L"圖片下載失敗";
        } catch (...) { result->error = L"圖片下載時發生未預期錯誤"; }
        HWND mainWindow = gMain;
        if (mainWindow && IsWindow(mainWindow) &&
            PostMessageW(mainWindow, WM_APP_PROFILE_IMAGE_READY, 0, reinterpret_cast<LPARAM>(result.get())))
            result.release();
    }
}

void beginProfileImageDownload(const std::weak_ptr<ProfileWindowState>& target, ProfileImageKind kind, const std::string& url, const std::string& entityId = "") {
    if (url.empty()) return;
    if (kind == ProfileImageKind::GroupThumbnail) {
        auto state = target.lock();
        if (!state || entityId.empty() || state->groupThumbnails.find(entityId) != state->groupThumbnails.end() ||
            state->groupImageFailed.count(entityId) || !state->groupImagePending.insert(entityId).second) return;
    } else if (kind == ProfileImageKind::WorldThumbnail) {
        auto state = target.lock();
        if (!state || state->worldThumbnail || state->worldImagePending || state->worldImageFailed) return;
        state->worldImagePending = true;
    }
    bool startWorker = false;
    {
        std::lock_guard<std::mutex> guard(gProfileImageQueueMutex);
        gProfileImageQueue.push_back(ProfileImageTask{target, kind, url, entityId});
        if (gProfileImageWorkerCount < 2) {
            ++gProfileImageWorkerCount;
            startWorker = true;
        }
    }
    if (startWorker) {
        try { std::thread(profileImageDownloadWorker).detach(); }
        catch (...) {
            // If thread creation fails, process the queued task on this thread
            // rather than leaving entries permanently marked as pending.
            profileImageDownloadWorker();
        }
    }
}

void drawProfileImage(Gdiplus::Graphics& graphics, const RECT& rectangle, Gdiplus::Bitmap* bitmap,
    bool cover, bool drawPersonPlaceholder, bool stretch = false) {
    const Gdiplus::RectF area(static_cast<Gdiplus::REAL>(rectangle.left), static_cast<Gdiplus::REAL>(rectangle.top),
        static_cast<Gdiplus::REAL>(std::max(1L, rectangle.right - rectangle.left)),
        static_cast<Gdiplus::REAL>(std::max(1L, rectangle.bottom - rectangle.top)));
    const VrcThemePalette imagePalette = VrcClassicGetThemePalette(gUiTheme);
    Gdiplus::SolidBrush background(Gdiplus::Color(255, GetRValue(imagePalette.surface),
        GetGValue(imagePalette.surface), GetBValue(imagePalette.surface)));
    graphics.FillRectangle(&background, area);
    if (bitmap && bitmap->GetWidth() && bitmap->GetHeight()) {
        const Gdiplus::REAL sw = static_cast<Gdiplus::REAL>(bitmap->GetWidth());
        const Gdiplus::REAL sh = static_cast<Gdiplus::REAL>(bitmap->GetHeight());
        Gdiplus::REAL sx = 0, sy = 0, cw = sw, ch = sh;
        const Gdiplus::REAL targetRatio = area.Width / area.Height;
        const Gdiplus::REAL sourceRatio = sw / sh;
        if (stretch) {
            // Profile-card banners intentionally stretch to the entire panel;
            // do not leave letterbox margins at the left/right edges.
            graphics.DrawImage(bitmap, area, 0, 0, sw, sh, Gdiplus::UnitPixel);
        } else if (cover) {
            if (sourceRatio > targetRatio) {
                cw = sh * targetRatio;
                sx = (sw - cw) / 2.0f;
            } else {
                ch = sw / targetRatio;
                sy = (sh - ch) / 2.0f;
            }
        } else {
            const Gdiplus::REAL scale = std::min(area.Width / sw, area.Height / sh);
            const Gdiplus::REAL dw = sw * scale, dh = sh * scale;
            const Gdiplus::REAL dx = area.X + (area.Width - dw) / 2.0f;
            const Gdiplus::REAL dy = area.Y + (area.Height - dh) / 2.0f;
            graphics.DrawImage(bitmap, Gdiplus::RectF(dx, dy, dw, dh), 0, 0, sw, sh, Gdiplus::UnitPixel);
        }
        if (cover) graphics.DrawImage(bitmap, area, sx, sy, cw, ch, Gdiplus::UnitPixel);
    } else if (drawPersonPlaceholder) {
        const Gdiplus::REAL cx = area.X + area.Width / 2.0f;
        const Gdiplus::REAL head = std::min(area.Width, area.Height) * 0.24f;
        Gdiplus::SolidBrush silhouette(Gdiplus::Color(255, GetRValue(imagePalette.mutedText),
            GetGValue(imagePalette.mutedText), GetBValue(imagePalette.mutedText)));
        graphics.FillEllipse(&silhouette, cx - head / 2.0f, area.Y + area.Height * 0.18f, head, head);
        graphics.FillEllipse(&silhouette, area.X + area.Width * 0.22f, area.Y + area.Height * 0.52f,
            area.Width * 0.56f, area.Height * 0.42f);
    }
    Gdiplus::Pen border(Gdiplus::Color(255, GetRValue(imagePalette.border),
        GetGValue(imagePalette.border), GetBValue(imagePalette.border)), 1.0f);
    graphics.DrawRectangle(&border, area);
}

struct OverviewBannerReady {
    std::string url;
    std::vector<unsigned char> bytes;
    std::wstring error;
};
LRESULT CALLBACK OverviewBannerSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR referenceData) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
        RECT client{}; GetClientRect(hwnd, &client);
        HBRUSH bannerBg = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surface);
        FillRect(dc, &client, bannerBg); DeleteObject(bannerBg);
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        drawProfileImage(graphics, client, gOverviewBannerBitmap.get(), false, false);
        if (!gOverviewBannerBitmap) {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, VrcClassicGetThemePalette(gUiTheme).mutedText);
            const wchar_t* text = gOverviewBannerError.empty() ? L"個人背景圖片" : L"背景圖片無法載入";
            DrawTextW(dc, text, -1, &client, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
        EndPaint(hwnd, &ps); return 0;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, OverviewBannerSubclassProc, subclassId);
    return DefSubclassProc(hwnd, msg, wp, lp);
}
void requestOverviewBannerImage(const std::string& url) {
    if (url.empty() || gOverviewBannerPending || gOverviewBannerBitmap) return;
    gOverviewBannerPending = true;
    const HWND target = gMain;
    std::thread([url, target]() {
        std::unique_ptr<OverviewBannerReady> ready(new (std::nothrow) OverviewBannerReady());
        if (!ready) return;
        ready->url = url;
        try {
            if (!downloadProfileImage(url, ready->bytes, ready->error) && ready->error.empty())
                ready->error = L"下載背景圖片失敗";
        } catch (...) { ready->error = L"下載背景圖片時發生未預期錯誤"; }
        if (target && IsWindow(target) && PostMessageW(target, WM_APP_OVERVIEW_BANNER_READY, 0,
            reinterpret_cast<LPARAM>(ready.get()))) ready.release();
    }).detach();
}

void drawClassicObjectIcon(HDC hdc, const RECT& rectangle) {
    RECT r = rectangle;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    HBRUSH face = CreateSolidBrush(palette.surfaceAlt);
    FillRect(hdc, &r, face); DeleteObject(face);
    const int x = r.left, y = r.top;
    POINT top[] = {{x+10,y+3},{x+16,y+7},{x+10,y+11},{x+4,y+7}};
    POINT left[] = {{x+4,y+7},{x+10,y+11},{x+10,y+18},{x+4,y+14}};
    POINT right[] = {{x+10,y+11},{x+16,y+7},{x+16,y+14},{x+10,y+18}};
    HPEN pen = CreatePen(PS_SOLID, 1, palette.border);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HBRUSH topBrush = CreateSolidBrush(palette.surface);
    HBRUSH leftBrush = CreateSolidBrush(palette.header);
    HBRUSH rightBrush = CreateSolidBrush(palette.headerText);
    HGDIOBJ oldBrush = SelectObject(hdc, topBrush);
    Polygon(hdc, top, 4);
    SelectObject(hdc, leftBrush); Polygon(hdc, left, 4);
    SelectObject(hdc, rightBrush); Polygon(hdc, right, 4);
    SelectObject(hdc, oldBrush); SelectObject(hdc, oldPen);
    DeleteObject(topBrush); DeleteObject(leftBrush); DeleteObject(rightBrush); DeleteObject(pen);
}

bool registerProfileWindowClasses() {
    static bool registered = false;
    if (registered) return true;
    WNDCLASSEXW profileClass{sizeof(profileClass)};
    profileClass.lpfnWndProc = ProfileWindowProc;
    profileClass.hInstance = GetModuleHandleW(nullptr);
    profileClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    profileClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    profileClass.style = CS_HREDRAW | CS_VREDRAW;
    profileClass.lpszClassName = L"VRCClassicProfileWindow";
    if (!RegisterClassExW(&profileClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

    WNDCLASSEXW previewClass{sizeof(previewClass)};
    previewClass.lpfnWndProc = ProfilePreviewWindowProc;
    previewClass.hInstance = GetModuleHandleW(nullptr);
    previewClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    previewClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    previewClass.style = CS_HREDRAW | CS_VREDRAW;
    previewClass.lpszClassName = L"VRCClassicProfileImagePreview";
    if (!RegisterClassExW(&previewClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
    registered = true;
    return true;
}

void openProfileImagePreview(const std::shared_ptr<ProfileWindowState>& state, ProfileImageKind kind) {
    if (!state || !state->window || !profileBitmap(*state, kind) || !registerProfileWindowClasses()) return;
    auto* payload = new (std::nothrow) ProfilePreviewPayload{state, kind};
    if (!payload) return;
    const std::wstring title = uiText(kind == ProfileImageKind::Banner ? L"背景圖片預覽" :
        (kind == ProfileImageKind::WorldThumbnail ? L"目前世界縮圖預覽" :
        (kind == ProfileImageKind::CurrentAvatar ? L"目前 Avatar 圖片預覽" : L"頭像圖片預覽")));
    HWND preview = CreateWindowExW(WS_EX_APPWINDOW, L"VRCClassicProfileImagePreview", title.c_str(),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 900, 700,
        state->window, nullptr, GetModuleHandleW(nullptr), payload);
    if (!preview) { delete payload; return; }
    ShowWindow(preview, SW_SHOW);
    UpdateWindow(preview);
}

LRESULT CALLBACK ProfilePreviewWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return TRUE;
    }
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps{}; HDC hdc = BeginPaint(hwnd, &ps);
        Gdiplus::Graphics graphics(hdc);
        graphics.Clear(Gdiplus::Color(255, 30, 32, 35));
        auto* payload = reinterpret_cast<ProfilePreviewPayload*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        Gdiplus::Bitmap* bitmap = payload && payload->state ? profileBitmap(*payload->state, payload->kind) : nullptr;
        if (bitmap) {
            RECT client{}; GetClientRect(hwnd, &client);
            const double scale = std::min(static_cast<double>(std::max(1L, client.right)) / bitmap->GetWidth(),
                static_cast<double>(std::max(1L, client.bottom)) / bitmap->GetHeight());
            const int width = std::max(1, static_cast<int>(bitmap->GetWidth() * scale));
            const int height = std::max(1, static_cast<int>(bitmap->GetHeight() * scale));
            const int x = (client.right - width) / 2, y = (client.bottom - height) / 2;
            graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            graphics.DrawImage(bitmap, x, y, width, height);
        }
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_SIZE: InvalidateRect(hwnd, nullptr, FALSE); return 0;
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_NCDESTROY: {
        auto* payload = reinterpret_cast<ProfilePreviewPayload*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0); delete payload;
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

std::wstring normalizeEditLineEndings(const std::wstring& text) {
    std::wstring result;
    result.reserve(text.size() + 16);
    for (size_t i = 0; i < text.size(); ++i) {
        const wchar_t ch = text[i];
        if (ch == L'\r') {
            if (i + 1 < text.size() && text[i + 1] == L'\n') ++i;
            result += L"\r\n";
        } else if (ch == L'\n') result += L"\r\n";
        else result.push_back(ch);
    }
    return result;
}

constexpr int kProfileContentTop = 180;
constexpr int kProfileTabsTop = 141;
constexpr int kProfileTabsBottom = 171;
constexpr int kProfileMutualRefreshId = 7103;
constexpr int kProfileMutualListId = 7102;
constexpr int kProfileTabId = 7101;

enum class ProfileRelatedKind { Mutuals, RepresentedGroup, Groups, Profile };
struct ProfileRelatedReady {
    std::weak_ptr<ProfileWindowState> target;
    ProfileRelatedKind kind = ProfileRelatedKind::Mutuals;
    Json data;
    std::wstring error;
};
struct ProfileEntityReady {
    std::weak_ptr<ProfileWindowState> target;
    Json data;
    std::wstring error;
};

void openWorldInfoCard(const Json& world);
void openInstanceInfoCard(const std::string& location);
void openGroupInfoCard(const std::string& groupId);
void showWorldFavoriteContextMenu(HWND hwnd, const std::shared_ptr<ProfileWindowState>& state, POINT screenPoint);
void showUserFavoriteContextMenu(HWND hwnd, const Json& user, POINT screenPoint);

std::string profileMutualCacheKey(const std::string& accountId, const std::string& userId) {
    return accountId + "|profile-mutual-friends|" + userId;
}

const Json* profileGroupDetails(const Json& entry) {
    const Json* nested = entry.get("group");
    return nested ? nested : &entry;
}
std::string profileGroupId(const Json& entry) {
    std::string id = entry.str("groupId");
    const Json* nested = entry.get("group");
    if (id.empty() && nested) id = nested->str("id");
    if (id.empty()) id = entry.str("id");
    return id;
}
std::wstring profileGroupName(const Json& entry) {
    std::wstring name = jsonText(entry, "name");
    if (name.empty()) name = jsonText(entry, "groupName");
    if (name.empty()) {
        const Json* group = profileGroupDetails(entry);
        if (group) name = jsonText(*group, "name");
    }
    return name.empty() ? L"未命名群組" : name;
}
std::string profileGroupShortCode(const Json& entry) {
    std::string code = entry.str("shortCode");
    if (code.empty()) {
        const Json* group = profileGroupDetails(entry);
        if (group) code = group->str("shortCode");
    }
    return code;
}

bool isValidDiscordSnowflake(const std::string& id) {
    if (id.size() < 17 || id.size() > 20) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char ch) { return ch >= '0' && ch <= '9'; });
}

COLORREF profileStatusColor(const Json& user) {
    // VRChat exposes two different fields: `state` is generally online/offline,
    // while `status` carries the social presence (active/join me/ask me/busy).
    // Always inspect the social status first; otherwise an `online` state can
    // mask the user's actual presence and make every light look identical.
    const std::string state = lowerAscii(user.str("state"));
    const std::string social = lowerAscii(user.str("status"));
    std::string platform = lowerAscii(user.str("platform"));
    if (platform.empty()) platform = lowerAscii(user.str("last_platform"));
    const std::string location = lowerAscii(user.str("location"));

    if (state == "offline" || social == "offline" || location == "offline")
        return RGB(145, 150, 156);                         // offline: grey
    if (platform == "web")
        return RGB(0, 150, 136);                           // web client: teal
    if (social == "join me" || state == "join me")
        return RGB(0, 120, 215);                           // join me: blue
    if (social == "ask me" || state == "ask me" || social == "yellow" || state == "yellow")
        return RGB(230, 154, 35);                           // ask me: amber
    if (social == "busy" || state == "busy" || social == "red" || state == "red" || social == "orange" || state == "orange")
        return RGB(205, 62, 70);                            // busy / do not disturb: red
    if (social == "active" || social == "online" || social == "green" ||
        state == "active" || state == "online" || state == "green" || !location.empty())
        return RGB(46, 150, 72);                            // active: green
    return RGB(145, 150, 156);                              // unknown: neutral grey
}

void drawFomaNoServiceIcon(HDC hdc, const RECT& rectangle) {
    // A tiny monochrome cellular-strength glyph with a crossed service mark,
    // reminiscent of the 圏外 indicator on a classic FOMA handset.
    RECT r = rectangle;
    const int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    HBRUSH bg = CreateSolidBrush(palette.surface);
    FillRect(hdc, &r, bg); DeleteObject(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, palette.mutedText);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    const int x = r.left, y = r.top;
    RECT bars[3] = {{x + 2, y + 9, x + 5, y + 13}, {x + 6, y + 6, x + 9, y + 13}, {x + 10, y + 3, x + 13, y + 13}};
    for (const RECT& bar : bars) Rectangle(hdc, bar.left, bar.top, bar.right, bar.bottom);
    MoveToEx(hdc, x + 2, y + 2, nullptr);
    LineTo(hdc, x + 14, y + 14);
    SelectObject(hdc, oldBrush); SelectObject(hdc, oldPen); DeleteObject(pen);
}

LRESULT CALLBACK NetworkSignalSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                             UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
        RECT client{}; GetClientRect(hwnd, &client);
        const VrcThemePalette signalPalette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH signalBg = CreateSolidBrush(signalPalette.window);
        FillRect(dc, &client, signalBg); DeleteObject(signalBg);
        const int x = 2, baseY = client.bottom - 3;
        const DWORD lastSuccess = gApiNetworkLastSuccessTick.load();
        const bool responseIsFresh = lastSuccess != 0 &&
            static_cast<DWORD>(GetTickCount() - lastSuccess) <= 20000u;
        if (!gApiNetworkConnected.load() || !responseIsFresh) {
            drawFomaNoServiceIcon(dc, RECT{client.left, client.top, client.right, client.bottom});
        } else {
            const DWORD latency = gApiNetworkLatencyMs.load();
            const int bars = latency <= 200 ? 4 : (latency <= 500 ? 3 : (latency <= 1000 ? 2 : 1));
            const COLORREF colors[4] = {RGB(174, 205, 180), RGB(135, 184, 145), RGB(92, 157, 112), RGB(55, 127, 81)};
            for (int i = 0; i < 4; ++i) {
                RECT bar{x + i * 4, baseY - (i + 1) * 3, x + i * 4 + 3, baseY};
                HBRUSH brush = CreateSolidBrush(i < bars ? colors[i] : RGB(210, 213, 216));
                FillRect(dc, &bar, brush); DeleteObject(brush);
                HPEN edgePen = CreatePen(PS_SOLID, 1, signalPalette.border);
                HGDIOBJ oldEdge = SelectObject(dc, edgePen);
                HGDIOBJ oldFill = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
                Rectangle(dc, bar.left, bar.top, bar.right, bar.bottom);
                SelectObject(dc, oldFill); SelectObject(dc, oldEdge); DeleteObject(edgePen);
            }
            HPEN pen = CreatePen(PS_SOLID, 1, RGB(70, 85, 75));
            HGDIOBJ old = SelectObject(dc, pen); MoveToEx(dc, x, baseY, nullptr); LineTo(dc, x + 16, baseY);
            SelectObject(dc, old); DeleteObject(pen);
        }
        EndPaint(hwnd, &ps); return 0;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, NetworkSignalSubclassProc, subclassId);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

bool friendRoomCollapseButtonHit(HWND list, const FriendRoomHeaderMeta& header, POINT point);
RECT friendRoomCollapseButtonRect(HWND list, const FriendRoomHeaderMeta& header);
bool isRoomHeaderActionPoint(HWND list, const FriendRoomHeaderMeta& header, POINT point) {
    RECT headerRect{};
    if (!ListView_GetGroupRect(list, header.groupId, LVGGR_HEADER, &headerRect) || !PtInRect(&headerRect, point)) return false;
    if (friendRoomCollapseButtonHit(list, header, point)) return true;
    const int left = headerRect.left + 8;
    if (gShowRoomImages) {
        RECT imageRect{left, headerRect.top + 2, left + 44, headerRect.bottom - 2};
        if (PtInRect(&imageRect, point)) return true;
    }
    HDC dc = GetDC(list);
    if (!dc) return false;
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0));
    HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;
    SIZE extent{};
    GetTextExtentPoint32W(dc, header.label.c_str(), static_cast<int>(header.label.size()), &extent);
    if (oldFont) SelectObject(dc, oldFont);
    ReleaseDC(list, dc);
    const int textLeft = left + (gShowRoomImages ? 52 : 0);
    RECT textRect{textLeft, headerRect.top, (std::min)(headerRect.right, textLeft + extent.cx + 10), headerRect.bottom};
    return PtInRect(&textRect, point) != FALSE;
}

RECT friendRoomCollapseButtonRect(HWND list, const FriendRoomHeaderMeta& header) {
    RECT groupRect{};
    if (!ListView_GetGroupRect(list, header.groupId, LVGGR_HEADER, &groupRect)) return RECT{};
    const int width = 92;
    const int height = (std::max)(20L, groupRect.bottom - groupRect.top - 6);
    const int right = groupRect.right - 10;
    const int top = groupRect.top + ((groupRect.bottom - groupRect.top) - height) / 2;
    return RECT{right - width, top, right, top + height};
}
bool friendRoomCollapseButtonHit(HWND list, const FriendRoomHeaderMeta& header, POINT point) {
    const RECT button = friendRoomCollapseButtonRect(list, header);
    return button.right > button.left && PtInRect(&button, point) != FALSE;
}
void toggleFriendRoomGroup(HWND list, FriendRoomHeaderMeta& header) {
    const bool isCollapsed = (ListView_GetGroupState(list, header.groupId, LVGS_COLLAPSED) & LVGS_COLLAPSED) != 0;
    header.collapsed = !isCollapsed;
    if (header.collapsed) gCollapsedFriendRoomLocations.insert(header.location);
    else gCollapsedFriendRoomLocations.erase(header.location);
    LVGROUP state{}; state.cbSize = sizeof(state); state.mask = LVGF_STATE;
    state.stateMask = LVGS_COLLAPSED;
    state.state = header.collapsed ? LVGS_COLLAPSED : 0;
    ListView_SetGroupInfo(list, header.groupId, &state);
    RECT headerRect{};
    if (ListView_GetGroupRect(list, header.groupId, LVGGR_HEADER, &headerRect))
        InvalidateRect(list, &headerRect, FALSE);
}
void paintFriendRoomCollapseButtons(HWND list) {
    if (!list || gView != ViewKind::FriendLocations) return;
    HDC dc = GetDC(list);
    if (!dc) return;
    const int saved = SaveDC(dc);
    HFONT font = reinterpret_cast<HFONT>(SendMessageW(list, WM_GETFONT, 0, 0));
    HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;
    SetBkMode(dc, TRANSPARENT);
    const VrcThemePalette headerPalette = VrcClassicGetThemePalette(gUiTheme);
    SetTextColor(dc, VrcClassicIsCustomTheme(gUiTheme) ? headerPalette.headerText : headerPalette.text);
    for (const auto& header : gFriendLocationHeaders) {
        RECT groupRect{};
        if (!ListView_GetGroupRect(list, header.groupId, LVGGR_HEADER, &groupRect)) continue;
        if (groupRect.right <= groupRect.left || groupRect.bottom <= groupRect.top || !RectVisible(dc, &groupRect)) continue;

        // Common Controls 6 occasionally leaves a black text/image band in
        // group headers until hover causes another paint. Repaint the complete
        // header from stable GDI primitives after the control's own WM_PAINT.
        const VrcThemePalette roomPalette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH groupBrush = CreateSolidBrush(roomPalette.surfaceAlt);
        FillRect(dc, &groupRect, groupBrush); DeleteObject(groupBrush);
        HPEN groupPen = CreatePen(PS_SOLID, 1, roomPalette.border);
        HGDIOBJ oldGroupPen = SelectObject(dc, groupPen);
        MoveToEx(dc, groupRect.left, groupRect.bottom - 1, nullptr);
        LineTo(dc, groupRect.right, groupRect.bottom - 1);
        SelectObject(dc, oldGroupPen); DeleteObject(groupPen);

        const RECT button = friendRoomCollapseButtonRect(list, header);
        int textLeft = groupRect.left + 8;
        if (gShowRoomImages) {
            const int imageTop = groupRect.top + ((groupRect.bottom - groupRect.top) - 28) / 2;
            auto image = gFriendLocationImageIndices.find(header.location);
            if (gFriendLocationGroupImages && image != gFriendLocationImageIndices.end()) {
                ImageList_DrawEx(gFriendLocationGroupImages, image->second, dc, textLeft, imageTop,
                    44, 28, CLR_NONE, CLR_NONE, ILD_NORMAL);
            } else {
                RECT placeholder{textLeft, imageTop, textLeft + 44, imageTop + 28};
                HBRUSH phBrush = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surface);
                FillRect(dc, &placeholder, phBrush); DeleteObject(phBrush);
                HPEN phPen = CreatePen(PS_SOLID, 1, VrcClassicGetThemePalette(gUiTheme).border);
                HGDIOBJ oldPhPen = SelectObject(dc, phPen);
                HGDIOBJ oldPhBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
                Rectangle(dc, placeholder.left, placeholder.top, placeholder.right, placeholder.bottom);
                SelectObject(dc, oldPhBrush); SelectObject(dc, oldPhPen); DeleteObject(phPen);
            }
            textLeft += 52;
        }
        RECT textRect{textLeft, groupRect.top + 1,
            (std::max)(static_cast<LONG>(textLeft), static_cast<LONG>(button.left - 7)), groupRect.bottom - 1};
        DrawTextW(dc, header.label.c_str(), static_cast<int>(header.label.size()), &textRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

        if (button.right > button.left) {
            const VrcThemePalette roomPalette = VrcClassicGetThemePalette(gUiTheme);
            const COLORREF roomButtonFace = VrcClassicIsCustomTheme(gUiTheme)
                ? roomPalette.surface : GetSysColor(COLOR_BTNFACE);
            const COLORREF roomButtonBorder = VrcClassicIsCustomTheme(gUiTheme)
                ? roomPalette.border : GetSysColor(COLOR_3DSHADOW);
            HBRUSH roomButtonBrush = CreateSolidBrush(roomButtonFace);
            FillRect(dc, &button, roomButtonBrush); DeleteObject(roomButtonBrush);
            HPEN roomButtonPen = CreatePen(PS_SOLID, 1, roomButtonBorder);
            HGDIOBJ oldRoomButtonPen = SelectObject(dc, roomButtonPen);
            HGDIOBJ oldRoomButtonBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            RoundRect(dc, button.left, button.top, button.right, button.bottom, 7, 7);
            SelectObject(dc, oldRoomButtonBrush); SelectObject(dc, oldRoomButtonPen); DeleteObject(roomButtonPen);
            const std::wstring label = uiText(header.collapsed ? L"▶ 展開" : L"▼ 折疊");
            RECT buttonText = button;
            DrawTextW(dc, label.c_str(), -1, &buttonText,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
    }
    if (oldFont) SelectObject(dc, oldFont);
    if (saved) RestoreDC(dc, saved);
    ReleaseDC(list, dc);
}

LRESULT CALLBACK FriendLocationListSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR referenceData) {
    if (gView == ViewKind::FriendLocations) {
        if (msg == WM_ERASEBKGND) {
            RECT client{}; GetClientRect(hwnd, &client);
            const COLORREF background = VrcClassicIsCustomTheme(gUiTheme)
                ? VrcClassicGetThemePalette(gUiTheme).surface
                : GetSysColor(COLOR_WINDOW);
            HBRUSH listBg = CreateSolidBrush(background);
            if (listBg) { FillRect(reinterpret_cast<HDC>(wp), &client, listBg); DeleteObject(listBg); }
            return 1;
        }
        if (msg == WM_PAINT) {
            const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
            paintFriendRoomCollapseButtons(hwnd);
            return result;
        }
        if (msg == WM_MOUSEMOVE && GetFocus() != hwnd) SetFocus(hwnd);
        if (msg == WM_MOUSEWHEEL) {
            const int notches = GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
            if (notches != 0) ListView_Scroll(hwnd, 0, -notches * 72);
            return 0;
        }
        if (msg == WM_LBUTTONUP) {
            POINT point{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
            for (auto& header : gFriendLocationHeaders) {
                if (friendRoomCollapseButtonHit(hwnd, header, point)) {
                    toggleFriendRoomGroup(hwnd, header);
                    return 0;
                }
            }
        }
        if (msg == WM_LBUTTONDBLCLK || msg == WM_RBUTTONUP) {
            POINT point{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
            for (const auto& header : gFriendLocationHeaders) {
                if (!isRoomHeaderActionPoint(hwnd, header, point)) continue;
                if (msg == WM_LBUTTONDBLCLK) {
                    if (!friendRoomCollapseButtonHit(hwnd, header, point)) openInstanceInfoCard(header.location);
                } else {
                    gContextRoomLocation = header.location;
                    HMENU menu = CreatePopupMenu();
                    if (menu) {
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_OPEN, uiText(L"查看房間資訊").c_str());
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_WORLD, uiText(L"查看世界資訊").c_str());
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_COPY, uiText(L"複製完整房間 ID").c_str());
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_FAVORITE, uiText(L"收藏／管理此世界收藏夾…").c_str());
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_INVITE_SELF, uiText(L"邀請自己到此房間").c_str());
                        HMENU inviteMenu = CreatePopupMenu();
                        gRoomInviteCommands.clear();
                        if (inviteMenu) {
                            UINT nextId = IDM_ROOM_INVITE_FRIEND_BASE;
                            for (const Json& friendRow : gAllFriends) {
                                const std::string friendId = friendRow.str("id");
                                if (friendId.empty() || friendId == gCurrentUser.str("id") || nextId >= IDM_ROOM_INVITE_FRIEND_BASE + 180) continue;
                                const std::wstring friendName = jsonText(friendRow, "displayName", utf8ToWide(friendId));
                                AppendMenuW(inviteMenu, MF_STRING, nextId, friendName.c_str());
                                gRoomInviteCommands[nextId++] = friendId;
                            }
                            if (nextId > IDM_ROOM_INVITE_FRIEND_BASE) AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(inviteMenu), uiText(L"邀請好友到此房間").c_str());
                            else DestroyMenu(inviteMenu);
                        }
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_LAUNCH, uiText(L"在 VRChat 中開啟此房間").c_str());
                        POINT screen = point; ClientToScreen(hwnd, &screen);
                        applyPopupMenuTheme(menu);
                        TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screen.x, screen.y, 0, gMain, nullptr);
                        DestroyMenu(menu);
                    }
                }
                return 0;
            }
        }
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, FriendLocationListSubclassProc, subclassId);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void rebuildProfileFieldHeights(HDC hdc, ProfileWindowState& state, int width) {
    state.fieldHeights.clear();
    state.contentHeight = 0;
    HFONT valueFont = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        gUiLanguage == 2 ? HANGUL_CHARSET : DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, gUiFontFace.c_str());
    HGDIOBJ oldFont = valueFont ? SelectObject(hdc, valueFont) : nullptr;
    for (const ProfileField& field : state.fields) {
        int height = 24;
        if (field.worldLocation) {
            height = (gShowWorldImages && !field.imageUrl.empty()) ? 76 : 42;
        } else if (!field.section) {
            if (gShowGroupImages && field.linkType == 3) {
                // Vertical layout: title, cover, then full-width text. This is intentionally
                // not a side-by-side layout; narrow 320px cards can never overlap the icon.
                RECT measure{0, 0, (std::max)(80, width - 28), 0};
                const std::wstring value = uiText(field.value.empty() ? L"資料未提供" : field.value);
                DrawTextW(hdc, value.c_str(), static_cast<int>(value.size()), &measure,
                    DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
                const int textHeight = (std::max)(18, static_cast<int>(measure.bottom - measure.top));
                height = (std::max)(112, 22 + 52 + 6 + textHeight + 10);
                state.fieldHeights.push_back(height);
                state.contentHeight += height;
                continue;
            }
            RECT measure{0, 0, std::max(80, width - 28), 0};
            const std::wstring value = uiText(field.value.empty() ? L"資料未提供" : field.value);
            DrawTextW(hdc, value.c_str(), static_cast<int>(value.size()), &measure,
                DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
            const int measuredTextHeight = std::max<int>(17, static_cast<int>(measure.bottom - measure.top));
            height = std::max<int>(38, 15 + measuredTextHeight + 10);
        } else height = 27;
        state.fieldHeights.push_back(height);
        state.contentHeight += height;
    }
    if (valueFont) {
        SelectObject(hdc, oldFont);
        DeleteObject(valueFont);
    }
    state.layoutDirty = false;
}

void updateProfileScrollBar(HWND hwnd, ProfileWindowState& state, int clientHeight) {
    const int page = std::max(1, clientHeight - kProfileContentTop - 6);
    const int maxScroll = std::max(0, state.contentHeight - page);
    state.scrollY = std::max(0, std::min(state.scrollY, maxScroll));
    SCROLLINFO si{}; si.cbSize = sizeof(si); si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0; si.nMax = std::max(0, state.contentHeight - 1);
    si.nPage = static_cast<UINT>(page); si.nPos = state.scrollY;
    SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
    ShowScrollBar(hwnd, SB_VERT, state.activeTab == 0 && state.contentHeight > page);
}

std::string displayedProfileImageUrl(const ProfileWindowState& state) {
    return state.bannerUrl;
}

void copyTextToClipboard(HWND owner, const std::wstring& text) {
    if (text.empty() || !OpenClipboard(owner)) return;
    EmptyClipboard();
    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (memory) {
        void* target = GlobalLock(memory);
        if (target) {
            std::memcpy(target, text.c_str(), bytes);
            GlobalUnlock(memory);
            if (!SetClipboardData(CF_UNICODETEXT, memory)) GlobalFree(memory);
        } else GlobalFree(memory);
    }
    CloseClipboard();
}

bool saveBitmapAsPng(Gdiplus::Bitmap& bitmap, const wchar_t* path) {
    if (!path || !*path) return false;
    UINT encoderCount = 0, encoderBytes = 0;
    if (Gdiplus::GetImageEncodersSize(&encoderCount, &encoderBytes) != Gdiplus::Ok ||
        encoderCount == 0 || encoderBytes == 0) return false;
    std::vector<unsigned char> storage(encoderBytes);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(storage.data());
    if (Gdiplus::GetImageEncoders(encoderCount, encoderBytes, encoders) != Gdiplus::Ok) return false;
    for (UINT i = 0; i < encoderCount; ++i) {
        if (encoders[i].MimeType && wcscmp(encoders[i].MimeType, L"image/png") == 0)
            return bitmap.Save(path, &encoders[i].Clsid, nullptr) == Gdiplus::Ok;
    }
    return false;
}

bool saveImageUrlAs(HWND owner, const std::string& url, const std::wstring& suggestedName = L"image.png") {
    if (url.empty()) return false;
    wchar_t path[MAX_PATH]{};
    wcsncpy_s(path, suggestedName.c_str(), _TRUNCATE);
    OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = owner;
    ofn.lpstrFile = path; ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"PNG 圖片\0*.png\0所有檔案\0*.*\0";
    ofn.nFilterIndex = 1; ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"png";
    if (!GetSaveFileNameW(&ofn)) return false;
    std::vector<unsigned char> bytes; std::wstring error;
    if (!downloadProfileImage(url, bytes, error)) {
        MessageBoxW(owner, error.c_str(), uiText(L"儲存圖片失敗").c_str(), MB_OK | MB_ICONERROR); return false;
    }
    std::unique_ptr<Gdiplus::Bitmap> bitmap = decodeProfileImage(bytes);
    if (!bitmap) {
        MessageBoxW(owner, uiText(L"無法解碼圖片，可能是格式不受支援或檔案已損毀。").c_str(), uiText(L"儲存圖片失敗").c_str(), MB_OK | MB_ICONERROR); return false;
    }
    if (!saveBitmapAsPng(*bitmap, path)) {
        MessageBoxW(owner, uiText(L"無法將圖片轉換並儲存為 PNG。").c_str(), uiText(L"儲存圖片失敗").c_str(), MB_OK | MB_ICONERROR); return false;
    }
    return true;
}

void showProfileImageContextMenu(HWND hwnd, const std::shared_ptr<ProfileWindowState>& state,
    ProfileImageKind kind, POINT screenPoint) {
    if (!state) return;
    std::string url;
    if (kind == ProfileImageKind::Banner) url = state->bannerUrl;
    else if (kind == ProfileImageKind::WorldThumbnail) url = state->worldThumbnailUrl;
    else if (kind == ProfileImageKind::CurrentAvatar) url = state->currentAvatarUrl;
    else url = state->profileUrl;
    if (url.empty()) return;
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    AppendMenuW(menu, MF_STRING, 1, uiText(L"複製圖片 URL").c_str());
    AppendMenuW(menu, MF_STRING, 2, uiText(L"另存圖片…").c_str());
    applyPopupMenuTheme(menu);
    const UINT command = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD,
        screenPoint.x, screenPoint.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (command == 1) copyTextToClipboard(hwnd, utf8ToWide(url));
    else if (command == 2 && saveImageUrlAs(hwnd, url)) setStatus(L"圖片已儲存。" );
}

void openProfileAvatarDetails(const std::shared_ptr<ProfileWindowState>& state) {
    if (!state) return;
    const Json& avatar = state->currentAvatarDetails;
    if (!avatar.get("id") && !avatar.get("name")) {
        MessageBoxW(state->window, uiText(L"沒有取得這位使用者目前使用的 Avatar 資料。").c_str(), uiText(L"Avatar 詳細資訊").c_str(), MB_OK | MB_ICONINFORMATION);
        return;
    }
    std::wstring info = L"Avatar：" + jsonText(avatar, "name", L"資料未提供") +
        L"\n作者：" + jsonText(avatar, "authorName", L"資料未提供") +
        L"\nID：" + utf8ToWide(avatar.str("id")) +
        L"\n狀態：" + jsonText(avatar, "releaseStatus", L"資料未提供") +
        L"\n\n簡介：\n" + jsonText(avatar, "description", L"沒有提供簡介");
    openNotificationDetailWindow(L"目前使用的 Avatar", info);
}

void fillProfileMutualList(ProfileWindowState& state) {
    if (!state.mutualList) return;
    SendMessageW(state.mutualList, LB_RESETCONTENT, 0, 0);
    for (size_t friendIndex = 0; friendIndex < state.mutualFriends.size(); ++friendIndex) {
        const Json& friendItem = state.mutualFriends[friendIndex];
        std::wstring line = jsonText(friendItem, "displayName", L"VRChat 使用者");
        const std::wstring status = friendPresence(friendItem);
        if (!status.empty() && status != L"未知") line += L"    —    " + status;
        const LRESULT row = SendMessageW(state.mutualList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
        if (row != LB_ERR && row != LB_ERRSPACE) SendMessageW(state.mutualList, LB_SETITEMDATA,
            static_cast<WPARAM>(row), static_cast<LPARAM>(friendIndex));
    }
    if (state.mutualFriends.empty() && state.mutualError.empty())
        SendMessageW(state.mutualList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"沒有共同好友"));
}

void updateProfileGroupsField(ProfileWindowState& state) {
    if (state.groupsFieldIndex >= state.fields.size()) return;
    const size_t insertAt = state.groupsFieldIndex + 1;
    if (state.groupsRowsAdded && insertAt < state.fields.size()) {
        const size_t eraseEnd = (std::min)(state.fields.size(), insertAt + state.groupsRowsAdded);
        state.fields.erase(state.fields.begin() + static_cast<std::ptrdiff_t>(insertAt),
            state.fields.begin() + static_cast<std::ptrdiff_t>(eraseEnd));
        state.groupsRowsAdded = 0;
    }
    ProfileField& field = state.fields[state.groupsFieldIndex];
    field.label = state.groupsExpanded ? L"已加入的公開群組 ▾" : L"已加入的公開群組 ▸";
    field.hyperlink = false; field.expandable = true;
    if (!state.groupsExpanded) {
        field.value = state.groupsLoaded ? (L"已載入 " + std::to_wstring(state.joinedGroups.size()) + L" 個公開群組") : L"點擊展開群組清單";
    } else if (state.groupsLoading) {
        field.value = L"正在取得群組資料…";
    } else if (!state.groupsError.empty()) {
        field.value = state.groupsError;
    } else if (!state.groupsLoaded) {
        field.value = L"點擊展開群組清單";
    } else if (state.joinedGroups.empty()) {
        field.value = L"沒有可顯示的公開群組";
    } else {
        field.value = L"選擇群組名稱查看詳細資訊";
        std::vector<ProfileField> groupFields;
        for (const Json& group : state.joinedGroups) {
            const std::string id = profileGroupId(group);
            if (id.empty()) continue;
            std::wstring label = profileGroupName(group);
            const std::string code = profileGroupShortCode(group);
            if (!code.empty()) label += L"  [" + utf8ToWide(code) + L"]";
            ProfileField row{L"群組", label, false};
            row.hyperlink = true; row.linkType = 3; row.linkId = id;
            const Json* details = profileGroupDetails(group);
            if (details) {
                row.imageUrl = details->str("bannerUrl");
                if (row.imageUrl.empty()) row.imageUrl = details->str("iconUrl");
                if (row.imageUrl.empty()) row.imageUrl = details->str("imageUrl");
            }
            if (row.imageUrl.empty()) row.imageUrl = group.str("iconUrl", group.str("bannerUrl", group.str("imageUrl")));
            groupFields.push_back(std::move(row));
        }
        state.groupsRowsAdded = groupFields.size();
        state.fields.insert(state.fields.begin() + static_cast<std::ptrdiff_t>(insertAt),
            groupFields.begin(), groupFields.end());
    }
    state.layoutDirty = true;
}

void beginProfileRelatedFetch(const std::shared_ptr<ProfileWindowState>& state, ProfileRelatedKind kind) {
    if (!state || !state->window || state->userId.empty()) return;
    const HWND targetWindow = state->window;
    const std::weak_ptr<ProfileWindowState> weak = state;
    const std::string userId = state->userId;
    std::thread([weak, targetWindow, userId, kind]() {
        std::unique_ptr<ProfileRelatedReady> ready(new (std::nothrow) ProfileRelatedReady());
        if (!ready) return;
        ready->target = weak;
        ready->kind = kind;
        try {
            if (kind == ProfileRelatedKind::RepresentedGroup) {
                ready->data = gApi.get(L"users/" + utf8ToWide(userId) + L"/groups/represented");
            } else if (kind == ProfileRelatedKind::Groups) {
                ready->data = gApi.get(L"users/" + utf8ToWide(userId) + L"/groups");
            } else if (kind == ProfileRelatedKind::Profile) {
                ready->data = gApi.get(L"profile/" + utf8ToWide(userId));
            }
        } catch (const std::exception& e) {
            ready->error = utf8ToWide(e.what());
        } catch (...) {
            ready->error = kind == ProfileRelatedKind::Profile ? L"取得個人資料時發生未預期錯誤" : L"取得群組資料時發生未預期錯誤";
        }
        const UINT message = kind == ProfileRelatedKind::RepresentedGroup ? WM_APP_PROFILE_REPRESENTED_READY :
            (kind == ProfileRelatedKind::Profile ? WM_APP_PROFILE_GROUPS_READY : WM_APP_PROFILE_GROUPS_READY);
        if (IsWindow(targetWindow) && PostMessageW(targetWindow, message, 0, reinterpret_cast<LPARAM>(ready.get()))) ready.release();
    }).detach();
}

void beginProfileMutualFetch(const std::shared_ptr<ProfileWindowState>& state, bool forceRefresh) {
    if (!state || !state->window || state->userId.empty() || state->accountId.empty() || state->mutualLoading) return;
    const std::string key = profileMutualCacheKey(state->accountId, state->userId);
    if (forceRefresh) {
        {
            std::lock_guard<std::mutex> guard(gPageCacheMutex);
            gPageCache.erase(key);
        }
        DeleteFileW(cachePathFor(state->accountId, key).c_str());
    }
    state->mutualLoading = true;
    state->mutualError.clear();
    state->loadingFrame = 0;
    EnableWindow(state->mutualRefresh, FALSE);
    SetTimer(state->window, IDT_PROFILE_LOADING, 120, nullptr);
    InvalidateRect(state->window, nullptr, FALSE);
    const HWND targetWindow = state->window;
    const std::weak_ptr<ProfileWindowState> weak = state;
    const std::string accountId = state->accountId;
    const std::string userId = state->userId;
    std::thread([weak, targetWindow, accountId, userId, key]() {
        std::unique_ptr<ProfileRelatedReady> ready(new (std::nothrow) ProfileRelatedReady());
        if (!ready) return;
        ready->target = weak;
        ready->kind = ProfileRelatedKind::Mutuals;
        try {
            Json::Array all;
            int offset = 0;
            for (int page = 0; page < 100; ++page) {
                Json response = gApi.get(L"users/" + utf8ToWide(userId) + L"/mutuals/friends?n=100&offset=" + std::to_wstring(offset));
                const Json::Array* items = response.array();
                if (!items) throw std::runtime_error("VRChat mutual friends endpoint returned an unexpected response");
                for (const Json& item : *items) all.push_back(item);
                offset += static_cast<int>(items->size());
                if (items->size() < 100) break;
            }
            ready->data.value = std::move(all);
            UiResult cached{ResultKind::Detail};
            cached.json = ready->data;
            cached.cacheKey = key;
            saveCachedResult(accountId, cached); // No expiry: only the Refresh button invalidates this cache.
        } catch (const std::exception& e) {
            ready->error = utf8ToWide(e.what());
        } catch (...) {
            ready->error = L"取得共同好友時發生未預期錯誤";
        }
        if (IsWindow(targetWindow) && PostMessageW(targetWindow, WM_APP_PROFILE_MUTUALS_READY,
            0, reinterpret_cast<LPARAM>(ready.get()))) ready.release();
    }).detach();
}

LRESULT CALLBACK MutualListSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR referenceData) {
    if (msg == WM_MOUSEWHEEL) {
        HWND parent = reinterpret_cast<HWND>(referenceData);
        auto* holder = parent ? reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(parent, GWLP_USERDATA)) : nullptr;
        // On the personal tab, wheel input belongs to the profile's custom
        // scroller. On the mutual-friends tab, let the LISTBOX/Tab control
        // process its own wheel messages normally.
        if (parent && IsWindow(parent) && holder && *holder && (**holder).activeTab == 0) {
            SendMessageW(parent, WM_MOUSEWHEEL, wp, lp);
            return 0;
        }
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (msg == WM_CONTEXTMENU) {
        HWND parent = GetParent(hwnd);
        if (parent) SendMessageW(parent, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(hwnd), lp);
        return 0;
    }
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(hwnd, MutualListSubclassProc, subclassId);
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void drawProfileLoadingAnimation(HDC hdc, const RECT& client, unsigned frame) {
    const int centerX = client.right / 2;
    const int centerY = kProfileContentTop + (client.bottom - kProfileContentTop - 44) / 2;
    const int iconY = centerY - 22;
    if (gComputerIcon && gUiTheme != VRC_THEME_VALENTINE) DrawIconEx(hdc, centerX - 76, iconY, gComputerIcon, 32, 32, 0, nullptr, DI_NORMAL);
    else {
        RECT pc{centerX - 76, iconY, centerX - 44, iconY + 25};
        const VrcThemePalette iconPalette = VrcClassicGetThemePalette(gUiTheme);
        HPEN edge = CreatePen(PS_SOLID, 1, iconPalette.border);
        HGDIOBJ oldPen = SelectObject(hdc, edge);
        HBRUSH shell = CreateSolidBrush(iconPalette.surfaceAlt);
        HGDIOBJ oldBrush = SelectObject(hdc, shell);
        Rectangle(hdc, pc.left, pc.top, pc.right, pc.bottom);
        SelectObject(hdc, oldBrush); DeleteObject(shell);
        RECT screen{pc.left + 4, pc.top + 4, pc.right - 4, pc.bottom - 7};
        HBRUSH screenBrush = CreateSolidBrush(iconPalette.surface);
        FillRect(hdc, &screen, screenBrush); DeleteObject(screenBrush);
        SelectObject(hdc, oldPen); DeleteObject(edge);
    }
    if (gServerIcon && gUiTheme != VRC_THEME_VALENTINE) DrawIconEx(hdc, centerX + 44, iconY, gServerIcon, 32, 32, 0, nullptr, DI_NORMAL);
    else {
        RECT server{centerX + 44, iconY, centerX + 76, iconY + 32};
        const VrcThemePalette iconPalette = VrcClassicGetThemePalette(gUiTheme);
        HPEN edge = CreatePen(PS_SOLID, 1, iconPalette.border);
        HGDIOBJ oldPen = SelectObject(hdc, edge);
        HBRUSH shell = CreateSolidBrush(iconPalette.surfaceAlt);
        HGDIOBJ oldBrush = SelectObject(hdc, shell);
        Rectangle(hdc, server.left, server.top, server.right, server.bottom);
        for (int row = 0; row < 3; ++row) {
            const int y = server.top + 5 + row * 8;
            MoveToEx(hdc, server.left + 5, y, nullptr); LineTo(hdc, server.right - 5, y);
        }
        SelectObject(hdc, oldBrush); SelectObject(hdc, oldPen);
        DeleteObject(shell); DeleteObject(edge);
    }
    const int packetX = centerX - 27 + static_cast<int>(frame % 7) * 9;
    RECT packet{packetX, centerY - 5, packetX + 6, centerY + 1};
    const VrcThemePalette loadingPalette = VrcClassicGetThemePalette(gUiTheme);
    HBRUSH packetBrush = CreateSolidBrush(VrcClassicIsCustomTheme(gUiTheme) ? loadingPalette.header : RGB(48, 137, 190));
    FillRect(hdc, &packet, packetBrush); DeleteObject(packetBrush);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, loadingPalette.text);
    const wchar_t* label = L"正在取得共同好友…";
    RECT text{centerX - 100, centerY + 24, centerX + 100, centerY + 48};
    DrawTextW(hdc, label, -1, &text, DT_CENTER | DT_SINGLELINE | DT_VCENTER);
}

void scrollProfileContent(HWND hwnd, ProfileWindowState& state, int newScroll) {
    RECT client{}; GetClientRect(hwnd, &client);
    const int page = std::max(1, static_cast<int>(client.bottom) - kProfileContentTop - 6);
    const int maxScroll = std::max(0, state.contentHeight - page);
    newScroll = std::max(0, std::min(newScroll, maxScroll));
    if (newScroll == state.scrollY) return;
    const int oldScroll = state.scrollY;
    state.scrollY = newScroll;
    const int pixelDelta = oldScroll - newScroll;
    if (!IsRectEmpty(&state.avatarDetailRowRect)) OffsetRect(&state.avatarDetailRowRect, 0, pixelDelta);
    if (!IsRectEmpty(&state.discordLinkRect)) OffsetRect(&state.discordLinkRect, 0, pixelDelta);
    if (!IsRectEmpty(&state.groupsToggleRect)) OffsetRect(&state.groupsToggleRect, 0, pixelDelta);
    if (!IsRectEmpty(&state.worldThumbnailRect)) OffsetRect(&state.worldThumbnailRect, 0, pixelDelta);
    if (!IsRectEmpty(&state.worldNameRect)) OffsetRect(&state.worldNameRect, 0, pixelDelta);
    for (auto& hit : state.fieldLinkRects) OffsetRect(&hit.first, 0, pixelDelta);
    updateProfileScrollBar(hwnd, state, client.bottom);
    RECT scrollRect{0, kProfileContentTop, client.right, client.bottom};
    // Move only the scrolling content pixels. The banner, status strip and tabs
    // are never invalidated, avoiding the whole-window flash on wheel/scrollbar.
    ScrollWindowEx(hwnd, 0, pixelDelta, &scrollRect, &scrollRect,
        nullptr, nullptr, SW_INVALIDATE);
}

LRESULT CALLBACK ProfileWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return TRUE;
    }
    case WM_CREATE: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) return -1;
        ProfileWindowState& state = **holder;
        state.window = hwnd;
        state.tabControl = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TCS_TABS | TCS_SINGLELINE,
            4, kProfileTabsTop, 296, kProfileTabsBottom - kProfileTabsTop, hwnd,
            reinterpret_cast<HMENU>(kProfileTabId), GetModuleHandleW(nullptr), nullptr);
        if (state.tabControl) {
            TCITEMW item{}; item.mask = TCIF_TEXT;
            std::wstring profileTabLabel;
            if (state.entityKind == ProfileEntityKind::User) profileTabLabel = uiText(L"個人資料");
            else if (state.entityKind == ProfileEntityKind::World) profileTabLabel = uiText(L"世界資訊");
            else if (state.entityKind == ProfileEntityKind::Instance) profileTabLabel = uiText(L"房間資訊");
            else profileTabLabel = uiText(L"群組資訊");
            item.pszText = const_cast<LPWSTR>(profileTabLabel.c_str());
            TabCtrl_InsertItem(state.tabControl, 0, &item);
            if (gFont) SendMessageW(state.tabControl, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            if (state.entityKind == ProfileEntityKind::User) {
                std::wstring mutualTabLabel = uiText(L"共同好友");
                item.pszText = const_cast<LPWSTR>(mutualTabLabel.c_str()); TabCtrl_InsertItem(state.tabControl, 1, &item);
            }
            SetWindowTheme(state.tabControl, L"", L"");
            SetWindowSubclass(state.tabControl, MutualListSubclassProc, 2, reinterpret_cast<DWORD_PTR>(hwnd));
        }
        if (state.entityKind == ProfileEntityKind::User) {
            state.mutualList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                WS_CHILD | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_DISABLENOSCROLL,
                8, kProfileContentTop, 286, 340, hwnd, reinterpret_cast<HMENU>(kProfileMutualListId),
                GetModuleHandleW(nullptr), nullptr);
            if (state.mutualList) {
                if (gFont) SendMessageW(state.mutualList, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), FALSE);
                SendMessageW(state.mutualList, LB_SETITEMHEIGHT, 0, 22);
                applyClassic(state.mutualList);
                SetWindowSubclass(state.mutualList, MutualListSubclassProc, 1, reinterpret_cast<DWORD_PTR>(hwnd));
            }
            state.mutualRefresh = CreateWindowExW(0, L"BUTTON", L"重新整理", WS_CHILD | BS_PUSHBUTTON | WS_TABSTOP,
                200, 0, 94, 24, hwnd, reinterpret_cast<HMENU>(kProfileMutualRefreshId), GetModuleHandleW(nullptr), nullptr);
            if (state.mutualRefresh && gFont) SendMessageW(state.mutualRefresh, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), FALSE);
            if (state.mutualRefresh) SetWindowSubclass(state.mutualRefresh, MutualListSubclassProc, 3, reinterpret_cast<DWORD_PTR>(hwnd));
            ShowWindow(state.mutualList, SW_HIDE); ShowWindow(state.mutualRefresh, SW_HIDE);
        }
        return 0;
    }
    case WM_SIZE: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) return 0;
        ProfileWindowState& state = **holder;
        RECT client{}; GetClientRect(hwnd, &client);
        state.bannerRect = RECT{0, 0, client.right, 132};
        state.statusStripRect = RECT{0, 132, client.right, 138};
        state.profileRect = RECT{}; state.objectIconRect = RECT{};
        state.worldThumbnailRect = RECT{}; state.worldNameRect = RECT{};
        if (state.tabControl) MoveWindow(state.tabControl, 4, kProfileTabsTop, (std::max)(120, static_cast<int>(client.right) - 8), kProfileTabsBottom - kProfileTabsTop, TRUE);
        if (state.entityKind == ProfileEntityKind::User) {
            const int refreshY = (std::max)(kProfileContentTop + 20, static_cast<int>(client.bottom) - 32);
            if (state.mutualList) MoveWindow(state.mutualList, 8, kProfileContentTop, (std::max)(100, static_cast<int>(client.right) - 16), (std::max)(80, refreshY - kProfileContentTop - 6), TRUE);
            if (state.mutualRefresh) MoveWindow(state.mutualRefresh, (std::max)(8, static_cast<int>(client.right) - 102), refreshY, 94, 24, TRUE);
        }
        state.layoutDirty = true;
        if (state.entityKind == ProfileEntityKind::User && state.activeTab == 1) {
            ShowWindow(state.mutualList, state.mutualLoading || !state.mutualError.empty() ? SW_HIDE : SW_SHOW);
            ShowWindow(state.mutualRefresh, SW_SHOW); ShowScrollBar(hwnd, SB_VERT, FALSE);
        } else {
            if (state.mutualList) ShowWindow(state.mutualList, SW_HIDE);
            if (state.mutualRefresh) ShowWindow(state.mutualRefresh, SW_HIDE);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_NOTIFY: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) break;
        NMHDR* header = reinterpret_cast<NMHDR*>(lp);
        if (header && header->hwndFrom == (*holder)->tabControl && header->code == TCN_SELCHANGE) {
            auto& state = **holder;
            state.activeTab = TabCtrl_GetCurSel(state.tabControl);
            RECT client{}; GetClientRect(hwnd, &client);
            if (state.entityKind == ProfileEntityKind::User && state.activeTab == 0) {
                if (state.mutualList) ShowWindow(state.mutualList, SW_HIDE);
                if (state.mutualRefresh) ShowWindow(state.mutualRefresh, SW_HIDE);
                state.layoutDirty = true; updateProfileScrollBar(hwnd, state, client.bottom);
                SetFocus(hwnd);
            } else if (state.entityKind == ProfileEntityKind::User) {
                ShowScrollBar(hwnd, SB_VERT, FALSE);
                ShowWindow(state.mutualList, state.mutualLoading || !state.mutualError.empty() ? SW_HIDE : SW_SHOW);
                ShowWindow(state.mutualRefresh, SW_SHOW);
            }
            InvalidateRect(hwnd, nullptr, FALSE); return 0;
        }
        break;
    }
    case WM_COMMAND: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) break;
        auto state = *holder;
        if (LOWORD(wp) == kProfileMutualRefreshId && HIWORD(wp) == BN_CLICKED) {
            state->mutualFriends.clear(); state->mutualLoaded = false; state->mutualError.clear();
            beginProfileMutualFetch(state, true);
            if (state->mutualList) ShowWindow(state->mutualList, SW_HIDE);
            InvalidateRect(hwnd, nullptr, FALSE); return 0;
        }
        if (LOWORD(wp) == kProfileMutualListId && HIWORD(wp) == LBN_DBLCLK && state->mutualList) {
            const LRESULT row = SendMessageW(state->mutualList, LB_GETCURSEL, 0, 0);
            if (row != LB_ERR) {
                const LRESULT data = SendMessageW(state->mutualList, LB_GETITEMDATA, static_cast<WPARAM>(row), 0);
                if (data >= 0 && static_cast<size_t>(data) < state->mutualFriends.size())
                    showDetail(state->mutualFriends[static_cast<size_t>(data)], ViewKind::Friends);
            }
            return 0;
        }
        if (LOWORD(wp) >= 7801 && LOWORD(wp) <= 7807) {
            const int command = LOWORD(wp) - 7800;
            const LRESULT row = SendMessageW(state->mutualList, LB_GETCURSEL, 0, 0);
            if (row != LB_ERR) {
                const LRESULT data = SendMessageW(state->mutualList, LB_GETITEMDATA, static_cast<WPARAM>(row), 0);
                if (data >= 0 && static_cast<size_t>(data) < state->mutualFriends.size()) {
                    gContextUser = state->mutualFriends[static_cast<size_t>(data)];
                    gContextView = ViewKind::Friends; gContextUserIsFriend = true;
                    if (command == 1) showDetail(gContextUser, ViewKind::Friends);
                    else if (command == 2) startUserAction(IDM_USER_REQUEST_INVITE);
                    else if (command == 3) startUserAction(IDM_USER_SEND_INVITE);
                    else if (command == 4) startUserAction(IDM_USER_BOOP);
                    else if (command == 5) startUserAction(IDM_USER_FRIEND_REQUEST);
                    else if (command == 6 && gShowUnfriendAction) startUserAction(IDM_USER_UNFRIEND);
                    else if (command == 7 && gShowBlockAction) startUserAction(IDM_USER_BLOCK);
                }
            }
            return 0;
        }
        break;
    }
    case WM_APP_PROFILE_SETTINGS_CHANGED: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (holder && *holder) {
            (*holder)->layoutDirty = true;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    case WM_TIMER: {
        if (wp == IDT_PROFILE_IMAGE_BATCH) {
            auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            KillTimer(hwnd, IDT_PROFILE_IMAGE_BATCH);
            if (holder && *holder && !(*holder)->pendingImageRedrawRects.empty()) {
                RECT dirty = (*holder)->pendingImageRedrawRects.front();
                for (size_t i = 1; i < (*holder)->pendingImageRedrawRects.size(); ++i)
                    UnionRect(&dirty, &dirty, &(*holder)->pendingImageRedrawRects[i]);
                (*holder)->pendingImageRedrawRects.clear();
                RedrawWindow(hwnd, &dirty, nullptr, RDW_INVALIDATE | RDW_NOERASE);
            }
            return 0;
        }
        if (wp == IDT_PROFILE_LOADING) {
            auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
            if (holder && *holder && (*holder)->mutualLoading) {
                ++(*holder)->loadingFrame;
                RECT client{}; GetClientRect(hwnd, &client);
                RECT r{0, kProfileContentTop, client.right, client.bottom - 38};
                InvalidateRect(hwnd, &r, FALSE);
            }
            return 0;
        }
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{}; HDC hdc = BeginPaint(hwnd, &ps);
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        RECT client{}; GetClientRect(hwnd, &client);
        if (holder && *holder) {
            ProfileWindowState& state = **holder;
            const VrcThemePalette profilePalette = VrcClassicGetThemePalette(gUiTheme);
            // GDI+ and GDI both draw through BeginPaint's update-region clip.
            // A scroll repaint therefore cannot invalidate the banner or tabs.
            {
                Gdiplus::Graphics graphics(hdc);
                graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                // Preserve BeginPaint's update region. Intersect the GDI+ clip
                // with this paint's dirty rectangle instead of replacing it with
                // the full client area; otherwise a scroll repaint can redraw the
                // banner/header and produce a visible whole-window flash.
                const Gdiplus::Rect dirtyRect(
                    static_cast<INT>(ps.rcPaint.left),
                    static_cast<INT>(ps.rcPaint.top),
                    static_cast<INT>(std::max<LONG>(0, ps.rcPaint.right - ps.rcPaint.left)),
                    static_cast<INT>(std::max<LONG>(0, ps.rcPaint.bottom - ps.rcPaint.top)));
                graphics.SetClip(dirtyRect, Gdiplus::CombineModeIntersect);
                Gdiplus::SolidBrush pageBrush(Gdiplus::Color(255, GetRValue(profilePalette.window),
                    GetGValue(profilePalette.window), GetBValue(profilePalette.window)));
                graphics.FillRectangle(&pageBrush, 0, 0, client.right, client.bottom);
                drawProfileImage(graphics, state.bannerRect, state.banner.get(), false, false, true);
                if (!state.title.empty()) {
                    Gdiplus::Rect titleShade(0, 82, client.right, 50);
                    Gdiplus::SolidBrush shade(Gdiplus::Color(150, 18, 20, 24));
                    graphics.FillRectangle(&shade, titleShade);
                }
            }
            if (!state.title.empty()) {
                const int savedTitleDc = SaveDC(hdc);
                IntersectClipRect(hdc, 8, 82, client.right - 8, 132);
                LOGFONTW titleLogFont{};
                if (!gFont || GetObjectW(gFont, sizeof(titleLogFont), &titleLogFont) == 0) {
                    titleLogFont.lfCharSet = gUiLanguage == 2 ? HANGUL_CHARSET : DEFAULT_CHARSET;
                    lstrcpynW(titleLogFont.lfFaceName, gUiFontFace.c_str(), LF_FACESIZE);
                }
                titleLogFont.lfHeight = -18;
                titleLogFont.lfWeight = FW_BOLD;
                titleLogFont.lfQuality = CLEARTYPE_QUALITY;
                HFONT titleFont = CreateFontIndirectW(&titleLogFont);
                HGDIOBJ oldTitleFont = SelectObject(hdc, titleFont ? titleFont :
                    (gFont ? gFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT))));
                SetBkMode(hdc, TRANSPARENT);
                SetTextColor(hdc, RGB(255, 255, 255));
                RECT titleRect{18, 84, client.right - 18, 130};
                DrawTextW(hdc, state.title.c_str(), static_cast<int>(state.title.size()), &titleRect,
                    DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
                SelectObject(hdc, oldTitleFont);
                if (titleFont) DeleteObject(titleFont);
                RestoreDC(hdc, savedTitleDc);
            }
            HBRUSH statusBrush = CreateSolidBrush(profileStatusColor(state.sourceUser));
            FillRect(hdc, &state.statusStripRect, statusBrush); DeleteObject(statusBrush);
            if (friendPresence(state.sourceUser) == L"離線") {
                RECT iconRect{7, 108, 23, 124};
                drawFomaNoServiceIcon(hdc, iconRect);
            }
            if (state.activeTab == 0) {
                RECT separator{0, kProfileContentTop - 7, client.right, kProfileContentTop - 6};
                HBRUSH separatorBrush = CreateSolidBrush(profilePalette.border);
                FillRect(hdc, &separator, separatorBrush); DeleteObject(separatorBrush);
                if (state.layoutDirty) {
                    rebuildProfileFieldHeights(hdc, state, std::max(120, static_cast<int>(client.right)));
                    updateProfileScrollBar(hwnd, state, client.bottom);
                }
                LOGFONTW profileLogFont{};
                if (!gFont || GetObjectW(gFont, sizeof(profileLogFont), &profileLogFont) == 0) {
                    profileLogFont.lfCharSet = gUiLanguage == 2 ? HANGUL_CHARSET : DEFAULT_CHARSET;
                    lstrcpynW(profileLogFont.lfFaceName, gUiFontFace.c_str(), LF_FACESIZE);
                }
                profileLogFont.lfQuality = CLEARTYPE_QUALITY;
                profileLogFont.lfWeight = FW_NORMAL; profileLogFont.lfItalic = FALSE; profileLogFont.lfHeight = -11;
                HFONT labelFont = CreateFontIndirectW(&profileLogFont);
                profileLogFont.lfHeight = -13;
                HFONT valueFont = CreateFontIndirectW(&profileLogFont);
                profileLogFont.lfHeight = -12; profileLogFont.lfWeight = FW_BOLD;
                HFONT sectionFont = CreateFontIndirectW(&profileLogFont);
                profileLogFont.lfHeight = -13; profileLogFont.lfWeight = FW_NORMAL; profileLogFont.lfItalic = TRUE;
                HFONT linkFont = CreateFontIndirectW(&profileLogFont);
                const int saved = SaveDC(hdc);
                IntersectClipRect(hdc, 0, kProfileContentTop, client.right, client.bottom);
                SetBkMode(hdc, TRANSPARENT);
                int y = kProfileContentTop - state.scrollY;
                state.avatarDetailRowRect = RECT{};
                state.discordLinkRect = RECT{};
                state.groupsToggleRect = RECT{};
                state.worldThumbnailRect = RECT{}; state.worldNameRect = RECT{};
                state.fieldLinkRects.clear();
                for (size_t i = 0; i < state.fields.size(); ++i) {
                    const ProfileField& field = state.fields[i];
                    const std::wstring fieldLabel = uiText(field.label);
                    const std::wstring fieldValue = uiText(field.value.empty() ? L"資料未提供" : field.value);
                    const int rowHeight = i < state.fieldHeights.size() ? state.fieldHeights[i] : 24;
                    RECT row{0, y, client.right, y + rowHeight};
                    if (row.bottom >= kProfileContentTop && row.top <= client.bottom) {
                        if (field.section) {
                            HBRUSH sectionBrush = CreateSolidBrush(profilePalette.surfaceAlt);
                            FillRect(hdc, &row, sectionBrush); DeleteObject(sectionBrush);
                            HGDIOBJ old = sectionFont ? SelectObject(hdc, sectionFont) : nullptr;
                            SetTextColor(hdc, profilePalette.headerText);
                            RECT textRect{12, y + 5, client.right - 10, y + rowHeight - 2};
                            DrawTextW(hdc, fieldLabel.c_str(), static_cast<int>(fieldLabel.size()), &textRect, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
                            if (old) SelectObject(hdc, old);
                        } else if (field.worldLocation && gShowWorldImages && !field.imageUrl.empty()) {
                            if (holder && !state.worldThumbnail && !state.worldImagePending && !state.worldImageFailed)
                                beginProfileImageDownload(*holder, ProfileImageKind::WorldThumbnail, field.imageUrl);
                            HGDIOBJ old = labelFont ? SelectObject(hdc, labelFont) : nullptr;
                            SetTextColor(hdc, profilePalette.mutedText);
                            RECT labelRect{12, y + 3, client.right - 12, y + 17};
                            DrawTextW(hdc, fieldLabel.c_str(), static_cast<int>(fieldLabel.size()), &labelRect, DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                            if (old) SelectObject(hdc, old);
                            RECT imageRect{12, y + 20, 60, y + 68};
                            {
                                Gdiplus::Graphics imageGraphics(hdc);
                                drawProfileImage(imageGraphics, imageRect, state.worldThumbnail.get(), true, false);
                            }
                            state.worldThumbnailRect = imageRect;
                            old = linkFont ? SelectObject(hdc, linkFont) : (valueFont ? SelectObject(hdc, valueFont) : nullptr);
                            SetTextColor(hdc, profilePalette.headerText);
                            RECT nameRect{68, y + 20, client.right - 12, y + 46};
                            DrawTextW(hdc, fieldValue.c_str(), static_cast<int>(fieldValue.size()), &nameRect, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
                            state.worldNameRect = nameRect;
                            if (old) SelectObject(hdc, old);
                            state.fieldLinkRects.push_back({nameRect, i});
                            RECT line{12, y + rowHeight - 1, client.right - 12, y + rowHeight};
                            HBRUSH lineBrush = CreateSolidBrush(profilePalette.border); FillRect(hdc, &line, lineBrush); DeleteObject(lineBrush);
                        } else if (gShowGroupImages && field.linkType == 3) {
                            if (holder && !field.imageUrl.empty() && !field.linkId.empty() &&
                                state.groupThumbnails.find(field.linkId) == state.groupThumbnails.end())
                                beginProfileImageDownload(*holder, ProfileImageKind::GroupThumbnail, field.imageUrl, field.linkId);
                            HGDIOBJ old = labelFont ? SelectObject(hdc, labelFont) : nullptr;
                            SetTextColor(hdc, profilePalette.mutedText);
                            RECT labelRect{12, y + 3, client.right - 12, y + 17};
                            DrawTextW(hdc, fieldLabel.c_str(), static_cast<int>(fieldLabel.size()), &labelRect, DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                            if (old) SelectObject(hdc, old);
                            RECT imageRect{12, y + 22, 64, y + 74};
                            {
                                Gdiplus::Graphics imageGraphics(hdc);
                                imageGraphics.SetClip(Gdiplus::Rect(imageRect.left, imageRect.top,
                                    imageRect.right - imageRect.left, imageRect.bottom - imageRect.top), Gdiplus::CombineModeIntersect);
                                auto imageIt = state.groupThumbnails.find(field.linkId);
                                drawProfileImage(imageGraphics, imageRect, imageIt == state.groupThumbnails.end() ? nullptr : imageIt->second.get(), true, false);
                            }
                            old = linkFont ? SelectObject(hdc, linkFont) : (valueFont ? SelectObject(hdc, valueFont) : nullptr);
                            SetTextColor(hdc, profilePalette.headerText);
                            RECT valueRect{12, y + 80, client.right - 12, y + rowHeight - 6};
                            DrawTextW(hdc, fieldValue.c_str(), static_cast<int>(fieldValue.size()), &valueRect,
                                DT_WORDBREAK | DT_TOP | DT_NOPREFIX | DT_EDITCONTROL);
                            state.fieldLinkRects.push_back({valueRect, i});
                            if (old) SelectObject(hdc, old);
                            RECT line{12, y + rowHeight - 1, client.right - 12, y + rowHeight};
                            HBRUSH lineBrush = CreateSolidBrush(profilePalette.border); FillRect(hdc, &line, lineBrush); DeleteObject(lineBrush);
                        } else {
                            HGDIOBJ old = labelFont ? SelectObject(hdc, labelFont) : nullptr;
                            SetTextColor(hdc, profilePalette.mutedText);
                            RECT labelRect{12, y + 3, client.right - 12, y + 17};
                            DrawTextW(hdc, fieldLabel.c_str(), static_cast<int>(fieldLabel.size()), &labelRect, DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
                            if (old) SelectObject(hdc, old);
                            old = (field.hyperlink && linkFont) ? SelectObject(hdc, linkFont) : (valueFont ? SelectObject(hdc, valueFont) : nullptr);
                            SetTextColor(hdc, field.hyperlink ? profilePalette.headerText : profilePalette.text);
                            RECT valueRect{12, y + 18, client.right - 12, y + rowHeight - 4};
                            const std::wstring value = fieldValue;
                            DrawTextW(hdc, value.c_str(), static_cast<int>(value.size()), &valueRect,
                                DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
                            if (field.hyperlink && field.linkType != 0) state.fieldLinkRects.push_back({valueRect, i});
                            if (old) SelectObject(hdc, old);
                            RECT line{12, y + rowHeight - 1, client.right - 12, y + rowHeight};
                            HBRUSH lineBrush = CreateSolidBrush(profilePalette.border); FillRect(hdc, &line, lineBrush); DeleteObject(lineBrush);
                            if (field.avatarLink) state.avatarDetailRowRect = row;
                            if (field.hyperlink && field.linkType == 1) state.discordLinkRect = row;
                            if (field.expandable) state.groupsToggleRect = row;
                        }
                    }
                    y += rowHeight;
                }
                RestoreDC(hdc, saved);
                if (labelFont) DeleteObject(labelFont);
                if (valueFont) DeleteObject(valueFont);
                if (sectionFont) DeleteObject(sectionFont);
                if (linkFont) DeleteObject(linkFont);
            } else if (state.mutualLoading) {
                drawProfileLoadingAnimation(hdc, client, state.loadingFrame);
            } else if (!state.mutualError.empty()) {
                SetBkMode(hdc, TRANSPARENT);
                const VrcThemePalette errorPalette = VrcClassicGetThemePalette(gUiTheme);
                SetTextColor(hdc, VrcClassicIsCustomTheme(gUiTheme) ? errorPalette.headerText : RGB(150, 45, 45));
                RECT errorRect{12, kProfileContentTop + 30, client.right - 12, client.bottom - 45};
                DrawTextW(hdc, state.mutualError.c_str(), static_cast<int>(state.mutualError.size()), &errorRect,
                    DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
            }
        }
        EndPaint(hwnd, &ps); return 0;
    }
    case WM_VSCROLL: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder || (*holder)->activeTab != 0) return 0;
        auto& state = **holder;
        SCROLLINFO si{}; si.cbSize = sizeof(si); si.fMask = SIF_ALL; GetScrollInfo(hwnd, SB_VERT, &si);
        int next = state.scrollY;
        switch (LOWORD(wp)) {
        case SB_LINEUP: next -= 24; break;
        case SB_LINEDOWN: next += 24; break;
        case SB_PAGEUP: next -= static_cast<int>(si.nPage); break;
        case SB_PAGEDOWN: next += static_cast<int>(si.nPage); break;
        case SB_THUMBTRACK: next = si.nTrackPos; break;
        case SB_TOP: next = 0; break;
        case SB_BOTTOM: next = state.contentHeight; break;
        default: return 0;
        }
        scrollProfileContent(hwnd, state, next); return 0;
    }
    case WM_MOUSEWHEEL: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder || (*holder)->activeTab != 0) return 0;
        auto& state = **holder;
        const int delta = static_cast<short>(HIWORD(wp));
        scrollProfileContent(hwnd, state, state.scrollY - (delta / WHEEL_DELTA) * 42);
        return 0;
    }
    case WM_APP_PROFILE_ENTITY_READY: {
        std::unique_ptr<ProfileEntityReady> ready(reinterpret_cast<ProfileEntityReady*>(lp));
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!ready || !holder || !*holder) return 0;
        auto target = ready->target.lock();
        if (!target || target.get() != holder->get()) return 0;
        ProfileWindowState& state = **holder; state.entityLoading = false;
        if (!ready->error.empty()) {
            state.fields.clear(); state.fields.push_back(ProfileField{L"載入失敗", ready->error, false});
        } else {
            state.entityData = ready->data;
            const Json* nestedWorld = ready->data.get("_worldData");
            state.title = state.entityKind == ProfileEntityKind::Group ? L"群組資訊 - " + jsonText(ready->data, "name", L"未命名") :
                (state.entityKind == ProfileEntityKind::Instance ? L"房間資訊 - " + jsonText(nestedWorld ? *nestedWorld : ready->data, "name", L"未命名世界") :
                 L"世界資訊 - " + jsonText(ready->data, "name", L"未命名"));
            SetWindowTextW(hwnd, state.title.c_str());
            state.bannerUrl = state.entityKind == ProfileEntityKind::Group ? ready->data.str("bannerUrl") :
                (state.entityKind == ProfileEntityKind::Instance ? (nestedWorld ? nestedWorld->str("imageUrl", nestedWorld->str("thumbnailImageUrl")) : std::string()) : ready->data.str("imageUrl"));
            if (state.bannerUrl.empty() && state.entityKind == ProfileEntityKind::Group) state.bannerUrl = ready->data.str("iconUrl");
            state.fields.clear();
            auto section = [&](const std::wstring& name) { state.fields.push_back(ProfileField{uiText(name), L"", true}); };
            auto field = [&](const std::wstring& name, const std::wstring& value) { state.fields.push_back(ProfileField{uiText(name), value, false}); };
            if (state.entityKind == ProfileEntityKind::Group) {
                section(L"群組資料"); field(L"群組名稱", jsonText(ready->data,"name",L"資料未提供"));
                field(L"短代碼", jsonText(ready->data,"shortCode",L"資料未提供") + (ready->data.str("discriminator").empty() ? L"" : L"." + utf8ToWide(ready->data.str("discriminator"))));
                field(L"成員數", humanValue(ready->data, "memberCount"));
                field(L"線上成員", humanValue(ready->data, "onlineMemberCount"));
                field(L"隱私設定", jsonText(ready->data,"privacy",L"資料未提供"));
                field(L"擁有者", jsonText(ready->data,"ownerName", L"群組擁有者資訊未公開"));
                field(L"目前加入狀態", jsonText(ready->data,"membershipStatus",L"資料未提供"));
                section(L"群組簡介"); field(L"簡介", jsonText(ready->data,"description",L"沒有提供簡介"));
                section(L"群組規則"); field(L"規則", jsonText(ready->data,"rules",L"沒有提供規則"));
            } else if (state.entityKind == ProfileEntityKind::Instance) {
                const Json* world = ready->data.get("_worldData");
                const Json* owner = ready->data.get("_ownerData");
                if (world) state.currentWorldData = *world;
                state.currentWorldId = ready->data.str("_worldId");
                section(L"房間資訊");
                ProfileField worldField{L"所屬世界", world ? jsonText(*world, "name", L"資料未提供") : L"資料未提供", false};
                if (world) { worldField.hyperlink = true; worldField.linkType = 2; }
                state.fields.push_back(std::move(worldField));
                field(L"房間名稱", jsonText(ready->data, "displayName", jsonText(ready->data, "name", L"未命名房間")));
                const std::string roomType = ready->data.str("type");
                const bool canRequest = ready->data.str("canRequestInvite") == "true";
                field(L"房間類型", displayInstanceType(roomType, canRequest));
                field(L"區域", displayRegion(ready->data.str("photonRegion", ready->data.str("region"))));
                field(L"目前人數", humanValue(ready->data, "n_users", humanValue(ready->data, "userCount")));
                field(L"最大容量", humanValue(ready->data, "capacity"));
                field(L"是否已滿", humanValue(ready->data, "full"));
                field(L"是否允許請求邀請", humanValue(ready->data, "canRequestInvite"));
                field(L"是否啟用排隊", humanValue(ready->data, "queueEnabled"));
                field(L"是否永久房間", humanValue(ready->data, "permanent"));
                section(L"房主資訊");
                const std::string ownerId = ready->data.str("ownerId", ready->data.str("creatorId"));
                const std::wstring ownerName = owner ? jsonText(*owner, "displayName", jsonText(*owner, "name", L"未公開或無法取得")) : L"未公開或無法取得";
                field(L"房主名稱", ownerName);
                field(L"房主類型", ownerId.rfind("grp_", 0) == 0 ? L"群組" : (ownerId.rfind("usr_", 0) == 0 ? L"使用者" : L"公開房間／未指定"));
                if (owner) field(L"房主簡介／群組描述", jsonText(*owner, "description", L"沒有公開說明"));
                if (world) { section(L"世界資訊"); field(L"世界作者", jsonText(*world, "authorName", L"資料未提供")); field(L"世界容量", humanValue(*world, "capacity")); field(L"世界簡介", jsonText(*world, "description", L"沒有提供簡介")); }
            } else {
                section(L"世界資料"); field(L"世界名稱", jsonText(ready->data,"name",L"資料未提供"));
                field(L"作者", jsonText(ready->data,"authorName",L"資料未提供"));
                field(L"建議容量", humanValue(ready->data, "capacity"));
                field(L"目前公開人數", humanValue(ready->data, "occupants"));
                field(L"收藏數", humanValue(ready->data, "favorites"));
                field(L"造訪數", humanValue(ready->data, "visits"));
                field(L"發布狀態", displayReleaseStatus(ready->data.str("releaseStatus")));
                section(L"世界簡介"); field(L"簡介", jsonText(ready->data,"description",L"沒有提供簡介"));
                const std::wstring tags = arrayStrings(ready->data,"tags"); if (!tags.empty()) field(L"標籤", tags);
                if (const Json* instances = ready->data.get("slimInstances")) {
                    if (const Json::Array* rows = instances->array()) {
                        section(L"可用公開房間"); size_t roomIndex = 0;
                        for (const Json& instance : *rows) {
                            std::string instanceId = instance.str("instanceId", instance.str("id"));
                            if (instanceId.empty()) continue;
                            ProfileField room{L"公開房間", publicRoomSummary(instance, roomIndex), false};
                            room.hyperlink = true; room.linkType = 5; room.linkId = ready->data.str("id") + ":" + instanceId;
                            state.fields.push_back(std::move(room)); ++roomIndex;
                        }
                        if (!roomIndex) field(L"公開房間", L"目前沒有可公開列出的房間。");
                    }
                }
            }
            if (state.entityKind == ProfileEntityKind::World || state.entityKind == ProfileEntityKind::Instance) {
                if (gShowWorldImages) beginProfileImageDownload(*holder, ProfileImageKind::Banner, state.bannerUrl);
            } else if (gShowGroupImages) beginProfileImageDownload(*holder, ProfileImageKind::Banner, state.bannerUrl);
        }
        state.layoutDirty = true; InvalidateRect(hwnd, nullptr, FALSE); return 0;
    }
    case WM_APP_PROFILE_MUTUALS_READY:
    case WM_APP_PROFILE_REPRESENTED_READY:
    case WM_APP_PROFILE_GROUPS_READY: {
        std::unique_ptr<ProfileRelatedReady> ready(reinterpret_cast<ProfileRelatedReady*>(lp));
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!ready || !holder || !*holder) return 0;
        auto target = ready->target.lock();
        if (!target || target.get() != holder->get()) return 0;
        ProfileWindowState& state = **holder;
        if (ready->kind == ProfileRelatedKind::Mutuals) {
            state.mutualLoading = false;
            state.mutualLoaded = ready->error.empty();
            state.mutualError = ready->error;
            if (const Json::Array* items = ready->data.array()) state.mutualFriends = *items;
            KillTimer(hwnd, IDT_PROFILE_LOADING);
            EnableWindow(state.mutualRefresh, TRUE);
            fillProfileMutualList(state);
            if (state.activeTab == 1) ShowWindow(state.mutualList, state.mutualError.empty() ? SW_SHOW : SW_HIDE);
        } else if (ready->kind == ProfileRelatedKind::RepresentedGroup) {
            state.representedLoading = false;
            const std::string representedGroupId = profileGroupId(ready->data);
            if (ready->error.empty() && !ready->data.isNull() && !representedGroupId.empty()) {
                state.representedGroup = ready->data;
                state.representedFieldValue = profileGroupName(ready->data);
                const std::string code = profileGroupShortCode(ready->data);
                if (!code.empty()) state.representedFieldValue += L"  [" + utf8ToWide(code) + L"]";
            } else state.representedFieldValue = ready->error.empty() ? L"沒有代表中的群組" : L"無法取得：" + ready->error;
            if (state.representedFieldIndex < state.fields.size()) {
                ProfileField& represented = state.fields[state.representedFieldIndex];
                represented.value = state.representedFieldValue;
                const std::string groupId = representedGroupId;
                if (!groupId.empty()) {
                    represented.hyperlink = true; represented.linkType = 3; represented.linkId = groupId;
                    const Json* details = profileGroupDetails(ready->data);
                    if (details) {
                        represented.imageUrl = details->str("bannerUrl");
                        if (represented.imageUrl.empty()) represented.imageUrl = details->str("iconUrl");
                        if (gShowGroupImages && !represented.imageUrl.empty())
                            beginProfileImageDownload(*holder, ProfileImageKind::GroupThumbnail, represented.imageUrl, groupId);
                    }
                }
            } else state.representedFieldValue.clear();
        } else if (ready->kind == ProfileRelatedKind::Profile) {
            if (ready->error.empty()) {
                state.bannerUrl = ready->data.str("bannerUrl", ready->data.str("bannerCustomUrl"));
                if (state.bannerUrl.empty()) {
                    const Json* nestedProfile = ready->data.get("profile");
                    if (nestedProfile) state.bannerUrl = nestedProfile->str("bannerUrl", nestedProfile->str("bannerCustomUrl"));
                }
                if (isHttpImageUrl(state.bannerUrl)) beginProfileImageDownload(*holder, ProfileImageKind::Banner, state.bannerUrl);
                else state.bannerStatus = L"此使用者沒有公開個人背景。";
            } else state.bannerStatus = L"無法取得個人背景：" + ready->error;
            InvalidateRect(hwnd, nullptr, FALSE);
        } else {
            state.groupsLoading = false;
            state.groupsLoaded = ready->error.empty();
            state.groupsError = ready->error;
            state.joinedGroups.clear();
            if (const Json::Array* items = findResponseArray(ready->data)) state.joinedGroups = *items;
            const int previousScroll = state.scrollY;
            updateProfileGroupsField(state);
            state.scrollY = previousScroll;
            state.layoutDirty = true;
            // Group images are requested lazily by WM_PAINT only for visible rows.
            // This avoids spawning hundreds of downloads when a large group list expands.
        }
        if (state.activeTab == 0) InvalidateRect(hwnd, nullptr, FALSE);
        else if (ready->kind == ProfileRelatedKind::Mutuals) InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_MOUSEMOVE: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (holder && *holder) {
            POINT point{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
            const auto& state = **holder;
            if (PtInRect(&state.bannerRect, point) || PtInRect(&state.worldThumbnailRect, point) ||
                PtInRect(&state.worldNameRect, point) || PtInRect(&state.discordLinkRect, point) ||
                PtInRect(&state.groupsToggleRect, point) || PtInRect(&state.avatarDetailRowRect, point)) {
                SetCursor(LoadCursorW(nullptr, IDC_HAND)); return 0;
            }
            for (const auto& hit : state.fieldLinkRects) if (PtInRect(&hit.first, point)) { SetCursor(LoadCursorW(nullptr, IDC_HAND)); return 0; }
        }
        SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return 0;
    }
    case WM_LBUTTONUP: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) return 0;
        auto state = *holder;
        POINT point{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        if (state->activeTab == 0 && state->entityKind == ProfileEntityKind::User && PtInRect(&state->worldThumbnailRect, point)) {
            openProfileImagePreview(state, ProfileImageKind::WorldThumbnail);
        } else if (state->activeTab == 0 && PtInRect(&state->worldNameRect, point)) {
            if (!state->currentWorldData.isNull()) openWorldInfoCard(state->currentWorldData);
        } else if (state->activeTab == 0 && point.y >= kProfileContentTop && PtInRect(&state->groupsToggleRect, point)) {
            // Locate the group toggle within the current content before changing the list.
            if (state->layoutDirty) {
                HDC measureDc = GetDC(hwnd); RECT client{}; GetClientRect(hwnd, &client);
                if (measureDc) { rebuildProfileFieldHeights(measureDc, *state, std::max(120, static_cast<int>(client.right))); ReleaseDC(hwnd, measureDc); }
            }
            int groupsContentTop = 0;
            for (size_t i = 0; i < state->groupsFieldIndex && i < state->fieldHeights.size(); ++i)
                groupsContentTop += state->fieldHeights[i];
            const int previousScroll = state->scrollY;
            state->groupsExpanded = !state->groupsExpanded;
            updateProfileGroupsField(*state);
            state->scrollY = previousScroll;
            if (!state->groupsExpanded && previousScroll > groupsContentTop)
                state->scrollY = groupsContentTop; // keep the group control visible instead of jumping to document top
            state->layoutDirty = true;
            if (state->groupsExpanded && !state->groupsLoaded && !state->groupsLoading) {
                state->groupsLoading = true; updateProfileGroupsField(*state); beginProfileRelatedFetch(state, ProfileRelatedKind::Groups);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (state->activeTab == 0 && point.y >= kProfileContentTop && PtInRect(&state->discordLinkRect, point) && !state->discordUrl.empty()) {
            ShellExecuteW(hwnd, L"open", state->discordUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        } else if (state->activeTab == 0 && point.y >= kProfileContentTop && PtInRect(&state->avatarDetailRowRect, point)) {
            openProfileAvatarDetails(state);
        } else {
            for (const auto& hit : state->fieldLinkRects) {
                if (!PtInRect(&hit.first, point) || hit.second >= state->fields.size()) continue;
                const ProfileField& field = state->fields[hit.second];
                if (field.linkType == 1 && !field.linkUrl.empty()) ShellExecuteW(hwnd, L"open", field.linkUrl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                else if (field.linkType == 2 && !state->currentWorldData.isNull()) openWorldInfoCard(state->currentWorldData);
                else if (field.linkType == 3 && !field.linkId.empty()) openGroupInfoCard(field.linkId);
                else if (field.linkType == 5 && !field.linkId.empty()) openInstanceInfoCard(field.linkId);
                break;
            }
            if (PtInRect(&state->bannerRect, point) && state->banner) openProfileImagePreview(state, ProfileImageKind::Banner);
        }
        return 0;
    }
    case WM_RBUTTONUP: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) return 0;
        auto state = *holder; POINT point{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        POINT screen = point; ClientToScreen(hwnd, &screen);
        if (PtInRect(&state->worldThumbnailRect, point)) showProfileImageContextMenu(hwnd, state, ProfileImageKind::WorldThumbnail, screen);
        else if (PtInRect(&state->worldNameRect, point)) showWorldFavoriteContextMenu(hwnd, state, screen);
        else if (PtInRect(&state->bannerRect, point) && !state->bannerUrl.empty()) showProfileImageContextMenu(hwnd, state, ProfileImageKind::Banner, screen);
        else {
            for (const auto& hit : state->fieldLinkRects) {
                if (!PtInRect(&hit.first, point) || hit.second >= state->fields.size()) continue;
                const ProfileField& field = state->fields[hit.second];
                if (field.linkType == 5 && !field.linkId.empty()) {
                    HMENU menu = CreatePopupMenu();
                    if (menu) {
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_OPEN, uiText(L"查看房間資訊").c_str());
                        AppendMenuW(menu, MF_STRING, IDM_ROOM_COPY, uiText(L"複製完整房間 ID").c_str());
                        gContextRoomLocation = field.linkId;
                        applyPopupMenuTheme(menu);
                        TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screen.x, screen.y, 0, hwnd, nullptr);
                        DestroyMenu(menu);
                    }
                }
                break;
            }
        }
        return 0;
    }
    case WM_CONTEXTMENU: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!holder || !*holder) return 0;
        HWND child = reinterpret_cast<HWND>(wp);
        POINT screen{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
        if (child == (**holder).mutualList && (**holder).mutualList) {
            if (screen.x == -1 && screen.y == -1) GetCursorPos(&screen);
            POINT local = screen; ScreenToClient((**holder).mutualList, &local);
            DWORD hit = static_cast<DWORD>(SendMessageW((**holder).mutualList, LB_ITEMFROMPOINT, 0, MAKELPARAM(local.x, local.y)));
            const int row = LOWORD(hit);
            if (HIWORD(hit) == 0 && row >= 0 && static_cast<size_t>(row) < (**holder).mutualFriends.size()) {
                SendMessageW((**holder).mutualList, LB_SETCURSEL, row, 0);
                HMENU menu = CreatePopupMenu();
                AppendMenuW(menu, MF_STRING, 7801, uiText(L"查看個人資料").c_str());
                AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(menu, MF_STRING, 7802, uiText(L"請求邀請加入對方世界").c_str());
                AppendMenuW(menu, MF_STRING, 7803, uiText(L"邀請對方加入我的世界").c_str());
                AppendMenuW(menu, MF_STRING, 7804, uiText(L"Boop").c_str());
                if (gShowUnfriendAction) AppendMenuW(menu, MF_STRING, 7806, uiText(L"解除好友…").c_str());
                if (gShowBlockAction) AppendMenuW(menu, MF_STRING, 7807, uiText(L"加入黑名單…").c_str());
                applyPopupMenuTheme(menu);
                        TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screen.x, screen.y, 0, hwnd, nullptr); DestroyMenu(menu);
            }
            return 0;
        }
        if (screen.x == -1 && screen.y == -1) GetCursorPos(&screen);
        POINT point = screen; ScreenToClient(hwnd, &point);
        if (PtInRect(&(**holder).worldThumbnailRect, point)) showProfileImageContextMenu(hwnd, *holder, ProfileImageKind::WorldThumbnail, screen);
        else if (PtInRect(&(**holder).worldNameRect, point)) showWorldFavoriteContextMenu(hwnd, *holder, screen);
        else if (PtInRect(&(**holder).bannerRect, point) && !(**holder).bannerUrl.empty()) showProfileImageContextMenu(hwnd, *holder, ProfileImageKind::Banner, screen);
        return 0;
    }
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_NCDESTROY: {
        auto* holder = reinterpret_cast<std::shared_ptr<ProfileWindowState>*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (holder && *holder) {
            (*holder)->window = nullptr;
            if ((*holder)->mutualLoading) KillTimer(hwnd, IDT_PROFILE_LOADING);
        }
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0); delete holder;
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

double getFriendAffinityScore(const std::string& userId) {
    if (userId.empty() || gCurrentUser.str("id").empty()) return 0.0;
    std::lock_guard<std::mutex> guard(gAffinityMutex);
    FriendAffinityRecord record = loadFriendAffinityUnlocked(userId);
    applyFriendAffinityDecayUnlocked(record, static_cast<long long>(std::time(nullptr)));
    saveFriendAffinityUnlocked(userId, record);
    return record.score;
}

std::wstring humanValue(const Json& object, const std::string& key, const std::wstring& fallback) {
    const Json* value = object.get(key);
    if (!value || value->isNull()) return uiText(fallback);
    if (const bool* flag = std::get_if<bool>(&value->value)) return uiText(*flag ? L"是" : L"非");
    if (const double* number = std::get_if<double>(&value->value)) return formatTrimmedDecimal(*number, 4);
    if (const std::string* text = std::get_if<std::string>(&value->value)) {
        const std::string low = lowerAscii(*text);
        if (low == "true") return uiText(L"是");
        if (low == "false") return uiText(L"非");
        if (text->empty()) return uiText(fallback);
        char* end = nullptr;
        const double numeric = std::strtod(text->c_str(), &end);
        if (end && end != text->c_str() && *end == '\0') return formatTrimmedDecimal(numeric, 4);
        return utf8ToWide(*text);
    }
    return uiText(fallback);
}
std::wstring displayRegion(const std::string& region) {
    const std::string value = lowerAscii(region);
    if (value == "us") return uiText(L"美國（US）");
    if (value == "use") return uiText(L"美國東部（USE）");
    if (value == "eu") return uiText(L"歐洲（EU）");
    if (value == "jp") return uiText(L"日本（JP）");
    if (value.empty()) return uiText(L"未提供");
    return utf8ToWide(region);
}
std::wstring displayInstanceType(const std::string& type, bool canRequestInvite) {
    const std::string value = lowerAscii(type);
    if (value == "public") return uiText(L"公開房間");
    if (value == "friends") return uiText(L"好友房間");
    if (value == "hidden") return uiText(canRequestInvite ? L"好友＋／可請求邀請" : L"好友＋房間");
    if (value == "private") return uiText(canRequestInvite ? L"私人／可請求邀請" : L"私人房間");
    if (value == "group") return uiText(L"群組房間");
    if (value.empty()) return uiText(L"未提供");
    return utf8ToWide(type);
}
std::wstring displayReleaseStatus(const std::string& status) {
    const std::string value = lowerAscii(status);
    if (value == "public") return uiText(L"公開");
    if (value == "private") return uiText(L"私人");
    if (value == "hidden") return uiText(L"隱藏");
    if (value == "all") return uiText(L"全部");
    if (value.empty()) return uiText(L"未提供");
    return utf8ToWide(status);
}
std::wstring publicRoomSummary(const Json& instance, size_t index) {
    const std::string instanceId = instance.str("instanceId", instance.str("id"));
    std::wstring name = jsonText(instance, "displayName", L"");
    if (name.empty()) name = jsonText(instance, "name", L"");
    if (name.empty() || (!instanceId.empty() && wideToUtf8(name) == instanceId)) name = uiText(L"公開房間 ") + std::to_wstring(index + 1);
    std::wstring summary = name;
    const std::wstring count = humanValue(instance, "n_users", humanValue(instance, "userCount", L"?"));
    const std::wstring capacity = humanValue(instance, "capacity", L"?");
    summary += L"\n" + uiText(L"人數：") + count + L" / " + capacity;
    std::string region = instance.str("photonRegion", instance.str("region"));
    if (region.empty()) {
        const std::string marker = "~region(";
        const size_t pos = instanceId.find(marker);
        if (pos != std::string::npos) { const size_t begin = pos + marker.size(); const size_t end = instanceId.find(')',begin); if (end != std::string::npos) region = instanceId.substr(begin,end-begin); }
    }
    summary += L"\n" + uiText(L"區域：") + displayRegion(region);
    std::string type = instance.str("type");
    if (type.empty()) {
        if (instanceId.find("~group(") != std::string::npos) type = "group";
        else if (instanceId.find("~hidden(") != std::string::npos) type = "hidden";
        else if (instanceId.find("~private(") != std::string::npos) type = "private";
        else if (instanceId.find("~friends") != std::string::npos) type = "friends";
        else type = "public";
    }
    if (!type.empty()) summary += L"\n" + uiText(L"類型：") + displayInstanceType(type, instance.str("canRequestInvite") == "true");
    std::wstring ownerName = jsonText(instance, "ownerName", L"");
    if (ownerName.empty()) ownerName = jsonText(instance, "groupName", L"");
    if (ownerName.empty()) {
        const Json* owner = instance.get("owner");
        if (owner) ownerName = jsonText(*owner, "displayName", jsonText(*owner, "name", L""));
    }
    if (ownerName.empty()) {
        const std::string ownerId = instance.str("ownerId");
        if (ownerId.rfind("grp_", 0) == 0) ownerName = uiText(L"群組房主（名稱未提供）");
        else if (ownerId.rfind("usr_", 0) == 0) ownerName = uiText(L"個人房主（名稱未提供）");
        else ownerName = uiText(L"公開房間／未指定房主");
    }
    summary += L"\n" + uiText(L"房主：") + ownerName;
    return summary;
}

void openUserProfileWindow(const Json& user) {
    if (!registerProfileWindowClasses()) {
        MessageBoxW(gMain, uiText(L"無法建立個人資料視窗。").c_str(), uiText(L"VRC Classic").c_str(), MB_OK | MB_ICONERROR);
        return;
    }
    std::shared_ptr<ProfileWindowState> state = std::make_shared<ProfileWindowState>();
    state->sourceUser = user;
    state->accountId = gCurrentUser.str("id");
    state->userId = user.str("id");
    state->title = L"個人資料 - " + jsonText(user, "displayName", L"VRChat 使用者");
    const Json* profile = user.get("profile");
    if (profile) {
        state->bannerUrl = profile->str("bannerUrl");
        if (state->bannerUrl.empty()) state->bannerUrl = profile->str("bannerCustomUrl");
    }
    if (state->bannerUrl.empty()) state->bannerUrl = user.str("bannerUrl", user.str("bannerCustomUrl"));
    if (const Json* avatar = user.get("currentAvatarDetails")) {
        state->currentAvatarDetails = *avatar;
        state->currentAvatarUrl = avatar->str("thumbnailImageUrl");
    }

    auto section = [&](const std::wstring& name) { state->fields.push_back(ProfileField{uiText(name), L"", true}); };
    auto field = [&](const std::wstring& name, const std::wstring& value) { state->fields.push_back(ProfileField{uiText(name), value, false}); };
    const Json* relation = user.get("friendStatus");
    const Json* isFriend = relation ? relation->get("isFriend") : nullptr;
    if (!isFriend) isFriend = user.get("isFriend");
    std::wstring relationship = L"未知";
    if (isFriend) {
        if (const bool* flag = std::get_if<bool>(&isFriend->value)) relationship = *flag ? L"是" : L"非";
        else if (std::get_if<std::string>(&isFriend->value) && std::get<std::string>(isFriend->value) == "true") relationship = L"是";
        else if (std::get_if<std::string>(&isFriend->value) && std::get<std::string>(isFriend->value) == "false") relationship = L"非";
    }
    std::wstring bio = jsonText(user, "bio");
    if (bio.empty() && profile) bio = jsonText(*profile, "bio");
    std::wstring pronouns = profile ? jsonText(*profile, "pronouns", L"資料未提供") : L"資料未提供";
    std::wstring avatarName = profile ? jsonText(*profile, "currentAvatarName") : L"";
    std::wstring socialStatus = statusLabel(user);
    if (socialStatus == L"—" && profile) socialStatus = statusLabel(*profile);
    std::wstring statusDescription = jsonText(user, "statusDescription");
    if (statusDescription.empty() && profile) statusDescription = jsonText(*profile, "statusDescription");

    section(L"基本資料");
    field(L"顯示名稱", jsonText(user, "displayName", L"資料未提供"));
    field(L"使用者名稱", jsonText(user, "username", L"資料未提供"));
    field(L"使用者 ID", utf8ToWide(user.str("id")));
    field(L"好友關係", relationship);
    {
        const std::wstring affinityText = formatTrimmedDecimal(getFriendAffinityScore(user.str("id"))) + L"%（僅限本機計算）";
        field(L"親密值", affinityText);
    }
    section(L"目前狀態");
    field(L"線上狀態", friendPresence(user));
    field(L"社交狀態", socialStatus);
    field(L"狀態訊息", statusDescription.empty() ? L"—" : statusDescription);
    const Json* currentWorld = user.get("currentWorld");
    if (currentWorld && !currentWorld->isNull()) {
        state->currentWorldData = *currentWorld;
        state->currentWorldId = currentWorld->str("id");
        if (state->currentWorldId.empty()) state->currentWorldId = user.str("worldId");
        state->worldThumbnailUrl = currentWorld->str("imageUrl");
        if (state->worldThumbnailUrl.empty()) state->worldThumbnailUrl = currentWorld->str("thumbnailImageUrl");
        ProfileField worldField{L"目前世界", jsonText(*currentWorld, "name", friendLocationText(user)), false};
        worldField.worldLocation = true; worldField.hyperlink = true; worldField.linkType = 2; worldField.linkId = state->currentWorldId;
        worldField.imageUrl = state->worldThumbnailUrl;
        state->fields.push_back(std::move(worldField));
    } else {
        std::wstring location = friendLocationText(user);
        const std::string worldId = user.str("worldId");
        if (worldId.rfind("wrld_", 0) == 0 || wideToUtf8(location).rfind("wrld_", 0) == 0)
            location = L"無法取得世界名稱（可能是私人或已不可存取的世界）";
        field(L"目前位置", location);
    }
    const std::string friendLocation = user.str("location");
    const size_t friendLocationColon = friendLocation.find(':');
    if (friendLocation.rfind("wrld_", 0) == 0 && friendLocationColon != std::string::npos && friendLocationColon + 1 < friendLocation.size()) {
        const Json* instance = user.get("currentInstance");
        section(L"所在房間資訊");
        ProfileField roomField{L"所在房間", instance ? jsonText(*instance, "instanceId", utf8ToWide(friendLocation.substr(friendLocationColon + 1))) : utf8ToWide(friendLocation.substr(friendLocationColon + 1)), false};
        roomField.hyperlink = true; roomField.linkType = 5; roomField.linkId = friendLocation;
        state->fields.push_back(std::move(roomField));
        if (instance) {
            const std::string roomType = instance->str("type");
            field(L"房間類型", displayInstanceType(roomType, instance->str("canRequestInvite") == "true"));
            field(L"Photon 區域", displayRegion(instance->str("photonRegion", instance->str("region"))));
            field(L"房間人數", humanValue(*instance, "n_users", humanValue(*instance, "userCount")));
            field(L"房間容量", humanValue(*instance, "capacity"));
            field(L"是否已滿", humanValue(*instance, "full"));
            field(L"可否請求邀請", humanValue(*instance, "canRequestInvite"));
            const Json* owner = user.get("currentInstanceOwner");
            const std::wstring ownerName = owner ? jsonText(*owner, "displayName", jsonText(*owner, "name", L"未公開或無法取得")) : L"未公開或無法取得";
            field(L"房主名稱", ownerName);
            const std::string ownerId = instance->str("ownerId", instance->str("creatorId"));
            field(L"房主類型", ownerId.rfind("grp_", 0) == 0 ? L"群組" : (ownerId.rfind("usr_", 0) == 0 ? L"使用者" : L"公開／未提供"));
        } else field(L"房間詳細資訊", L"點擊所在房間以載入房主與房間資訊");
    }
    field(L"平台", friendPlatformText(user));
    section(L"VRChat 帳戶資料");
    field(L"加入 VRChat", jsonText(user, "date_joined", L"資料未提供"));
    field(L"最後登入", jsonText(user, "last_login", L"資料未提供"));
    field(L"稱謂", pronouns);
    std::wstring languages = jsonText(user, "userLanguage", L"");
    if (languages.empty() && profile) languages = jsonText(*profile, "userLanguage", L"");
    std::string languageCode = user.str("userLanguageCode");
    if (languageCode.empty() && profile) languageCode = profile->str("userLanguageCode");
    auto spokenLanguageName = [&](const std::string& rawCode) -> std::wstring {
        std::string code = rawCode;
        if (code.rfind("language_", 0) == 0) code.erase(0, 9);
        std::transform(code.begin(), code.end(), code.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        using Names = std::array<const wchar_t*, 4>; // Traditional Chinese, Japanese, Korean, English
        static const std::map<std::string, Names> names = {
            {"jpn", {L"日本語",L"日本語",L"일본어",L"Japanese"}},
            {"yue", {L"白話",L"広東語",L"광둥어",L"Cantonese"}},
            {"tws", {L"潮汕話",L"潮州語",L"차오저우어",L"Teochew"}},
            {"zho", {L"國語",L"中国語（普通話）",L"중국어(표준어)",L"Mandarin Chinese"}},
            {"cmn", {L"國語",L"中国語（普通話）",L"중국어(표준어)",L"Mandarin Chinese"}},
            {"eng", {L"英語",L"英語",L"영어",L"English"}},
            {"kor", {L"韓語",L"韓国語",L"한국어",L"Korean"}},
            {"fra", {L"法語",L"フランス語",L"프랑스어",L"French"}},
            {"deu", {L"德語",L"ドイツ語",L"독일어",L"German"}},
            {"spa", {L"西班牙語",L"スペイン語",L"스페인어",L"Spanish"}},
            {"por", {L"葡萄牙語",L"ポルトガル語",L"포르투갈어",L"Portuguese"}},
            {"ita", {L"義大利語",L"イタリア語",L"이탈리아어",L"Italian"}},
            {"rus", {L"俄語",L"ロシア語",L"러시아어",L"Russian"}},
            {"ara", {L"阿拉伯語",L"アラビア語",L"아랍어",L"Arabic"}},
            {"tha", {L"泰語",L"タイ語",L"태국어",L"Thai"}},
            {"vie", {L"越南語",L"ベトナム語",L"베트남어",L"Vietnamese"}},
            {"ind", {L"印尼語",L"インドネシア語",L"인도네시아어",L"Indonesian"}},
            {"msa", {L"馬來語",L"マレー語",L"말레이어",L"Malay"}},
            {"nld", {L"荷蘭語",L"オランダ語",L"네덜란드어",L"Dutch"}},
            {"swe", {L"瑞典語",L"スウェーデン語",L"스웨덴어",L"Swedish"}},
            {"nor", {L"挪威語",L"ノルウェー語",L"노르웨이어",L"Norwegian"}},
            {"dan", {L"丹麥語",L"デンマーク語",L"덴마크어",L"Danish"}},
            {"fin", {L"芬蘭語",L"フィンランド語",L"핀란드어",L"Finnish"}},
            {"pol", {L"波蘭語",L"ポーランド語",L"폴란드어",L"Polish"}},
            {"tur", {L"土耳其語",L"トルコ語",L"튀르키예어",L"Turkish"}},
            {"heb", {L"希伯來語",L"ヘブライ語",L"히브리어",L"Hebrew"}},
            {"ukr", {L"烏克蘭語",L"ウクライナ語",L"우크라이나어",L"Ukrainian"}},
            {"ell", {L"希臘語",L"ギリシャ語",L"그리스어",L"Greek"}},
            {"ces", {L"捷克語",L"チェコ語",L"체코어",L"Czech"}},
            {"hun", {L"匈牙利語",L"ハンガリー語",L"헝가리어",L"Hungarian"}},
            {"ron", {L"羅馬尼亞語",L"ルーマニア語",L"루마니아어",L"Romanian"}}
        };
        auto it = names.find(code);
        if (it == names.end()) return utf8ToWide(code);
        return it->second[static_cast<size_t>(gUiLanguage)];
    };
    if (!languageCode.empty()) {
        const std::wstring translatedCode = spokenLanguageName(languageCode);
        if (!languages.empty() && languages != translatedCode) languages += L" (" + translatedCode + L")";
        else if (languages.empty()) languages = translatedCode;
    }
    std::wstring listed;
    auto collectLanguageTags = [&](const Json* source) {
        if (!source) return;
        const Json* tagsValue = source->get("tags");
        if (!tagsValue) return;
        const Json::Array* tags = tagsValue->array();
        if (!tags) return;
        for (const Json& tagValue : *tags) {
            const std::string* tag = std::get_if<std::string>(&tagValue.value);
            if (!tag || tag->rfind("language_", 0) != 0 || tag->size() <= 9) continue;
            const std::string code = tag->substr(9);
            const std::wstring name = spokenLanguageName(code);
            if (listed.find(name) == std::wstring::npos) { if (!listed.empty()) listed += L"、"; listed += name; }
        }
    };
    collectLanguageTags(&user);
    collectLanguageTags(profile);
    if (!listed.empty()) languages = listed;
    field(L"使用語言", languages.empty() ? L"此使用者未公開語言資料" : languages);
    std::string discordId = user.str("discordId");
    if (discordId.empty()) {
        const Json* discord = user.get("discordDetails");
        if (discord) discordId = discord->str("id");
    }
    if (isValidDiscordSnowflake(discordId)) {
        ProfileField discordField{L"Discord ID", utf8ToWide(discordId), false};
        discordField.hyperlink = true;
        discordField.linkType = 1;
        discordField.linkUrl = L"https://discord.com/users/" + utf8ToWide(discordId);
        state->discordUrl = discordField.linkUrl;
        state->fields.push_back(std::move(discordField));
    } else field(L"Discord ID", L"未提供或未公開有效資料");
    section(L"目前 Avatar");
    if (const Json* avatar = user.get("currentAvatarDetails")) {
        ProfileField avatarField{L"目前 Avatar", jsonText(*avatar, "name", avatarName.empty() ? L"資料未提供" : avatarName), false};
        avatarField.avatarLink = true;
        state->fields.push_back(std::move(avatarField));
        field(L"作者", jsonText(*avatar, "authorName", L"資料未提供"));
        field(L"Avatar ID", utf8ToWide(avatar->str("id")));
        field(L"模型簡介", jsonText(*avatar, "description", L"沒有提供簡介"));
    } else field(L"目前 Avatar", avatarName.empty() ? L"資料未提供或無法取得" : avatarName);
    section(L"群組資料");
    state->representedFieldIndex = state->fields.size();
    field(L"目前代表群組", L"正在取得…");
    state->groupsFieldIndex = state->fields.size();
    ProfileField groupsField{L"已加入的公開群組 ▸", L"點擊展開群組清單", false};
    groupsField.expandable = true;
    state->fields.push_back(std::move(groupsField));
    section(L"個人簡介");
    field(L"簡介", bio.empty() ? L"沒有提供個人簡介" : bio);
    if (const Json* world = user.get("currentWorld")) {
        section(L"目前世界");
        field(L"世界", jsonText(*world, "name", L"資料未提供"));
        field(L"世界作者", jsonText(*world, "authorName", L"資料未提供"));
        field(L"世界簡介", jsonText(*world, "description", L"沒有提供簡介"));
    }

    // Permanent mutual-friends cache: display the saved result immediately and
    // never refresh it automatically. Only the tab's Refresh button deletes it.
    if (!state->accountId.empty() && !state->userId.empty()) {
        UiResult cached{ResultKind::Detail};
        const std::string cacheKey = profileMutualCacheKey(state->accountId, state->userId);
        if (readCachedResult(state->accountId, cacheKey, cached)) {
            if (const Json::Array* items = cached.json.array()) {
                state->mutualFriends = *items;
                state->mutualLoaded = true;
            }
        }
    }

    auto* holder = new (std::nothrow) std::shared_ptr<ProfileWindowState>(state);
    if (!holder) return;
    // CreateWindowEx dimensions are outer-window dimensions: fixed 320 x 630 at 100% DPI.
    HWND window = CreateWindowExW(WS_EX_APPWINDOW, L"VRCClassicProfileWindow", state->title.c_str(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VSCROLL | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 320, 630, gMain, nullptr, GetModuleHandleW(nullptr), holder);
    if (!window) { delete holder; return; }
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window, SW_SHOW);
    UpdateWindow(window);
    const std::weak_ptr<ProfileWindowState> weak = state;
    if (gShowWorldImages && !state->worldThumbnailUrl.empty()) beginProfileImageDownload(weak, ProfileImageKind::WorldThumbnail, state->worldThumbnailUrl);
    if (!state->bannerUrl.empty()) beginProfileImageDownload(weak, ProfileImageKind::Banner, state->bannerUrl);
    else if (!state->userId.empty()) beginProfileRelatedFetch(state, ProfileRelatedKind::Profile);
    if (state->mutualLoaded) fillProfileMutualList(*state);
    else beginProfileMutualFetch(state, false);
    state->representedLoading = true;
    beginProfileRelatedFetch(state, ProfileRelatedKind::RepresentedGroup);
}


std::string jsonScalarText(const Json& value, const std::string& fallback = "?") {
    if (const std::string* text = std::get_if<std::string>(&value.value)) {
        const std::string low = lowerAscii(*text);
        if (low == "true") return "是";
        if (low == "false") return "非";
        if (text->empty()) return wideToUtf8(uiText(utf8ToWide(fallback)));
        char* end = nullptr; const double numeric = std::strtod(text->c_str(), &end);
        if (end && end != text->c_str() && *end == '\0') return wideToUtf8(formatTrimmedDecimal(numeric, 4));
        return *text;
    }
    if (const double* number = std::get_if<double>(&value.value)) return wideToUtf8(formatTrimmedDecimal(*number, 4));
    if (const bool* boolean = std::get_if<bool>(&value.value)) return *boolean ? "是" : "非";
    return fallback;
}

void populateWorldCardFields(ProfileWindowState& state, const Json& world) {
    state.entityData = world;
    state.entityId = world.str("id"); state.currentWorldId = state.entityId;
    state.bannerUrl = world.str("imageUrl");
    if (state.bannerUrl.empty()) state.bannerUrl = world.str("thumbnailImageUrl");
    state.title = L"世界資訊 - " + jsonText(world, "name", L"未命名世界");
    state.fields.clear();
    auto section = [&](const std::wstring& name) { state.fields.push_back(ProfileField{uiText(name), L"", true}); };
    auto field = [&](const std::wstring& name, const std::wstring& value) { state.fields.push_back(ProfileField{uiText(name), value, false}); };
    section(L"世界資料");
    field(L"世界名稱", jsonText(world,"name",L"資料未提供"));
    field(L"作者", jsonText(world,"authorName",L"資料未提供"));
    field(L"建議容量", humanValue(world, "capacity"));
    field(L"目前公開人數", humanValue(world, "occupants"));
    field(L"收藏數", humanValue(world, "favorites"));
    field(L"造訪數", humanValue(world, "visits"));
    field(L"發布狀態", displayReleaseStatus(world.str("releaseStatus")));
    field(L"是否可加入", humanValue(world, "isActive", L"未提供"));
    field(L"更新時間", jsonText(world,"updated_at",L"資料未提供"));
    section(L"世界簡介"); field(L"簡介", jsonText(world,"description",L"沒有提供簡介"));
    const std::wstring tags = arrayStrings(world,"tags"); if (!tags.empty()) field(L"標籤", tags);
    section(L"可用公開房間");
    const std::string worldId = world.str("id");
    size_t roomCount = 0;
    auto appendRoom = [&](const Json& instance) {
        std::string instanceId = instance.str("instanceId");
        if (instanceId.empty()) instanceId = instance.str("id");
        if (instanceId.empty() || worldId.rfind("wrld_", 0) != 0) return;
        ProfileField room{L"公開房間", publicRoomSummary(instance, roomCount), false};
        room.hyperlink = true; room.linkType = 5; room.linkId = worldId + ":" + instanceId;
        state.fields.push_back(std::move(room)); ++roomCount;
    };
    if (const Json* slim = world.get("slimInstances")) {
        if (const Json::Array* instances = slim->array()) for (const Json& instance : *instances) appendRoom(instance);
    }
    if (roomCount == 0) {
        if (const Json* legacy = world.get("instances")) if (const Json::Array* instances = legacy->array()) {
            for (const Json& entry : *instances) {
                const Json::Array* tuple = entry.array();
                if (!tuple || tuple->empty()) continue;
                std::string instanceId;
                if (const std::string* value = std::get_if<std::string>(&(*tuple)[0].value)) instanceId = *value;
                else if (const double* number = std::get_if<double>(&(*tuple)[0].value)) instanceId = std::to_string(static_cast<long long>(*number));
                if (instanceId.empty() || worldId.rfind("wrld_", 0) != 0) continue;
                Json summary; summary.value = Json::Object{{"instanceId", Json{instanceId}}};
                if (tuple->size() > 1) (*std::get_if<Json::Object>(&summary.value))["n_users"] = (*tuple)[1];
                if (tuple->size() > 2) (*std::get_if<Json::Object>(&summary.value))["type"] = (*tuple)[2];
                ProfileField room{L"公開房間", publicRoomSummary(summary, roomCount), false};
                room.hyperlink = true; room.linkType = 5; room.linkId = worldId + ":" + instanceId;
                state.fields.push_back(std::move(room)); ++roomCount;
            }
        }
    }
    if (!roomCount) field(L"公開房間", L"目前沒有可公開列出的房間，或 VRChat API 未提供房間清單。");
    state.layoutDirty = true;
}

void openWorldInfoCard(const Json& world) {
    if (!registerProfileWindowClasses()) return;
    std::shared_ptr<ProfileWindowState> state = std::make_shared<ProfileWindowState>();
    state->entityKind = ProfileEntityKind::World;
    state->accountId = gCurrentUser.str("id");
    populateWorldCardFields(*state, world);
    auto* holder = new (std::nothrow) std::shared_ptr<ProfileWindowState>(state);
    if (!holder) return;
    HWND window = CreateWindowExW(WS_EX_APPWINDOW, L"VRCClassicProfileWindow", state->title.c_str(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VSCROLL | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 320, 630, gMain, nullptr, GetModuleHandleW(nullptr), holder);
    if (!window) { delete holder; return; }
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window, SW_SHOW); UpdateWindow(window);
    std::weak_ptr<ProfileWindowState> weak = state;
    if (gShowWorldImages) beginProfileImageDownload(weak, ProfileImageKind::Banner, state->bannerUrl);
}

void openGroupInfoCard(const std::string& groupId) {
    if (groupId.empty() || !registerProfileWindowClasses()) return;
    std::shared_ptr<ProfileWindowState> state = std::make_shared<ProfileWindowState>();
    state->entityKind = ProfileEntityKind::Group; state->entityId = groupId;
    state->accountId = gCurrentUser.str("id");
    state->title = L"群組資訊 - 正在載入…"; state->entityLoading = true;
    state->fields.push_back(ProfileField{L"群組資料", L"正在向 VRChat 取得群組資訊…", false});
    auto* holder = new (std::nothrow) std::shared_ptr<ProfileWindowState>(state);
    if (!holder) return;
    HWND window = CreateWindowExW(WS_EX_APPWINDOW, L"VRCClassicProfileWindow", state->title.c_str(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VSCROLL | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 320, 630, gMain, nullptr, GetModuleHandleW(nullptr), holder);
    if (!window) { delete holder; return; }
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window, SW_SHOW); UpdateWindow(window);
    const HWND targetWindow = window; std::weak_ptr<ProfileWindowState> weak = state;
    std::thread([targetWindow, weak, groupId]() {
        std::unique_ptr<ProfileEntityReady> ready(new (std::nothrow) ProfileEntityReady());
        if (!ready) return;
        ready->target = weak;
        try { ready->data = gApi.get(L"groups/" + utf8ToWide(groupId)); }
        catch (const std::exception& e) { ready->error = utf8ToWide(e.what()); }
        catch (...) { ready->error = L"取得群組詳細資訊時發生未預期錯誤"; }
        if (IsWindow(targetWindow) && PostMessageW(targetWindow, WM_APP_PROFILE_ENTITY_READY, 0, reinterpret_cast<LPARAM>(ready.get()))) ready.release();
    }).detach();
}

void openInstanceInfoCard(const std::string& location) {
    const size_t colon = location.find(':');
    if (colon == std::string::npos || colon == 0 || colon + 1 >= location.size() || location.rfind("wrld_", 0) != 0) {
        MessageBoxW(gMain, uiText(L"房間識別資料不完整；需要 worldId:instanceId，不能使用好友 userId。").c_str(), uiText(L"房間資訊").c_str(), MB_OK | MB_ICONWARNING);
        return;
    }
    const std::string worldId = location.substr(0, colon);
    const std::string instanceId = location.substr(colon + 1);
    if (!registerProfileWindowClasses()) return;
    auto state = std::make_shared<ProfileWindowState>();
    state->entityKind = ProfileEntityKind::Instance; state->entityId = location; state->currentWorldId = worldId;
    state->accountId = gCurrentUser.str("id"); state->title = L"房間資訊 - 正在載入…"; state->entityLoading = true;
    state->fields.push_back(ProfileField{L"房間資料", L"正在向 VRChat 取得房間與房主資訊…", false});
    auto* holder = new (std::nothrow) std::shared_ptr<ProfileWindowState>(state);
    if (!holder) return;
    HWND window = CreateWindowExW(WS_EX_APPWINDOW, L"VRCClassicProfileWindow", state->title.c_str(),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VSCROLL | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 320, 630, gMain, nullptr, GetModuleHandleW(nullptr), holder);
    if (!window) { delete holder; return; }
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window, SW_SHOW); UpdateWindow(window);
    const HWND targetWindow = window; std::weak_ptr<ProfileWindowState> weak = state;
    std::thread([targetWindow, weak, location, worldId, instanceId]() {
        std::unique_ptr<ProfileEntityReady> ready(new (std::nothrow) ProfileEntityReady());
        if (!ready) return;
        ready->target = weak;
        try {
            Json instance = gApi.get(L"instances/" + utf8ToWide(location));
            Json world;
            try { world = gApi.get(L"worlds/" + utf8ToWide(worldId)); } catch (...) {}
            Json owner;
            std::string ownerId = instance.str("ownerId");
            if (ownerId.empty()) ownerId = instance.str("creatorId");
            try {
                if (ownerId.rfind("grp_", 0) == 0) owner = gApi.get(L"groups/" + utf8ToWide(ownerId));
                else if (ownerId.rfind("usr_", 0) == 0) owner = gApi.get(L"users/" + utf8ToWide(ownerId));
            } catch (...) {}
            if (auto* object = std::get_if<Json::Object>(&instance.value)) {
                (*object)["_worldData"] = std::move(world);
                (*object)["_ownerData"] = std::move(owner);
                (*object)["_worldId"] = Json{worldId};
                (*object)["_instanceId"] = Json{instanceId};
            }
            ready->data = std::move(instance);
        } catch (const std::exception& e) { ready->error = utf8ToWide(e.what()); }
        catch (...) { ready->error = L"取得房間資訊時發生未預期錯誤"; }
        if (IsWindow(targetWindow) && PostMessageW(targetWindow, WM_APP_PROFILE_ENTITY_READY, 0, reinterpret_cast<LPARAM>(ready.get()))) ready.release();
    }).detach();
}

void showWorldFavoriteContextMenu(HWND hwnd, const std::shared_ptr<ProfileWindowState>& state, POINT screenPoint) {
    if (!state) return;
    const std::string worldId = !state->currentWorldId.empty() ? state->currentWorldId : state->entityId;
    if (worldId.rfind("wrld_", 0) != 0) return;
    std::vector<std::pair<std::string,std::wstring>> folders;
    std::string favoriteRecordId; std::vector<std::string> currentTags;
    try {
        Json groups = gApi.get(L"favorite/groups?type=world&n=100&offset=0");
        if (const Json::Array* values = findResponseArray(groups)) {
            for (const Json& group : *values) {
                const std::string name = group.str("name");
                if (name.rfind("worlds",0) != 0) continue;
                folders.push_back({name, jsonText(group,"displayName",utf8ToWide(name))});
            }
        }
        Json favorites = gApi.get(L"favorites?type=world&n=100&offset=0");
        if (const Json::Array* values = findResponseArray(favorites)) {
            for (const Json& favorite : *values) {
                if (favorite.str("favoriteId") != worldId) continue;
                favoriteRecordId = favorite.str("id");
                if (const Json* tagsValue = favorite.get("tags")) if (const Json::Array* tags = tagsValue->array()) {
                    for (const Json& value : *tags) if (const std::string* tag = std::get_if<std::string>(&value.value)) currentTags.push_back(*tag);
                }
                break;
            }
        }
    } catch (const std::exception& e) {
        MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"讀取世界收藏資料失敗").c_str(), MB_OK | MB_ICONERROR); return;
    }
    if (folders.empty()) for (int i=1;i<=4;++i) folders.push_back({"worlds"+std::to_string(i), L"世界收藏夾 "+std::to_wstring(i)});
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    if (!favoriteRecordId.empty()) {
        std::wstring current = L"目前收藏於：";
        for (const std::string& tag : currentTags) {
            auto it = std::find_if(folders.begin(), folders.end(), [&](const auto& f){ return f.first == tag; });
            if (current.back() != L'：') current += L"、";
            current += it == folders.end() ? utf8ToWide(tag) : it->second;
        }
        AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, current.c_str());
        AppendMenuW(menu, MF_STRING, 7901, uiText(L"取消收藏").c_str());
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    } else AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, uiText(L"尚未收藏此世界").c_str());
    for (size_t i=0; i<folders.size() && i<20; ++i) {
        const UINT id = 7910 + static_cast<UINT>(i);
        const bool already = std::find(currentTags.begin(), currentTags.end(), folders[i].first) != currentTags.end();
        std::wstring label = favoriteRecordId.empty() ? L"收藏至：" : L"移至：";
        label += folders[i].second;
        if (already) label += L"（目前）";
        AppendMenuW(menu, MF_STRING | (already ? MF_GRAYED : 0), id, label.c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 7902, uiText(L"複製世界 ID").c_str());
    applyPopupMenuTheme(menu);
    const UINT command = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD,
        screenPoint.x, screenPoint.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (command == 7902) { copyTextToClipboard(hwnd, utf8ToWide(worldId)); return; }
    if (!command) return;
    try {
        if (command == 7901) {
            if (!favoriteRecordId.empty()) gApi.del(L"favorites/" + utf8ToWide(favoriteRecordId));
            setStatus(L"已取消世界收藏。"); return;
        }
        if (command >= 7910 && command < 7910 + folders.size()) {
            const size_t index = command - 7910;
            const std::string body = "{\"type\":\"world\",\"favoriteId\":" + jsonEscape(worldId) + ",\"tags\":[" + jsonEscape(folders[index].first) + "]}";
            gApi.post(L"favorites", body);
            if (!favoriteRecordId.empty()) gApi.del(L"favorites/" + utf8ToWide(favoriteRecordId));
            setStatus(uiText(L"世界已收藏／移動至「") + folders[index].second + L"」。");
        }
    } catch (const std::exception& e) {
        MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"更新世界收藏失敗").c_str(), MB_OK | MB_ICONERROR);
    }
}

void showFavoriteAssetContextMenu(HWND hwnd, const Json& item, bool avatar, POINT screenPoint) {
    const std::string assetId = item.str("id");
    if (assetId.empty()) return;
    const std::string type = avatar ? "avatar" : "world";
    const std::wstring endpointType = avatar ? L"avatar" : L"world";
    const std::string recordId = item.str("favoriteRecordId");
    std::vector<std::pair<std::string, std::wstring>> folders;
    std::vector<std::string> tags;
    if (const Json* value = item.get("favoriteTags")) if (const Json::Array* array = value->array())
        for (const Json& tag : *array) if (const std::string* text = std::get_if<std::string>(&tag.value)) tags.push_back(*text);
    try {
        Json groups = gApi.get(L"favorite/groups?type=" + endpointType + L"&n=100&offset=0");
        if (const Json::Array* values = findResponseArray(groups)) for (const Json& group : *values) {
            const std::string name = group.str("name");
            if (name.rfind(avatar ? "avatars" : "worlds", 0) == 0)
                folders.push_back({name, jsonText(group, "displayName", utf8ToWide(name))});
        }
    } catch (const std::exception& e) {
        MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"讀取收藏夾失敗").c_str(), MB_OK | MB_ICONERROR); return;
    }
    if (folders.empty()) for (int i = 1; i <= 4; ++i)
        folders.push_back({(avatar ? "avatars" : "worlds") + std::to_string(i), (avatar ? L"Avatar 收藏夾 " : L"世界收藏夾 ") + std::to_wstring(i)});
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, recordId.empty() ? uiText(L"收藏紀錄：未附帶").c_str() : uiText(L"收藏管理").c_str());
    for (size_t i = 0; i < folders.size() && i < 20; ++i) {
        const bool current = std::find(tags.begin(), tags.end(), folders[i].first) != tags.end();
        std::wstring label = L"移至：" + folders[i].second + (current ? L"（目前）" : L"");
        AppendMenuW(menu, MF_STRING | (current ? MF_GRAYED : 0), IDM_FAVORITE_MOVE_BASE + static_cast<UINT>(i), label.c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_FAVORITE_SHARE, uiText(L"複製分享連結").c_str());
    AppendMenuW(menu, MF_STRING, IDM_FAVORITE_REMOVE, uiText(L"取消收藏…").c_str());
    applyPopupMenuTheme(menu);
    const UINT command = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, screenPoint.x, screenPoint.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (!command) return;
    if (command == IDM_FAVORITE_SHARE) {
        const std::wstring url = L"https://vrchat.com/home/" + endpointType + L"/" + utf8ToWide(assetId);
        copyTextToClipboard(hwnd, url); setStatus(L"分享連結已複製。"); return;
    }
    if (command == IDM_FAVORITE_REMOVE) {
        if (recordId.empty()) { MessageBoxW(hwnd, uiText(L"這筆資料沒有收藏紀錄 ID，無法安全取消收藏。請重新整理清單後再試。").c_str(), kAppName, MB_OK | MB_ICONWARNING); return; }
        const std::wstring prompt = L"確定要取消收藏「" + jsonText(item, "name", utf8ToWide(assetId)) + L"」嗎？";
        if (MessageBoxW(hwnd, prompt.c_str(), uiText(L"確認取消收藏").c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
        try {
            gApi.del(L"favorites/" + utf8ToWide(recordId));
            setStatus(avatar ? L"已取消 Avatar 收藏。" : L"已取消世界收藏。");
            gNextFavoriteGroupsRefreshAt = 0; loadView();
        } catch (const std::exception& e) { MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"取消收藏失敗").c_str(), MB_OK | MB_ICONERROR); }
        return;
    }
    if (command >= IDM_FAVORITE_MOVE_BASE && command < IDM_FAVORITE_MOVE_BASE + folders.size()) {
        const size_t index = command - IDM_FAVORITE_MOVE_BASE;
        if (recordId.empty()) { MessageBoxW(hwnd, uiText(L"這筆資料沒有收藏紀錄 ID，無法安全移動。請重新整理清單後再試。").c_str(), kAppName, MB_OK | MB_ICONWARNING); return; }
        const std::wstring prompt = L"確定將此項目移至「" + folders[index].second + L"」嗎？";
        if (MessageBoxW(hwnd, prompt.c_str(), uiText(L"確認移動收藏").c_str(), MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
        try {
            const std::string body = "{\"type\":" + jsonEscape(type) + ",\"favoriteId\":" + jsonEscape(assetId) + ",\"tags\":[" + jsonEscape(folders[index].first) + "]}";
            gApi.post(L"favorites", body);
            gApi.del(L"favorites/" + utf8ToWide(recordId));
            setStatus(uiText(L"已移動至「") + folders[index].second + L"」。");
            gNextFavoriteGroupsRefreshAt = 0; loadView();
        } catch (const std::exception& e) { MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"移動收藏失敗").c_str(), MB_OK | MB_ICONERROR); }
    }
}

void showUserFavoriteContextMenu(HWND hwnd, const Json& user, POINT screenPoint) {
    const std::string userId = user.str("id");
    if (userId.empty()) return;
    std::vector<std::pair<std::string,std::wstring>> folders;
    std::string favoriteRecordId;
    std::vector<std::string> currentTags;
    try {
        Json groups = gApi.get(L"favorite/groups?type=friend&n=100&offset=0");
        if (const Json::Array* values = findResponseArray(groups)) {
            for (const Json& group : *values) {
                const std::string name = group.str("name");
                if (name.rfind("friends", 0) == 0) folders.push_back({name, jsonText(group, "displayName", utf8ToWide(name))});
            }
        }
        Json favorites = gApi.get(L"favorites?type=friend&n=100&offset=0");
        if (const Json::Array* values = findResponseArray(favorites)) {
            for (const Json& favorite : *values) if (favorite.str("favoriteId") == userId) {
                favoriteRecordId = favorite.str("id");
                if (const Json* tagValue = favorite.get("tags")) if (const Json::Array* tags = tagValue->array())
                    for (const Json& tag : *tags) if (const std::string* value = std::get_if<std::string>(&tag.value)) currentTags.push_back(*value);
                break;
            }
        }
    } catch (const std::exception& e) {
        MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"讀取好友收藏資料失敗").c_str(), MB_OK | MB_ICONERROR); return;
    }
    if (folders.empty()) for (int i = 1; i <= 4; ++i) folders.push_back({"friends" + std::to_string(i), L"好友收藏夾 " + std::to_wstring(i)});
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    if (!favoriteRecordId.empty()) {
        std::wstring current = L"目前收藏於：";
        for (const std::string& tag : currentTags) {
            auto it = std::find_if(folders.begin(), folders.end(), [&](const auto& f) { return f.first == tag; });
            if (current.back() != L'：') current += L"、";
            current += it == folders.end() ? utf8ToWide(tag) : it->second;
        }
        AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, current.c_str());
        AppendMenuW(menu, MF_STRING, 7920, uiText(L"取消收藏").c_str());
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    } else AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, uiText(L"尚未收藏此好友").c_str());
    for (size_t i = 0; i < folders.size() && i < 20; ++i) {
        const bool already = std::find(currentTags.begin(), currentTags.end(), folders[i].first) != currentTags.end();
        std::wstring label = favoriteRecordId.empty() ? L"收藏至：" : L"移至：";
        label += folders[i].second; if (already) label += L"（目前）";
        AppendMenuW(menu, MF_STRING | (already ? MF_GRAYED : 0), 7930 + static_cast<UINT>(i), label.c_str());
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, 7950, uiText(L"複製使用者 ID").c_str());
    applyPopupMenuTheme(menu);
    const UINT command = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, screenPoint.x, screenPoint.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (command == 7950) { copyTextToClipboard(hwnd, utf8ToWide(userId)); return; }
    if (!command) return;
    try {
        if (command == 7920) {
            if (!favoriteRecordId.empty()) gApi.del(L"favorites/" + utf8ToWide(favoriteRecordId));
            setStatus(L"已取消好友收藏。");
        } else if (command >= 7930 && command < 7930 + folders.size()) {
            const size_t index = command - 7930;
            const std::string body = "{\"type\":\"friend\",\"favoriteId\":" + jsonEscape(userId) + ",\"tags\":[" + jsonEscape(folders[index].first) + "]}";
            gApi.post(L"favorites", body);
            if (!favoriteRecordId.empty()) gApi.del(L"favorites/" + utf8ToWide(favoriteRecordId));
            setStatus(uiText(L"好友已收藏／移動至「") + folders[index].second + L"」。");
        }
        gNextFavoriteGroupsRefreshAt = 0;
        if (!gCurrentUser.str("id").empty()) {
            const std::wstring search = (gView == ViewKind::Users || gView == ViewKind::Worlds) ? getText(gSearch) : L"";
            loadView(search);
        }
    } catch (const std::exception& e) {
        MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"更新好友收藏失敗").c_str(), MB_OK | MB_ICONERROR);
    }
}

void showUploadedAvatarContextMenu(HWND hwnd, const Json& avatar, POINT screenPoint) {
    const std::string id = avatar.str("id");
    if (id.empty()) return;
    HMENU menu = CreatePopupMenu(); if (!menu) return;
    AppendMenuW(menu, MF_STRING, IDM_AVATAR_PUBLIC, uiText(L"設定為公開…").c_str());
    AppendMenuW(menu, MF_STRING, IDM_AVATAR_PRIVATE, uiText(L"設定為私人…").c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_AVATAR_SHARE, uiText(L"複製分享連結").c_str());
    AppendMenuW(menu, MF_STRING, IDM_AVATAR_DELETE, uiText(L"刪除此 Avatar…").c_str());
    applyPopupMenuTheme(menu);
    const UINT command = TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, screenPoint.x, screenPoint.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (command == IDM_AVATAR_SHARE) {
        copyTextToClipboard(hwnd, L"https://vrchat.com/home/avatar/" + utf8ToWide(id));
        setStatus(L"Avatar 分享連結已複製。"); return;
    }
    if (command == IDM_AVATAR_PUBLIC || command == IDM_AVATAR_PRIVATE) {
        const std::wstring visibility = command == IDM_AVATAR_PUBLIC ? L"公開" : L"私人";
        const std::wstring prompt = L"確定將「" + jsonText(avatar, "name", utf8ToWide(id)) + L"」設定為" + visibility + L"嗎？";
        if (MessageBoxW(hwnd, prompt.c_str(), uiText(L"確認變更 Avatar 可見性").c_str(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
        try {
            const std::string body = std::string("{\"releaseStatus\":\"") + (command == IDM_AVATAR_PUBLIC ? "public" : "private") + "\"}";
            gApi.command(L"PUT", L"avatars/" + utf8ToWide(id), body);
            setStatus(L"Avatar 可見性已更新。"); loadView();
        } catch (const std::exception& e) { MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"更新 Avatar 失敗").c_str(), MB_OK | MB_ICONERROR); }
        return;
    }
    if (command == IDM_AVATAR_DELETE) {
        const std::wstring prompt = L"確定刪除 Avatar「" + jsonText(avatar, "name", utf8ToWide(id)) + L"」嗎？\n\n此操作會移除 Avatar，並可能刪除其關聯檔案，無法復原。";
        if (MessageBoxW(hwnd, prompt.c_str(), uiText(L"確認刪除 Avatar").c_str(), MB_YESNO | MB_ICONERROR | MB_DEFBUTTON2) != IDYES) return;
        try {
            gApi.del(L"avatars/" + utf8ToWide(id));
            setStatus(L"Avatar 已刪除。"); loadView();
        } catch (const std::exception& e) { MessageBoxW(hwnd, utf8ToWide(e.what()).c_str(), uiText(L"刪除 Avatar 失敗").c_str(), MB_OK | MB_ICONERROR); }
    }
}

void showDetail(const Json& item, ViewKind view) {
    std::wstring id = utf8ToWide(item.str("id"));
    if (id.empty()) return;
    if (view == ViewKind::Notifications) {
        const NotificationDisplay d = describeNotification(item);
        const Json details = notificationDetails(item);
        std::wstring info = L"通知類型：" + (d.title.empty() ? d.typeLabel : d.title) +
            L"\n寄件者：" + d.sender + L"\n時間：" + d.date + L"\n讀取狀態：" + d.readState +
            L"\n\n通知內容\n" + (d.body.empty() ? L"（沒有文字內容）" : d.body);
        const std::wstring worldName = jsonText(details, "worldName");
        const std::wstring groupName = jsonText(details, "groupName");
        const std::wstring inviteMessage = jsonText(details, "inviteMessage");
        const std::wstring requestMessage = jsonText(details, "requestMessage");
        const std::wstring responseMessage = jsonText(details, "responseMessage");
        const std::wstring location = jsonText(details, "location");
        if (!worldName.empty()) info += L"\n\n世界：" + worldName;
        if (!groupName.empty()) info += L"\n群組：" + groupName;
        if (!location.empty()) info += L"\n房間位置：" + location;
        if (!inviteMessage.empty()) info += L"\n\n邀請訊息：\n" + inviteMessage;
        if (!requestMessage.empty()) info += L"\n\n請求訊息：\n" + requestMessage;
        if (!responseMessage.empty()) info += L"\n\n回覆訊息：\n" + responseMessage;
        if (!d.target.empty()) info += L"\n\n目標連結：\n" + d.target;
        if (item.str("seen") != "true") startNotificationAction(IDM_NOTIFICATION_SEE, item);
        openInboxDetailWindow(d.title.empty() ? L"收件箱 — 詳細資訊" : d.title, info, item);
        return;
    }
    const std::string accountId = gCurrentUser.str("id");
    const std::string key = accountId + "|detail|" + std::to_string(static_cast<int>(view)) + "|" + wideToUtf8(id);
    UiResult cached{ResultKind::Detail};
    if (!accountId.empty() && readCachedResult(accountId, key, cached) && cached.kind == ResultKind::Detail) {
        cached.cacheKey = key;
        auto* immediate = new UiResult(cached);
        if (!PostMessageW(gMain, WM_APP_RESULT_APPLY, 0, reinterpret_cast<LPARAM>(immediate))) delete immediate;
        startBackgroundRefresh(accountId, key, gCurrentGeneration, [id, view, key]() {
            auto result = fetchDetailResult(id, view);
            result->cacheKey = key;
            return result;
        });
        return;
    }
    runAsync([id, view, accountId, key]() {
        auto result = fetchDetailResult(id, view);
        result->cacheKey = key;
        saveCachedResult(accountId, *result);
        postResult(result.release());
    });
}

void startUserAction(int actionCode) {
    const std::string userId = gContextUser.str("id");
    const std::wstring displayName = jsonText(gContextUser, "displayName", L"這位使用者");
    if (userId.empty()) return;
    if (actionCode == IDM_USER_UNFRIEND || actionCode == IDM_USER_BLOCK) {
        std::wstring prompt;
        if (gUiLanguage == 1) prompt = actionCode == IDM_USER_UNFRIEND
            ? L"「" + displayName + L"」をフレンドから削除しますか？" : L"「" + displayName + L"」をブロックしますか？";
        else if (gUiLanguage == 2) prompt = actionCode == IDM_USER_UNFRIEND
            ? L"'" + displayName + L"'님을 친구에서 삭제할까요?" : L"'" + displayName + L"'님을 차단할까요?";
        else if (gUiLanguage == 3) prompt = actionCode == IDM_USER_UNFRIEND
            ? L"Remove " + displayName + L" from your friends?" : L"Block " + displayName + L"?";
        else prompt = actionCode == IDM_USER_UNFRIEND
            ? L"確定要解除與「" + displayName + L"」的好友關係嗎？"
            : L"確定要將「" + displayName + L"」加入黑名單嗎？";
        if (MessageBoxW(gMain, prompt.c_str(), kAppName,
                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    if (actionCode == IDM_USER_UNFRIEND && !gShowUnfriendAction) return;
    if (actionCode == IDM_USER_BLOCK && !gShowBlockAction) return;
    const std::string myLocation = gCurrentUser.str("location");
    const bool oneWayInvite = actionCode == IDM_USER_REQUEST_INVITE || actionCode == IDM_USER_SEND_INVITE;
    runAsync([userId, displayName, actionCode, myLocation]() {
        switch (actionCode) {
        case IDM_USER_FRIEND_REQUEST:
            gApi.post(L"user/" + utf8ToWide(userId) + L"/friendRequest");
            break;
        case IDM_USER_REQUEST_INVITE:
            gApi.post(L"requestInvite/" + utf8ToWide(userId), "{}");
            break;
        case IDM_USER_SEND_INVITE:
            if (myLocation.rfind("wrld_", 0) != 0) throw std::runtime_error("你目前沒有可邀請對方加入的 VRChat 世界實例。");
            gApi.post(L"invite/" + utf8ToWide(userId), "{\"instanceId\":" + jsonEscape(myLocation) + "}");
            break;
        case IDM_USER_BOOP:
            gApi.post(L"users/" + utf8ToWide(userId) + L"/boop", "{}");
            break;
        case IDM_USER_UNFRIEND:
            gApi.del(L"auth/user/friends/" + utf8ToWide(userId));
            break;
        case IDM_USER_BLOCK:
            gApi.post(L"auth/user/playermoderations", "{\"moderated\":" + jsonEscape(userId) + ",\"type\":\"block\"}");
            break;
        default:
            return;
        }
        auto* r = new UiResult{ResultKind::UserAction};
        r->actionCode = actionCode;
        r->actionTargetId = userId;
        if (gUiLanguage == 1) {
            switch (actionCode) {
            case IDM_USER_FRIEND_REQUEST: r->message = L"「" + displayName + L"」にフレンド申請を送りました。"; break;
            case IDM_USER_REQUEST_INVITE: r->message = L"「" + displayName + L"」に招待リクエストを送りました。"; break;
            case IDM_USER_SEND_INVITE: r->message = L"「" + displayName + L"」をワールドに招待しました。"; break;
            case IDM_USER_BOOP: r->message = L"「" + displayName + L"」に Boop を送りました。"; break;
            case IDM_USER_UNFRIEND: r->message = L"「" + displayName + L"」をフレンドから削除しました。"; break;
            case IDM_USER_BLOCK: r->message = L"「" + displayName + L"」をブロックしました。"; break;
            }
        } else if (gUiLanguage == 2) {
            switch (actionCode) {
            case IDM_USER_FRIEND_REQUEST: r->message = L"'" + displayName + L"'님에게 친구 요청을 보냈습니다."; break;
            case IDM_USER_REQUEST_INVITE: r->message = L"'" + displayName + L"'님에게 초대 요청을 보냈습니다."; break;
            case IDM_USER_SEND_INVITE: r->message = L"'" + displayName + L"'님을 내 월드에 초대했습니다."; break;
            case IDM_USER_BOOP: r->message = L"'" + displayName + L"'님에게 콕찌르기를 보냈습니다."; break;
            case IDM_USER_UNFRIEND: r->message = L"'" + displayName + L"'님을 친구에서 삭제했습니다."; break;
            case IDM_USER_BLOCK: r->message = L"'" + displayName + L"'님을 차단했습니다."; break;
            }
        } else if (gUiLanguage == 3) {
            switch (actionCode) {
            case IDM_USER_FRIEND_REQUEST: r->message = L"Friend request sent to " + displayName + L"."; break;
            case IDM_USER_REQUEST_INVITE: r->message = L"Invite request sent to " + displayName + L"."; break;
            case IDM_USER_SEND_INVITE: r->message = L"Invited " + displayName + L" to your world."; break;
            case IDM_USER_BOOP: r->message = L"Sent a Boop to " + displayName + L"."; break;
            case IDM_USER_UNFRIEND: r->message = L"Removed " + displayName + L" from your friends."; break;
            case IDM_USER_BLOCK: r->message = L"Blocked " + displayName + L"."; break;
            }
        } else {
            switch (actionCode) {
            case IDM_USER_FRIEND_REQUEST: r->message = L"已送出好友邀請給「" + displayName + L"」。"; break;
            case IDM_USER_REQUEST_INVITE: r->message = L"已向「" + displayName + L"」請求邀請。"; break;
            case IDM_USER_SEND_INVITE: r->message = L"已向「" + displayName + L"」發送世界邀請。"; break;
            case IDM_USER_BOOP: r->message = L"已向「" + displayName + L"」送出 Boop。"; break;
            case IDM_USER_UNFRIEND: r->message = L"已解除與「" + displayName + L"」的好友關係。"; break;
            case IDM_USER_BLOCK: r->message = L"已將「" + displayName + L"」加入黑名單。"; break;
            }
        }
        postResult(r);
    }, false, oneWayInvite);
}

void startNotificationAction(int actionCode, const Json& item, const std::string& responseType, const std::string& responseData, int responseSlot, HWND previewWindow) {
    const std::string notificationId = item.str("id");
    if (notificationId.empty()) return;
    const bool v2 = item.str("apiVersion") == "2" || item.has("createdAt") || item.has("version");
    const std::string type = lowerAscii(item.str("type"));
    const Json details = notificationDetails(item);
    const std::wstring title = jsonText(item, "title", jsonText(item, "message", L"這則通知"));
    const std::string senderId = item.str("senderUserId");
    const std::string myLocation = gCurrentUser.str("location");
    if ((actionCode == IDM_NOTIFICATION_HIDE || actionCode == IDM_NOTIFICATION_REJECT) && !v2 &&
        (type == "friendrequest" || type == "friend-request")) {
        if (MessageBoxW(gMain, uiText(L"VRChat 舊式 API 以隱藏好友請求通知的方式處理拒絕。這會移除該請求通知；API 不會另傳送文字拒絕訊息。要繼續嗎？").c_str(), kAppName,
            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) return;
    }
    runAsync([notificationId, item, details, actionCode, responseType, responseData, responseSlot,
              v2, senderId, myLocation, title, type, previewWindow]() {
        switch (actionCode) {
        case IDM_NOTIFICATION_ACCEPT:
            if (v2) throw std::runtime_error("此為新式通知，請使用伺服器提供的回應選項。");
            gApi.command(L"PUT", L"auth/user/notifications/" + utf8ToWide(notificationId) + L"/accept");
            if (!senderId.empty()) saveFriendAddedTime(senderId);
            break;
        case IDM_NOTIFICATION_REJECT:
            if (v2) throw std::runtime_error("此為新式通知，請使用伺服器提供的回應選項。");
            gApi.command(L"PUT", L"auth/user/notifications/" + utf8ToWide(notificationId) + L"/hide");
            break;
        case IDM_NOTIFICATION_HIDE:
            if (v2) gApi.command(L"DELETE", L"notifications/" + utf8ToWide(notificationId));
            else gApi.command(L"PUT", L"auth/user/notifications/" + utf8ToWide(notificationId) + L"/hide");
            break;
        case IDM_NOTIFICATION_SEE:
            if (v2) gApi.command(L"POST", L"notifications/" + utf8ToWide(notificationId) + L"/see", "{}");
            else gApi.command(L"PUT", L"auth/user/notifications/" + utf8ToWide(notificationId) + L"/see");
            break;
        case IDM_NOTIFICATION_JOIN: {
            std::string worldId = details.str("worldId");
            std::string instanceId = details.str("instanceId");
            if (worldId.empty() && !details.str("location").empty()) {
                const std::string locationText = details.str("location");
                const size_t colon = locationText.find(':');
                if (colon != std::string::npos) { worldId = locationText.substr(0, colon); instanceId = locationText.substr(colon + 1); }
            }
            if (worldId.empty() || instanceId.empty()) throw std::runtime_error("通知沒有提供完整的 worldId／instanceId，無法直接加入。請開啟通知詳細資料確認。 ");
            const std::wstring location = utf8ToWide(worldId + ":" + instanceId);
            gApi.command(L"POST", L"invite/myself/to/" + location, "{}");
            if (!senderId.empty()) addFriendAffinity(senderId, 0.1, 1.0);
            break;
        }
        case IDM_NOTIFICATION_SEND_INVITE:
            if (senderId.empty()) throw std::runtime_error("通知沒有提供寄件者 ID。");
            if (myLocation.rfind("wrld_", 0) != 0) throw std::runtime_error("你目前沒有可發送邀請的世界實例。");
            gApi.command(L"POST", L"invite/" + utf8ToWide(senderId), "{\"instanceId\":" + jsonEscape(myLocation) + "}");
            break;
        case IDM_NOTIFICATION_RESPONSE: {
            if (!v2 || responseType.empty()) throw std::runtime_error("通知沒有可用的回應選項。");
            std::string body = "{\"responseType\":" + jsonEscape(responseType);
            if (!responseData.empty() && responseData != "null") body += ",\"responseData\":" + responseData;
            body += "}";
            gApi.command(L"POST", L"notifications/" + utf8ToWide(notificationId) + L"/respond", body);
            const std::string responseLower = lowerAscii(responseType);
            const bool positive = responseLower.find("accept") != std::string::npos ||
                responseLower.find("approve") != std::string::npos || responseLower.find("join") != std::string::npos ||
                responseLower.find("allow") != std::string::npos;
            if (positive && !senderId.empty() && (type.find("invite") != std::string::npos || type.find("request") != std::string::npos))
                addFriendAffinity(senderId, 0.1, 1.0);
            break;
        }
        case IDM_NOTIFICATION_LEGACY_RESPONSE: {
            if (responseSlot < 0 || responseSlot > 11) throw std::runtime_error("邀請回覆選項無效。");
            gApi.command(L"POST", L"invite/" + utf8ToWide(notificationId) + L"/response", "{\"responseSlot\":" + std::to_string(responseSlot) + "}");
            break;
        }
        default: return;
        }
        auto* r = new UiResult{ResultKind::NotificationAction};
        if (actionCode == IDM_NOTIFICATION_ACCEPT) r->message = L"已接受好友請求。";
        else if (actionCode == IDM_NOTIFICATION_REJECT) r->message = L"已拒絕／隱藏好友請求。";
        else if (actionCode == IDM_NOTIFICATION_HIDE) r->message = L"已隱藏／刪除通知。";
        else if (actionCode == IDM_NOTIFICATION_SEE) r->message = L"已將通知標記為已讀。";
        else if (actionCode == IDM_NOTIFICATION_JOIN) r->message = L"已送出加入邀請世界的請求。";
        else if (actionCode == IDM_NOTIFICATION_SEND_INVITE) r->message = L"已向通知寄件者發送世界邀請。";
        else r->message = L"已送出通知回應。";
        r->actionCode = actionCode;
        if ((actionCode == IDM_NOTIFICATION_ACCEPT || actionCode == IDM_NOTIFICATION_REJECT) && previewWindow)
            r->closeWindowOnSuccess = previewWindow;
        postResult(r);
    }, false, actionCode == IDM_NOTIFICATION_JOIN || actionCode == IDM_NOTIFICATION_SEND_INVITE);
}

HTREEITEM addTreeItem(const wchar_t* text, LPARAM data, HTREEITEM parent = TVI_ROOT) {
    const std::wstring localized = uiText(text);
    TVINSERTSTRUCTW t{}; t.hParent = parent; t.hInsertAfter = TVI_LAST; t.item.mask = TVIF_TEXT | TVIF_PARAM; t.item.pszText = const_cast<LPWSTR>(localized.c_str()); t.item.lParam = data; return TreeView_InsertItem(gTree, &t);
}
int favoriteCategoryIndex(ViewKind view) {
    if (view == ViewKind::FavoriteFriends) return 0;
    if (view == ViewKind::FavoriteWorlds) return 1;
    if (view == ViewKind::FavoriteAvatars) return 2;
    return -1;
}
std::string favoriteTypeForView(ViewKind view) {
    return view == ViewKind::FavoriteFriends ? "friend" : (view == ViewKind::FavoriteWorlds ? "world" : "avatar");
}
void clearFavoriteFolders(int categoryIndex = -1) {
    for (int i = 0; i < 3; ++i) {
        if (categoryIndex >= 0 && i != categoryIndex) continue;
        HTREEITEM parent = gFavoriteCategoryItems[i];
        if (parent) {
            HTREEITEM child = TreeView_GetChild(gTree, parent);
            while (child) {
                HTREEITEM next = TreeView_GetNextSibling(gTree, child);
                TreeView_DeleteItem(gTree, child);
                child = next;
            }
        }
    }
    // Keep the vector append-only while any category nodes exist: the TreeView
    // stores vector indices in LPARAM, so erasing one category would shift the
    // indices used by folders under the other two categories.
    if (categoryIndex < 0) gFavoriteFolders.clear();
}
void selectFavoriteFolder(size_t index) {
    if (index >= gFavoriteFolders.size()) return;
    const FavoriteFolder folder = gFavoriteFolders[index];
    gView = folder.view;
    if (gMain && IsWindow(gMain)) layout(gMain);
    setupColumnsForView(gView);
    gCurrentFavoriteGroupName = folder.name;
    gCurrentFavoriteGroupDisplayName = folder.displayName;
    gCurrentFavoriteGroupCount = folder.count;
    gCurrentPage = 0;
    gPageHasNext = folder.count > gPageSize;
    gPageTotalRecords = folder.count;
    gPageTotalPages = pageCountFor(folder.count, gPageSize);
    ShowWindow(gSortLabel, SW_HIDE); ShowWindow(gSort, SW_HIDE);
    ShowWindow(gMoveUp, SW_HIDE); ShowWindow(gMoveDown, SW_HIDE);
    updatePagingControls();
    loadView();
}
struct TreeRedrawUpdate {
    bool active = false;
    explicit TreeRedrawUpdate(bool enabled) {
        if (enabled && gTree) { active = true; SendMessageW(gTree, WM_SETREDRAW, FALSE, 0); }
    }
    ~TreeRedrawUpdate() {
        if (active && gTree) {
            SendMessageW(gTree, WM_SETREDRAW, TRUE, 0);
            RedrawWindow(gTree, nullptr, nullptr, RDW_INVALIDATE);
        }
    }
};
void handleFavoriteGroups(ViewKind view, const Json& json, bool preserveSelection) {
    TreeRedrawUpdate treeRedraw(preserveSelection);
    const int categoryIndex = favoriteCategoryIndex(view);
    if (categoryIndex < 0) return;
    clearFavoriteFolders(categoryIndex);
    const Json::Array* groups = findResponseArray(json);
    if (!groups) {
        setStatus(L"VRChat 收藏夾清單格式不正確。");
        return;
    }
    const size_t firstIndex = gFavoriteFolders.size();
    size_t addedCount = 0;
    for (const auto& item : *groups) {
        FavoriteFolder folder;
        folder.view = view;
        folder.type = favoriteTypeForView(view);
        folder.name = item.str("name");
        if (folder.name.empty()) continue;
        folder.displayName = jsonText(item, "displayName", utf8ToWide(folder.name));
        const std::string countText = item.str("numFavorites", "0");
        folder.count = std::max(0, _wtoi(utf8ToWide(countText).c_str()));
        gFavoriteFolders.push_back(folder);
        const std::wstring label = folder.displayName + L" (" + std::to_wstring(folder.count) + L")";
        const size_t index = gFavoriteFolders.size() - 1;
        addTreeItem(label.c_str(), kFavoriteFolderDataBase + static_cast<LPARAM>(index), gFavoriteCategoryItems[categoryIndex]);
        ++addedCount;
    }
    if (gFavoriteCategoryItems[categoryIndex]) TreeView_Expand(gTree, gFavoriteCategoryItems[categoryIndex], TVE_EXPAND);
    if (addedCount == 0) {
        gCurrentFavoriteGroupName.clear();
        gCurrentFavoriteGroupDisplayName.clear();
        gCurrentFavoriteGroupCount = 0;
        gPageTotalRecords = 0; gPageTotalPages = 0; gPageHasNext = false;
        clearRows(); updatePagingControls();
        setStatus(L"這個收藏類型目前沒有收藏夾。");
        return;
    }
    HTREEITEM targetItem = nullptr;
    size_t targetIndex = firstIndex;
    if (preserveSelection && !gCurrentFavoriteGroupName.empty()) {
        for (size_t i = firstIndex; i < gFavoriteFolders.size(); ++i) {
            if (gFavoriteFolders[i].name == gCurrentFavoriteGroupName) {
                targetIndex = i;
                HTREEITEM child = TreeView_GetChild(gTree, gFavoriteCategoryItems[categoryIndex]);
                while (child) {
                    TVITEMW item{}; item.mask = TVIF_PARAM; item.hItem = child;
                    if (TreeView_GetItem(gTree, &item) && item.lParam == kFavoriteFolderDataBase + static_cast<LPARAM>(i)) { targetItem = child; break; }
                    child = TreeView_GetNextSibling(gTree, child);
                }
                break;
            }
        }
    }
    if (!targetItem) targetItem = TreeView_GetChild(gTree, gFavoriteCategoryItems[categoryIndex]);
    gSuppressTreeSelection = true;
    if (targetItem) TreeView_SelectItem(gTree, targetItem);
    gSuppressTreeSelection = false;
    if (preserveSelection && targetIndex < gFavoriteFolders.size() && gFavoriteFolders[targetIndex].name == gCurrentFavoriteGroupName) {
        // Keep the existing page and folder selection; the refreshed group counts
        // are reflected in the tree label without triggering a second list load.
        return;
    }
    selectFavoriteFolder(targetIndex);
}
void setView(ViewKind view) {
    if (gCalendarPageActive) {
        gCalendarPageActive = false;
        if (gCalendarPage) ShowWindow(gCalendarPage, SW_HIDE);
    }
    if (gTcPageActive) {
        gTcPageActive = false;
        if (gTcPage) VRCClassicTC_ShowPage(gTcPage, FALSE);
    }
    // Returning from the embedded TC page must restore controls that were
    // intentionally hidden while TC occupied the content area.
    if (gList) ShowWindow(gList, SW_SHOW);
    if (gRefresh) ShowWindow(gRefresh, SW_SHOW);
    const bool canBatchPaint = gMain && IsWindow(gMain);
    if (canBatchPaint) { if (gList) SendMessageW(gList, WM_SETREDRAW, FALSE, 0); if (gTree) SendMessageW(gTree, WM_SETREDRAW, FALSE, 0); }
    saveCurrentColumnOrder();
    gView = view;
    setupColumnsForView(view);
    gCurrentPage = 0;
    gPageHasNext = false;
    gPageTotalPages = -1;
    gPageTotalRecords = -1;
    gPendingPageJump = false; gPendingJumpReturnPage = -1; gJumpReturnPage = -1;
    if (favoriteCategoryIndex(view) >= 0) {
        gCurrentFavoriteGroupName.clear();
        gCurrentFavoriteGroupDisplayName.clear();
        gCurrentFavoriteGroupCount = -1;
    }
    updatePagingControls();
    const bool isFriends = view == ViewKind::Friends || view == ViewKind::OnlineFriends || view == ViewKind::WebOnlineFriends;
    const bool isFriendLocations = view == ViewKind::FriendLocations;
    const bool isActivity = view == ViewKind::Activity;
    if (gList && IsWindow(gList)) {
        DWORD extended = ListView_GetExtendedListViewStyle(gList);
        if (isFriendLocations) extended &= ~LVS_EX_FULLROWSELECT;
        else extended |= LVS_EX_FULLROWSELECT;
        ListView_SetExtendedListViewStyle(gList, extended);
        ListView_SetBkColor(gList, VrcClassicGetThemePalette(gUiTheme).surface);
        ListView_SetTextBkColor(gList, VrcClassicGetThemePalette(gUiTheme).surface);
        ListView_SetTextColor(gList, VrcClassicGetThemePalette(gUiTheme).text);
        HWND header = ListView_GetHeader(gList);
    }
    ShowWindow(gSearch, (view != ViewKind::Overview) ? SW_SHOW : SW_HIDE);
    ShowWindow(gSearchClear, (view != ViewKind::Overview) ? SW_SHOW : SW_HIDE);
    ShowWindow(gSearchButton, (view != ViewKind::Overview) ? SW_SHOW : SW_HIDE);
    const bool isPrints = view == ViewKind::PrintsStickers;
    ShowWindow(gSortLabel, (isFriends || isFriendLocations || isActivity || isPrints) ? SW_SHOW : SW_HIDE);
    ShowWindow(gSort, (isFriends || isFriendLocations || isActivity || isPrints) ? SW_SHOW : SW_HIDE);
    if (gResourceUploadButton) ShowWindow(gResourceUploadButton, isPrints ? SW_SHOW : SW_HIDE);
    if (isPrints) {
        SetWindowTextW(gSortLabel, uiText(L"篩選：").c_str());
        SendMessageW(gSort, CB_RESETCONTENT, 0, 0);
        const std::vector<std::wstring> filters = {uiText(L"全部項目"),uiText(L"拍立得"),uiText(L"貼圖")};
        for (const auto& filter : filters) SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(filter.c_str()));
        SendMessageW(gSort, CB_SETCURSEL, gPrintStickerFilterMode.load(), 0);
    } else if (isActivity) {
        SetWindowTextW(gSortLabel, uiText(L"類型：").c_str());
        SendMessageW(gSort, CB_RESETCONTENT, 0, 0);
        const std::vector<std::wstring> filters = {uiText(L"全部活動"),uiText(L"上線／離線"),uiText(L"世界／房間"),uiText(L"社交狀態"),L"Avatar",uiText(L"顯示名稱")};
        for (const auto& filter : filters) SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(filter.c_str()));
        SendMessageW(gSort, CB_SETCURSEL, gActivityFilterMode, 0);
    } else {
        SetWindowTextW(gSortLabel, uiText(L"排序：").c_str());
        if (isFriendLocations) {
            SendMessageW(gSort, CB_RESETCONTENT, 0, 0);
            const std::vector<std::wstring> sortItems = {uiText(L"自訂順序"),uiText(L"名稱 A → Z"),uiText(L"狀態：線上優先"),uiText(L"位置 A → Z"),uiText(L"平台 A → Z"),uiText(L"房間名稱 A → Z"),uiText(L"房間好友數量 ↓"),uiText(L"平均親密值 ↓")};
            for (const auto& item : sortItems) SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
            SendMessageW(gSort, CB_SETCURSEL, 5 + gFriendLocationSortMode, 0);
        } else if (isFriends) {
            SendMessageW(gSort, CB_RESETCONTENT, 0, 0);
            const std::vector<std::wstring> friendSortItems = {uiText(L"自訂順序"),uiText(L"名稱 A → Z"),uiText(L"狀態：線上優先"),uiText(L"位置 A → Z"),uiText(L"平台 A → Z")};
            for (const auto& item : friendSortItems) SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
            SendMessageW(gSort, CB_SETCURSEL, gFriendSortMode, 0);
        }
    }
    const bool canReorder = view == ViewKind::Friends;
    ShowWindow(gMoveUp, canReorder ? SW_SHOW : SW_HIDE);
    ShowWindow(gMoveDown, canReorder ? SW_SHOW : SW_HIDE);
    if (gMain && IsWindow(gMain)) layout(gMain);
    loadView((view == ViewKind::Users || view == ViewKind::Worlds || view == ViewKind::UploadedAvatars || view == ViewKind::UploadedWorlds || view == ViewKind::PrintsStickers || view == ViewKind::FriendLocations) ? getText(gSearch) : L"");
    if (canBatchPaint) {
        if (gList) SendMessageW(gList, WM_SETREDRAW, TRUE, 0);
        if (gTree) SendMessageW(gTree, WM_SETREDRAW, TRUE, 0);
        if (gList) RedrawWindow(gList, nullptr, nullptr, RDW_INVALIDATE | RDW_NOERASE);
        if (gTree) RedrawWindow(gTree, nullptr, nullptr, RDW_INVALIDATE);
        // The parent owns only the exposed background; children repaint themselves.
        // Avoid RDW_ALLCHILDREN | RDW_UPDATENOW, which forced a visible full-window flash.
        RedrawWindow(gMain, nullptr, nullptr, RDW_INVALIDATE | RDW_NOCHILDREN | RDW_NOERASE);
    }
}
void layout(HWND hwnd) {
    RECT rc{}; GetClientRect(hwnd, &rc); int w = rc.right, h = rc.bottom;
    static int previousListRight = 0;
    int top = 0;
    MoveWindow(gUser, 8, 8, 190, 180, FALSE); MoveWindow(gPass, 206, 8, 180, 24, FALSE);
    MoveWindow(gRememberAccount, 394, 8, 92, 24, FALSE); MoveWindow(gRememberPassword, 490, 8, 124, 24, FALSE);
    MoveWindow(gLogin, 620, 8, 108, 24, FALSE);
    MoveWindow(gSignalIndicator, 8, 10, 18, 18, FALSE);
    MoveWindow(gAccount, 30, 8, 738, 24, FALSE);
    MoveWindow(gOtpLabel, 8, 8, 145, 24, FALSE); MoveWindow(gOtpCode, 158, 8, 250, 24, FALSE);
    MoveWindow(gOtpVerify, 416, 8, 78, 24, FALSE); MoveWindow(gOtpCancel, 502, 8, 78, 24, FALSE);
    MoveWindow(gSearch, 8, 40, std::max(120, w - 420), 24, FALSE);
    MoveWindow(gSearchClear, std::max(140, w - 402), 40, 24, 24, FALSE);
    MoveWindow(gSearchButton, std::max(168, w - 374), 40, 78, 24, FALSE);
    MoveWindow(gRefresh, std::max(250, w - 290), 40, 90, 24, FALSE);
    MoveWindow(gResourceUploadButton, std::max(345, w - 194), 40, 88, 24, FALSE);
    MoveWindow(gSortLabel, 8, 72, 48, 24, FALSE);
    MoveWindow(gSort, 58, 72, 145, 200, FALSE);
    MoveWindow(gMoveUp, 210, 72, 64, 24, FALSE);
    MoveWindow(gMoveDown, 280, 72, 64, 24, FALSE);
    MoveWindow(gPageSizeLabel, 350, 72, 42, 24, FALSE);
    MoveWindow(gPageSizeCombo, 394, 72, 78, 180, FALSE);
    MoveWindow(gPagePrevious, 478, 72, 64, 24, FALSE);
    MoveWindow(gPageNext, 546, 72, 64, 24, FALSE);
    MoveWindow(gPageLabel, 614, 72, 112, 24, FALSE);
    MoveWindow(gPageJumpEdit, 730, 72, 42, 24, FALSE);
    MoveWindow(gPageJumpButton, 778, 72, 52, 24, FALSE);
    MoveWindow(gPageJumpBackButton, 834, 72, 92, 24, FALSE);
    top = 104;
    const bool showOverviewBanner = (gView == ViewKind::Overview && !gOverviewBannerUrl.empty() && w >= 760);
    MoveWindow(gTree, 8, top, 175, std::max(80, h - top - 27), FALSE);
    const int fullListW = std::max(100, w - 199);
    int bannerW = 0;
    if (showOverviewBanner) {
        // Keep the preview close to the source image's aspect ratio instead of
        // forcing every account banner into an overly wide fixed panel.
        int aspectWidth = 180;
        if (gOverviewBannerBitmap && gOverviewBannerBitmap->GetHeight() > 0) {
            const double ratio = static_cast<double>(gOverviewBannerBitmap->GetWidth()) /
                static_cast<double>(gOverviewBannerBitmap->GetHeight());
            aspectWidth = static_cast<int>(std::lround(118.0 * ratio));
        }
        bannerW = (std::max)(128, (std::min)(248, aspectWidth));
        bannerW = (std::min)(bannerW, (std::max)(128, fullListW / 2));
    }
    const int listW = showOverviewBanner ? (std::max)(100, fullListW - bannerW - 12) : fullListW;
    const int listH = std::max(80, h - top - 27);
    if (gView == ViewKind::Overview && gList && !gColumnDefs.empty()) {
        const int nameWidth = (std::min)(170, (std::max)(132, listW / 3));
        ListView_SetColumnWidth(gList, 0, nameWidth);
        if (gColumnDefs.size() > 1) ListView_SetColumnWidth(gList, 1, (std::max)(180, listW - nameWidth - 28));
    }
    if (gOverviewBannerControl) {
        ShowWindow(gOverviewBannerControl, showOverviewBanner ? SW_SHOW : SW_HIDE);
        if (showOverviewBanner) MoveWindow(gOverviewBannerControl, 191 + listW + 12, top, bannerW, 118, FALSE);
    }
    MoveWindow(gList, 191, top, listW, listH, FALSE);
    const int currentListRight = 191 + listW;
    // When the overview banner narrows the list, the strip formerly occupied by
    // the list becomes parent background. Explicitly invalidate it so stale list
    // pixels can never remain below or beside the banner.
    if (previousListRight > currentListRight) {
        RECT exposed{currentListRight, top, previousListRight, top + listH};
        InvalidateRect(hwnd, &exposed, TRUE);
    }
    previousListRight = currentListRight;
    if (showOverviewBanner) {
        RECT belowBanner{191 + listW + 12, top + 118, w, top + listH};
        if (belowBanner.left < belowBanner.right && belowBanner.top < belowBanner.bottom)
            InvalidateRect(hwnd, &belowBanner, TRUE);
    }
    if (gOverviewBannerControl) InvalidateRect(gOverviewBannerControl, nullptr, FALSE);
    if (gList) InvalidateRect(gList, nullptr, FALSE);
    const int panelW = std::min(420, std::max(280, listW - 24));
    const int panelH = 164;
    MoveWindow(gTransferPanel, 191 + (listW - panelW) / 2, top + (listH - panelH) / 2, panelW, panelH, FALSE);

    // TC is an in-window page. Its UI is compiled into VRCClassic.exe and hosted
    // in the same content region as the ListView; no helper process is created.
    const bool showTc = gTcPageActive && gTcPage && IsWindow(gTcPage);
    const bool showCalendar = gCalendarPageActive && gCalendarPage && IsWindow(gCalendarPage);
    HWND normalPageControls[] = { gSearch, gSearchClear, gSearchButton, gRefresh,
        gResourceUploadButton, gSortLabel, gSort, gMoveUp, gMoveDown,
        gPageSizeLabel, gPageSizeCombo, gPagePrevious, gPageNext, gPageLabel,
        gPageJumpEdit, gPageJumpButton, gPageJumpBackButton, gList,
        gOverviewBannerControl, gTransferPanel };
    if (showTc || showCalendar) {
        for (HWND control : normalPageControls) {
            if (control && IsWindow(control)) ShowWindow(control, SW_HIDE);
        }
    }
    if (gTcPage) {
        VRCClassicTC_ResizePage(gTcPage, 191, 40, (std::max)(120, w - 199), (std::max)(100, h - 67));
        VRCClassicTC_ShowPage(gTcPage, showTc ? TRUE : FALSE);
    }
    if (gCalendarPage) {
        MoveWindow(gCalendarPage, 191, 40, (std::max)(120, w - 199), (std::max)(100, h - 67), FALSE);
        ShowWindow(gCalendarPage, showCalendar ? SW_SHOW : SW_HIDE);
        if (showCalendar) InvalidateRect(gCalendarPage, nullptr, TRUE);
    }
    SendMessageW(gStatus, WM_SIZE, 0, 0);
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_NOERASE);
}

void drawWaveMark(HDC dc, int x, int y, bool toRight, COLORREF color) {
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    for (int radius = 8; radius <= 20; radius += 6) {
        POINT pts[5];
        const int dir = toRight ? 1 : -1;
        pts[0] = {x - dir * radius / 3, y - radius};
        pts[1] = {x + dir * radius / 3, y - radius / 2};
        pts[2] = {x + dir * radius / 2, y};
        pts[3] = {x + dir * radius / 3, y + radius / 2};
        pts[4] = {x - dir * radius / 3, y + radius};
        Polyline(dc, pts, 5);
    }
    SelectObject(dc, oldPen); DeleteObject(pen);
}
POINT rotateHourglassPoint(int x, int y, int cx, int cy, double degrees) {
    const double radians = degrees * 3.14159265358979323846 / 180.0;
    const double cs = cos(radians), sn = sin(radians);
    POINT p{};
    p.x = cx + static_cast<LONG>(std::lround(x * cs - y * sn));
    p.y = cy + static_cast<LONG>(std::lround(x * sn + y * cs));
    return p;
}
void drawHourglassPolygon(HDC dc, int cx, int cy, double angle, const POINT* local, int count, COLORREF fillColor, COLORREF outlineColor) {
    std::vector<POINT> points; points.reserve(static_cast<size_t>(count));
    for (int i = 0; i < count; ++i) points.push_back(rotateHourglassPoint(local[i].x, local[i].y, cx, cy, angle));
    HPEN pen = CreatePen(PS_SOLID, 1, outlineColor);
    HBRUSH brush = CreateSolidBrush(fillColor);
    HGDIOBJ oldPen = SelectObject(dc, pen), oldBrush = SelectObject(dc, brush);
    Polygon(dc, points.data(), count);
    SelectObject(dc, oldPen); SelectObject(dc, oldBrush);
    DeleteObject(pen); DeleteObject(brush);
}
void drawHourglassFrame(HDC dc, int cx, int cy, unsigned frame) {
    // Compact 5x7 pixel-art hourglass, enlarged only to 10x14 screen pixels.
    // The small raster intentionally keeps the classic low-resolution look.
    // Frame 0: upper bulb full; frame 1: lower bulb full; frame 2: sideways;
    // frame 3: tilted. Sand uses a separate warm pixel color.
    static const char* upper[7] = {
        "#####", "#SSS#", ".#S#.", "..S..", ".#.#.", "#...#", "#####"
    };
    static const char* lower[7] = {
        "#####", "#...#", ".#.#.", "..S..", ".#S#.", "#SSS#", "#####"
    };
    const char* const* pattern = (frame % 4 == 1) ? lower : upper;
    const double angle = (frame % 4 == 2) ? 90.0 : ((frame % 4 == 3) ? 45.0 : 0.0);
    const double radians = angle * 3.14159265358979323846 / 180.0;
    const double cs = cos(radians), sn = sin(radians);
    constexpr int pixel = 2;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    const bool themed = VrcClassicIsCustomTheme(gUiTheme);
    HBRUSH outlineBrush = CreateSolidBrush(themed ? palette.border : RGB(45, 48, 52));
    HBRUSH sandBrush = CreateSolidBrush(themed ? palette.header : RGB(218, 167, 66));
    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
            const char ch = pattern[row][col];
            if (ch == '.') continue;
            const double lx = (col - 2.0) * pixel;
            const double ly = (row - 3.0) * pixel;
            const int x = cx + static_cast<int>(std::lround(lx * cs - ly * sn)) - pixel / 2;
            const int y = cy + static_cast<int>(std::lround(lx * sn + ly * cs)) - pixel / 2;
            RECT dot{x, y, x + pixel, y + pixel};
            FillRect(dc, &dot, ch == 'S' ? sandBrush : outlineBrush);
        }
    }
    DeleteObject(outlineBrush);
    DeleteObject(sandBrush);
}
LRESULT CALLBACK TransferPanelProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_TIMER:
        if (wp == 1) { ++gTransferFrame; InvalidateRect(hwnd, nullptr, FALSE); return 0; }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps{}; HDC target = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        const int w = rc.right - rc.left, h = rc.bottom - rc.top;
        HDC dc = CreateCompatibleDC(target);
        HBITMAP bitmap = CreateCompatibleBitmap(target, std::max(1, w), std::max(1, h));
        HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
        const VrcThemePalette transferPalette = VrcClassicGetThemePalette(gUiTheme);
        const bool themed = VrcClassicIsCustomTheme(gUiTheme);
        HBRUSH face = CreateSolidBrush(themed ? transferPalette.surface : GetSysColor(COLOR_BTNFACE));
        FillRect(dc, &rc, face); DeleteObject(face);
        if (themed) {
            HPEN edge = CreatePen(PS_SOLID, 1, transferPalette.border);
            HGDIOBJ oldEdge = SelectObject(dc, edge);
            HGDIOBJ oldFill = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, 10, 10);
            SelectObject(dc, oldFill); SelectObject(dc, oldEdge); DeleteObject(edge);
        } else {
            DrawEdge(dc, &rc, EDGE_RAISED, BF_RECT);
        }
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, themed ? transferPalette.headerText : GetSysColor(COLOR_BTNTEXT));
        HFONT title = CreateFontW(-15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            gUiLanguage == 2 ? HANGUL_CHARSET : DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, gUiFontFace.c_str());
        HGDIOBJ oldFont = SelectObject(dc, title);
        RECT tr{12, 9, w - 12, 31}; { const std::wstring text = uiText(L"VRC Classic — 網路資料傳輸"); DrawTextW(dc, text.c_str(), -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE); }
        SelectObject(dc, oldFont); DeleteObject(title);
        const TransferPhase phase = gTransferPhase;
        // Use the original Windows 98 endpoint pictograms in WindowsUI. In
        // VALENTINE, use rose-duotone versions of those same pixel-art assets.
        if (gUiTheme == VRC_THEME_VALENTINE && gValentineTransferComputerBitmap &&
            gValentineTransferComputerBitmap->GetLastStatus() == Gdiplus::Ok) {
            Gdiplus::Graphics themedGraphics(dc);
            themedGraphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            themedGraphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            themedGraphics.DrawImage(gValentineTransferComputerBitmap.get(), Gdiplus::Rect(34, 51, 48, 48));
        } else if (gComputerIcon) {
            DrawIconEx(dc, 34, 51, gComputerIcon, 44, 44, 0, nullptr, DI_NORMAL);
        } else {
            const COLORREF outline = RGB(55,55,55), shell = RGB(216,214,204), screenColor = RGB(13,48,58);
            HPEN p = CreatePen(PS_SOLID, 1, outline); HGDIOBJ op = SelectObject(dc,p);
            HBRUSH b = CreateSolidBrush(shell); HGDIOBJ ob = SelectObject(dc,b);
            Rectangle(dc,25,48,105,106); SelectObject(dc,ob); DeleteObject(b);
            b = CreateSolidBrush(screenColor); ob = SelectObject(dc,b); Rectangle(dc,32,55,98,94);
            SelectObject(dc,ob); DeleteObject(b);
            MoveToEx(dc,65,106,nullptr); LineTo(dc,65,114); LineTo(dc,52,117);
            MoveToEx(dc,65,114,nullptr); LineTo(dc,79,117); MoveToEx(dc,45,118,nullptr); LineTo(dc,85,118);
            SelectObject(dc,op); DeleteObject(p);
        }
        if (gUiTheme == VRC_THEME_VALENTINE && gValentineTransferServerBitmap &&
            gValentineTransferServerBitmap->GetLastStatus() == Gdiplus::Ok) {
            Gdiplus::Graphics themedGraphics(dc);
            themedGraphics.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
            themedGraphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
            themedGraphics.DrawImage(gValentineTransferServerBitmap.get(), Gdiplus::Rect(w - 86, 51, 48, 48));
        } else if (gServerIcon) {
            DrawIconEx(dc, w - 82, 51, gServerIcon, 40, 40, 0, nullptr, DI_NORMAL);
        } else {
            const COLORREF outline = RGB(55,55,55), shell = RGB(220,222,224);
            HPEN p = CreatePen(PS_SOLID, 1, outline); HGDIOBJ op = SelectObject(dc,p);
            HBRUSH b = CreateSolidBrush(shell); HGDIOBJ ob = SelectObject(dc,b);
            Rectangle(dc,w-102,45,w-35,121); SelectObject(dc,ob); DeleteObject(b);
            for (int row=0; row<3; ++row) { int y=51+row*22; Rectangle(dc,w-94,y,w-43,y+17); MoveToEx(dc,w-87,y+8,nullptr); LineTo(dc,w-59,y+8); }
            SelectObject(dc,op); DeleteObject(p);
        }
        const DWORD phaseElapsed = GetTickCount() - gTransferPhaseTick;
        const unsigned hourglassFrame = static_cast<unsigned>((phaseElapsed / 800) % 4);
        // The computer-side hourglass is reserved for operations whose result is
        // expected to require longer local processing (large pages only).
        if (phase == TransferPhase::Applying && gTransferLongLocalWait && phaseElapsed >= 300) {
            drawHourglassFrame(dc, 86, 78, hourglassFrame);
        } else if (phase == TransferPhase::Waiting && !gTransferOneWayRequest) {
            // A one-way invite/request must not depict the server as processing
            // a reply or preparing a packet back to this computer.
            drawHourglassFrame(dc, w - 62, 78, hourglassFrame);
        }
        HBRUSH statusLed = CreateSolidBrush((gTransferFrame / 2) % 2 ? RGB(88,190,104) : RGB(60,145,80));
        HGDIOBJ oldStatusBrush = SelectObject(dc, statusLed);
        Ellipse(dc, w - 47, 105, w - 40, 112);
        SelectObject(dc, oldStatusBrush); DeleteObject(statusLed);

        // Radio packets follow the request lifecycle: computer -> server,
        // server-side hourglass while processing, then server -> computer.
        const int span = std::max(80, w - 260);
        const unsigned travelFrame = std::min(5u, static_cast<unsigned>(phaseElapsed / 75));
        if (phase == TransferPhase::Sending) {
            drawWaveMark(dc, 83, 75, true, themed ? transferPalette.header : RGB(30,120,170));
            const int x = 112 + static_cast<int>(travelFrame) * span / 5;
            HBRUSH packet = CreateSolidBrush(themed ? transferPalette.borderHighlight : RGB(40,145,205)); HGDIOBJ old = SelectObject(dc,packet);
            Ellipse(dc,x-5,70,x+5,80); SelectObject(dc,old); DeleteObject(packet);
        } else if (phase == TransferPhase::Receiving) {
            drawWaveMark(dc, w - 91, 75, false, themed ? transferPalette.header : RGB(30,120,170));
            const int x = (w - 112) - static_cast<int>(travelFrame) * span / 5;
            HBRUSH packet = CreateSolidBrush(themed ? transferPalette.borderHighlight : RGB(40,145,205)); HGDIOBJ old = SelectObject(dc,packet);
            Ellipse(dc,x-5,70,x+5,80); SelectObject(dc,old); DeleteObject(packet);
        }
        HFONT labelFont = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            gUiLanguage == 2 ? HANGUL_CHARSET : DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, gUiFontFace.c_str());
        oldFont = SelectObject(dc, labelFont);
        SetTextColor(dc, themed ? transferPalette.text : RGB(25, 60, 85));
        RECT pc{20, 123, 112, 142}; { const std::wstring text = uiText(L"本機電腦"); DrawTextW(dc, text.c_str(), -1, &pc, DT_CENTER | DT_VCENTER | DT_SINGLELINE); }
        RECT srv{w - 115, 123, w - 20, 142}; { const std::wstring text = uiText(L"VRChat 伺服器"); DrawTextW(dc, text.c_str(), -1, &srv, DT_CENTER | DT_VCENTER | DT_SINGLELINE); }
        RECT caption{116, 112, w - 116, 147};
        const wchar_t* messageKey = phase == TransferPhase::Preparing ? L"電腦正在整理請求……" :
            (phase == TransferPhase::Sending ? L"電腦正在傳送請求……" :
            (phase == TransferPhase::Waiting ? (gTransferOneWayRequest ? L"單向請求已送出，正在完成本機操作……" : L"伺服器處理中，請稍候……") :
            (phase == TransferPhase::Receiving ? L"正在接收伺服器回傳資料……" : (gTransferOneWayRequest ? L"電腦正在更新畫面……" : L"電腦正在整理回傳資料……"))));
        const std::wstring message = uiText(messageKey);
        DrawTextW(dc, message.c_str(), -1, &caption, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
        SelectObject(dc, oldFont); DeleteObject(labelFont);
        BitBlt(target, 0, 0, w, h, dc, 0, 0, SRCCOPY);
        SelectObject(dc, oldBitmap); DeleteObject(bitmap); DeleteDC(dc);
        EndPaint(hwnd, &ps); return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
void setTransferPanelVisible(bool visible) {
    if (!gTransferPanel) return;
    if (visible) {
        gTransferFrame = 0;
        gTransferPhase = TransferPhase::Preparing;
        gTransferPhaseTick = GetTickCount();
        gTransferResultReady = false;
        SetTimer(gTransferPanel, 1, 120, nullptr);
        SetTimer(gMain, IDT_TRANSFER_FLOW, 50, nullptr);
        ShowWindow(gTransferPanel, SW_SHOWNA);
        SetWindowPos(gTransferPanel, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOACTIVATE);
        InvalidateRect(gTransferPanel, nullptr, TRUE);
        UpdateWindow(gTransferPanel);
    } else {
        KillTimer(gTransferPanel, 1);
        ShowWindow(gTransferPanel, SW_HIDE);
    }
}

constexpr int IDC_PROXY_MODE = 6100;
constexpr int IDC_PROXY_SERVER = 6101;
constexpr int IDC_PROXY_BYPASS = 6102;
constexpr int IDC_PROXY_USERNAME = 6103;
constexpr int IDC_PROXY_PASSWORD = 6104;
constexpr int IDC_PROXY_SAVE = 6105;
constexpr int IDC_PROXY_CANCEL = 6106;
HWND gProxyDialog = nullptr;
HWND gProxyModeControl = nullptr, gProxyServerControl = nullptr, gProxyBypassControl = nullptr;
HWND gProxyUsernameControl = nullptr, gProxyPasswordControl = nullptr;

constexpr int IDC_SOUND_MODE_BASE = 5000;
constexpr int IDC_SOUND_PATH_BASE = 5100;
constexpr int IDC_SOUND_BROWSE_BASE = 5200;
constexpr int IDC_SOUND_SAVE = 5300;
constexpr int IDC_SOUND_CANCEL = 5301;
void refreshProxyDialogControls() {
    if (!gProxyModeControl) return;
    const int mode = static_cast<int>(SendMessageW(gProxyModeControl, CB_GETCURSEL, 0, 0));
    const bool manual = mode == static_cast<int>(HttpProxyMode::Manual);
    const bool useProxy = mode != static_cast<int>(HttpProxyMode::Direct);
    if (gProxyServerControl) EnableWindow(gProxyServerControl, manual);
    if (gProxyBypassControl) EnableWindow(gProxyBypassControl, manual);
    if (gProxyUsernameControl) EnableWindow(gProxyUsernameControl, useProxy);
    if (gProxyPasswordControl) EnableWindow(gProxyPasswordControl, useProxy);
}

bool normalizeManualProxyEndpoint(std::wstring value, std::wstring& normalized) {
    auto trim = [](std::wstring& text) {
        while (!text.empty() && iswspace(text.front())) text.erase(text.begin());
        while (!text.empty() && iswspace(text.back())) text.pop_back();
    };
    trim(value);
    if (value.compare(0, 7, L"http://") == 0) value.erase(0, 7);
    else if (value.compare(0, 8, L"https://") == 0) return false; // Win7 WinHTTP path expects an HTTP (CERN) proxy.
    trim(value);
    if (value.empty() || value.find_first_of(L"/\\;?#\r\n\t ") != std::wstring::npos || value.find(L';') != std::wstring::npos)
        return false;
    normalized = value;
    return true;
}

LRESULT CALLBACK ProxySettingsProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        const HttpProxySettings settings = httpProxySettingsSnapshot();
        CreateWindowW(L"STATIC", uiText(L"連線方式：").c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
            20, 18, 130, 24, hwnd, nullptr, nullptr, nullptr);
        gProxyModeControl = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
            170, 18, 360, 180, hwnd, reinterpret_cast<HMENU>(IDC_PROXY_MODE), nullptr, nullptr);
        { const std::wstring text = uiText(L"直接連線（不使用 Proxy）"); SendMessageW(gProxyModeControl, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())); }
        { const std::wstring text = uiText(L"使用 Windows WinHTTP 系統 Proxy"); SendMessageW(gProxyModeControl, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())); }
        { const std::wstring text = uiText(L"手動 HTTP Proxy（同時轉送 HTTPS）"); SendMessageW(gProxyModeControl, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())); }
        SendMessageW(gProxyModeControl, CB_SETCURSEL, static_cast<WPARAM>(settings.mode), 0);

        auto label = [&](const wchar_t* text, int y) {
            const std::wstring localized = uiText(text);
            HWND control = CreateWindowW(L"STATIC", localized.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
                20, y, 140, 24, hwnd, nullptr, nullptr, nullptr);
            if (gFont) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
        };
        label(L"Proxy 位址：", 58);
        gProxyServerControl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", settings.server.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 170, 58, 360, 24, hwnd,
            reinterpret_cast<HMENU>(IDC_PROXY_SERVER), nullptr, nullptr);
        label(L"略過 Proxy 的主機：", 94);
        gProxyBypassControl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", settings.bypass.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 170, 94, 360, 24, hwnd,
            reinterpret_cast<HMENU>(IDC_PROXY_BYPASS), nullptr, nullptr);
        label(L"Proxy 使用者名稱：", 130);
        gProxyUsernameControl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", settings.username.c_str(),
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 170, 130, 360, 24, hwnd,
            reinterpret_cast<HMENU>(IDC_PROXY_USERNAME), nullptr, nullptr);
        label(L"Proxy 密碼：", 166);
        gProxyPasswordControl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | ES_PASSWORD, 170, 166, 360, 24, hwnd,
            reinterpret_cast<HMENU>(IDC_PROXY_PASSWORD), nullptr, nullptr);
        const std::wstring proxyHelp = uiText(L"手動位址可填 proxy.example.com:8080 或 http://proxy.example.com:8080。HTTPS 網址也會經由此 HTTP Proxy 的 CONNECT 通道傳送。\r\n系統 Proxy 使用 Windows WinHTTP 設定（可用 netsh winhttp show proxy 檢查），不會自動讀取 IE 個人 Proxy。\r\n密碼保存在 Windows 認證管理員；清空使用者名稱可移除已保存的 Proxy 認證。");
        HWND note = CreateWindowW(L"STATIC", proxyHelp.c_str(),
            WS_CHILD | WS_VISIBLE | SS_LEFT, 20, 207, 560, 64, hwnd, nullptr, nullptr, nullptr);
        if (gFont) {
            SendMessageW(gProxyModeControl, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            SendMessageW(gProxyServerControl, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            SendMessageW(gProxyBypassControl, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            SendMessageW(gProxyUsernameControl, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            SendMessageW(gProxyPasswordControl, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            SendMessageW(note, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
        }
        HWND save = CreateWindowW(L"BUTTON", uiText(L"確定").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            394, 286, 80, 28, hwnd, reinterpret_cast<HMENU>(IDC_PROXY_SAVE), nullptr, nullptr);
        HWND cancel = CreateWindowW(L"BUTTON", uiText(L"取消").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            484, 286, 80, 28, hwnd, reinterpret_cast<HMENU>(IDC_PROXY_CANCEL), nullptr, nullptr);
        if (gFont) { SendMessageW(save, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); SendMessageW(cancel, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); }
        refreshProxyDialogControls();
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        if (id == IDC_PROXY_MODE && HIWORD(wp) == CBN_SELCHANGE) { refreshProxyDialogControls(); return 0; }
        if (id == IDC_PROXY_SAVE) {
            const int selected = static_cast<int>(SendMessageW(gProxyModeControl, CB_GETCURSEL, 0, 0));
            if (selected < 0 || selected > 2) { const std::wstring message = uiText(L"請選擇連線方式。"); MessageBoxW(hwnd, message.c_str(), kAppName, MB_OK | MB_ICONWARNING); return 0; }
            HttpProxySettings updated;
            updated.mode = static_cast<HttpProxyMode>(selected);
            updated.server = getText(gProxyServerControl);
            updated.bypass = getText(gProxyBypassControl);
            updated.username = getText(gProxyUsernameControl);
            if (updated.mode == HttpProxyMode::Manual) {
                std::wstring normalized;
                if (!normalizeManualProxyEndpoint(updated.server, normalized)) {
                    { const std::wstring message = uiText(L"Proxy 位址格式不正確。請輸入 host:port 或 http://host:port；不支援在位址中加入路徑、驗證資料或 HTTPS Proxy 協定。"); MessageBoxW(hwnd, message.c_str(), kAppName, MB_OK | MB_ICONWARNING); }
                    SetFocus(gProxyServerControl); return 0;
                }
                updated.server.swap(normalized);
            }
            std::wstring newPassword = getText(gProxyPasswordControl);
            const HttpProxySettings previous = httpProxySettingsSnapshot();
            if (updated.username.empty()) {
                deleteStoredProxyPassword();
            } else if (!newPassword.empty()) {
                if (!writeStoredProxyPassword(newPassword)) {
                    if (!newPassword.empty()) SecureZeroMemory(&newPassword[0], newPassword.size() * sizeof(wchar_t));
                    { const std::wstring message = uiText(L"無法將 Proxy 密碼保存到 Windows 認證管理員。請檢查認證管理員服務與權限。"); MessageBoxW(hwnd, message.c_str(), kAppName, MB_OK | MB_ICONERROR); }
                    return 0;
                }
            } else if (updated.username != previous.username) {
                deleteStoredProxyPassword();
            }
            const std::wstring ini = settingsIniPath();
            WritePrivateProfileStringW(L"Proxy", L"Mode", std::to_wstring(selected).c_str(), ini.c_str());
            WritePrivateProfileStringW(L"Proxy", L"Server", updated.server.c_str(), ini.c_str());
            WritePrivateProfileStringW(L"Proxy", L"Bypass", updated.bypass.c_str(), ini.c_str());
            WritePrivateProfileStringW(L"Proxy", L"Username", updated.username.c_str(), ini.c_str());
            {
                std::lock_guard<std::mutex> guard(gHttpProxyMutex);
                gHttpProxySettings = updated;
            }
            if (!newPassword.empty()) SecureZeroMemory(&newPassword[0], newPassword.size() * sizeof(wchar_t));
            DestroyWindow(hwnd);
            setStatus(uiText(L"Proxy 設定已保存；新的 API、通知與圖片連線都會套用此設定。正在執行中的要求不會中途切換。"));
            return 0;
        }
        if (id == IDC_PROXY_CANCEL) { DestroyWindow(hwnd); return 0; }
        break;
    }
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_DESTROY:
        gProxyDialog = nullptr;
        gProxyModeControl = gProxyServerControl = gProxyBypassControl = nullptr;
        gProxyUsernameControl = gProxyPasswordControl = nullptr;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
void showProxySettings() {
    if (gProxyDialog && IsWindow(gProxyDialog)) { SetForegroundWindow(gProxyDialog); return; }
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc = ProxySettingsProc; wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"VRCClassicProxySettings";
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
        registered = true;
    }
    HWND dialogOwner = (gSettingsWindow && IsWindow(gSettingsWindow)) ? gSettingsWindow : gMain;
    gProxyDialog = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"VRCClassicProxySettings",
        uiText(L"HTTP／HTTPS Proxy 設定…").c_str(), WS_CAPTION | WS_SYSMENU | WS_POPUP,
        CW_USEDEFAULT, CW_USEDEFAULT, 610, 365, dialogOwner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!gProxyDialog) return;
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(gProxyDialog, true);
    EnableWindow(dialogOwner, FALSE); ShowWindow(gProxyDialog, SW_SHOW); UpdateWindow(gProxyDialog);
    MSG msg;
    while (IsWindow(gProxyDialog)) {
        const BOOL got = GetMessageW(&msg, nullptr, 0, 0);
        if (got <= 0) break;
        if (!IsDialogMessageW(gProxyDialog, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    EnableWindow(dialogOwner, TRUE); SetActiveWindow(dialogOwner);
    RedrawWindow(dialogOwner, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void refreshSoundDialogRow(int category) {
    if (!gSoundModeControls[category]) return;
    const int mode = static_cast<int>(SendMessageW(gSoundModeControls[category], CB_GETCURSEL, 0, 0));
    EnableWindow(gSoundPathControls[category], mode == 2);
    EnableWindow(gSoundBrowseControls[category], mode == 2);
}
LRESULT CALLBACK SoundSettingsProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowW(L"STATIC", uiText(L"每種通知可以獨立選擇 Windows 系統音效、內建 WAV 或自訂 WAV。內建檔案可直接替換 sounds\\builtin 內的同名檔案。").c_str(),
            WS_CHILD | WS_VISIBLE, 14, 10, 710, 36, hwnd, nullptr, nullptr, nullptr);
        for (int i = 0; i < NS_COUNT; ++i) {
            const int y = 52 + i * 36;
            const std::wstring localizedSoundLabel = uiText(notificationSoundLabels[i]);
            HWND label = CreateWindowW(L"STATIC", localizedSoundLabel.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
                14, y, 130, 26, hwnd, nullptr, nullptr, nullptr);
            gSoundModeControls[i] = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                148, y, 170, 180, hwnd, reinterpret_cast<HMENU>(IDC_SOUND_MODE_BASE + i), nullptr, nullptr);
                        { const std::wstring text = uiText(L"Windows 系統音效"); SendMessageW(gSoundModeControls[i], CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())); }
            { const std::wstring text = uiText(L"程式內建 WAV"); SendMessageW(gSoundModeControls[i], CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())); }
            { const std::wstring text = uiText(L"自訂音效（WAV／MP3）"); SendMessageW(gSoundModeControls[i], CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str())); }
            SendMessageW(gSoundModeControls[i], CB_SETCURSEL, gNotificationSoundModes[i], 0);
            gSoundPathControls[i] = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", gNotificationSoundPaths[i].c_str(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 326, y, 310, 26, hwnd,
                reinterpret_cast<HMENU>(IDC_SOUND_PATH_BASE + i), nullptr, nullptr);
            gSoundBrowseControls[i] = CreateWindowW(L"BUTTON", uiText(L"瀏覽…").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                644, y, 76, 26, hwnd, reinterpret_cast<HMENU>(IDC_SOUND_BROWSE_BASE + i), nullptr, nullptr);
            gSoundPreviewControls[i] = CreateWindowW(L"BUTTON", uiText(L"預覽").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                728, y, 76, 26, hwnd, reinterpret_cast<HMENU>(IDC_SOUND_PREVIEW_BASE + i), nullptr, nullptr);
            if (gFont) { SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); SendMessageW(gSoundModeControls[i], WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); SendMessageW(gSoundPathControls[i], WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); SendMessageW(gSoundBrowseControls[i], WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); SendMessageW(gSoundPreviewControls[i], WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); }
            refreshSoundDialogRow(i);
        }
        HWND save = CreateWindowW(L"BUTTON", uiText(L"確定").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            548, 318, 80, 28, hwnd, reinterpret_cast<HMENU>(IDC_SOUND_SAVE), nullptr, nullptr);
        HWND cancel = CreateWindowW(L"BUTTON", uiText(L"取消").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            640, 318, 80, 28, hwnd, reinterpret_cast<HMENU>(IDC_SOUND_CANCEL), nullptr, nullptr);
        if (gFont) { SendMessageW(save, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); SendMessageW(cancel, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); }
        return 0;
    }
    case WM_COMMAND: {
        const int id = LOWORD(wp);
        if (id >= IDC_SOUND_MODE_BASE && id < IDC_SOUND_MODE_BASE + NS_COUNT && HIWORD(wp) == CBN_SELCHANGE) {
            refreshSoundDialogRow(id - IDC_SOUND_MODE_BASE); return 0;
        }
        if (id >= IDC_SOUND_BROWSE_BASE && id < IDC_SOUND_BROWSE_BASE + NS_COUNT) {
            const int category = id - IDC_SOUND_BROWSE_BASE;
            wchar_t filename[MAX_PATH]{}; GetWindowTextW(gSoundPathControls[category], filename, MAX_PATH);
            OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd; ofn.lpstrFile = filename; ofn.nMaxFile = MAX_PATH;
            std::wstring wavFilter = uiText(L"音訊檔案 (*.wav;*.mp3)");
            wavFilter.push_back(L'\0'); wavFilter += L"*.wav;*.mp3"; wavFilter.push_back(L'\0');
            wavFilter += uiText(L"所有檔案 (*.*)"); wavFilter.push_back(L'\0'); wavFilter += L"*.*";
            wavFilter.push_back(L'\0'); wavFilter.push_back(L'\0');
            ofn.lpstrFilter = wavFilter.c_str();
            ofn.nFilterIndex = 1; ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (GetOpenFileNameW(&ofn)) SetWindowTextW(gSoundPathControls[category], filename);
            return 0;
        }
        if (id >= IDC_SOUND_PREVIEW_BASE && id < IDC_SOUND_PREVIEW_BASE + NS_COUNT) {
            const int category = id - IDC_SOUND_PREVIEW_BASE;
            const int mode = static_cast<int>(SendMessageW(gSoundModeControls[category], CB_GETCURSEL, 0, 0));
            if (mode == 0) {
                const wchar_t* aliases[NS_COUNT] = {L"SystemExclamation",L"SystemAsterisk",L"SystemAsterisk",L"SystemQuestion",L"SystemAsterisk",L"SystemAsterisk",L"SystemAsterisk"};
                PlaySoundW(aliases[category], nullptr, SND_ALIAS | SND_ASYNC | SND_NODEFAULT);
            } else if (mode == 1) playMediaFile(builtinSoundPath(category), L"VRCClassicNotificationAudio");
            else playMediaFile(getText(gSoundPathControls[category]), L"VRCClassicNotificationAudio");
            return 0;
        }
        if (id == IDC_SOUND_SAVE) {
            for (int i = 0; i < NS_COUNT; ++i) {
                gNotificationSoundModes[i] = static_cast<int>(SendMessageW(gSoundModeControls[i], CB_GETCURSEL, 0, 0));
                gNotificationSoundPaths[i] = getText(gSoundPathControls[i]);
            }
            saveNotificationSoundSettings(); DestroyWindow(hwnd); return 0;
        }
        if (id == IDC_SOUND_CANCEL) { DestroyWindow(hwnd); return 0; }
        break;
    }
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_DESTROY:
        gSoundDialog = nullptr;
        for (int i = 0; i < NS_COUNT; ++i) { gSoundModeControls[i] = gSoundPathControls[i] = gSoundBrowseControls[i] = gSoundPreviewControls[i] = nullptr; }
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
void showNotificationSoundSettings() {
    if (gSoundDialog && IsWindow(gSoundDialog)) { SetForegroundWindow(gSoundDialog); return; }
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc = SoundSettingsProc; wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"VRCClassicNotificationSoundSettings";
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return;
        registered = true;
    }
    HWND dialogOwner = (gSettingsWindow && IsWindow(gSettingsWindow)) ? gSettingsWindow : gMain;
    gSoundDialog = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT, L"VRCClassicNotificationSoundSettings",
        uiText(L"VRC Classic — 通知音效設定").c_str(), WS_CAPTION | WS_SYSMENU | WS_POPUP,
        CW_USEDEFAULT, CW_USEDEFAULT, 850, 405, dialogOwner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!gSoundDialog) return;
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(gSoundDialog, true);
    EnableWindow(dialogOwner, FALSE); ShowWindow(gSoundDialog, SW_SHOW); UpdateWindow(gSoundDialog);
    MSG msg;
    while (IsWindow(gSoundDialog)) {
        const BOOL got = GetMessageW(&msg, nullptr, 0, 0);
        if (got <= 0) break;
        if (!IsDialogMessageW(gSoundDialog, &msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    EnableWindow(dialogOwner, TRUE); SetActiveWindow(dialogOwner);
    RedrawWindow(dialogOwner, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}
unsigned long long imageCacheLimitFromCommand(UINT command) {
    switch (command) {
    case IDM_IMAGE_CACHE_500M: return 500ull * 1024ull * 1024ull;
    case IDM_IMAGE_CACHE_1G: return 1024ull * 1024ull * 1024ull;
    case IDM_IMAGE_CACHE_2G: return 2ull * 1024ull * 1024ull * 1024ull;
    case IDM_IMAGE_CACHE_5G: return 5ull * 1024ull * 1024ull * 1024ull;
    case IDM_IMAGE_CACHE_10G: return 10ull * 1024ull * 1024ull * 1024ull;
    case IDM_IMAGE_CACHE_UNLIMITED: return 0ull;
    default: return gImageCacheMaxBytes.load();
    }
}
UINT imageCacheCommandFromLimit(unsigned long long bytes) {
    if (bytes == 500ull * 1024ull * 1024ull) return IDM_IMAGE_CACHE_500M;
    if (bytes == 1024ull * 1024ull * 1024ull) return IDM_IMAGE_CACHE_1G;
    if (bytes == 2ull * 1024ull * 1024ull * 1024ull) return IDM_IMAGE_CACHE_2G;
    if (bytes == 5ull * 1024ull * 1024ull * 1024ull) return IDM_IMAGE_CACHE_5G;
    if (bytes == 10ull * 1024ull * 1024ull * 1024ull) return IDM_IMAGE_CACHE_10G;
    return IDM_IMAGE_CACHE_UNLIMITED;
}
void updateImageCacheMenuChecks() {
    if (!gImageCacheMenu) return;
    CheckMenuItem(gImageCacheMenu, IDM_IMAGE_CACHE_ENABLE, MF_BYCOMMAND |
        (gImageCacheEnabled.load() ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuRadioItem(gImageCacheMenu, IDM_IMAGE_CACHE_500M, IDM_IMAGE_CACHE_UNLIMITED,
        imageCacheCommandFromLimit(gImageCacheMaxBytes.load()), MF_BYCOMMAND);
}

BOOL CALLBACK invalidateProfileWindowForSettings(HWND window, LPARAM) {
    wchar_t className[96]{};
    if (GetClassNameW(window, className, static_cast<int>(std::size(className))) > 0 &&
        lstrcmpW(className, L"VRCClassicProfileWindow") == 0)
        PostMessageW(window, WM_APP_PROFILE_SETTINGS_CHANGED, 0, 0);
    return TRUE;
}
void notifyOpenProfileWindows() {
    EnumThreadWindows(GetCurrentThreadId(), invalidateProfileWindowForSettings, 0);
}

struct SettingsPageControl { HWND hwnd = nullptr; int page = 0; RECT rect{}; };
std::vector<SettingsPageControl> gSettingsPageControls;
HWND gSettingsTab = nullptr;
void settingsAddControl(HWND hwnd, int page, int x, int y, int width, int height) {
    if (!hwnd) return;
    // Consistent inner padding below the tab header; controls no longer hug the top edge.
    y += 14;
    SettingsPageControl entry; entry.hwnd = hwnd; entry.page = page; entry.rect = RECT{x,y,x+width,y+height};
    gSettingsPageControls.push_back(entry);
    if (gFont) SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
}
HWND settingsCheckBox(HWND parent, int page, int id, const wchar_t* text, int x, int y, int width = 420) {
    const std::wstring localized = uiText(text);
    HWND control = CreateWindowW(L"BUTTON", localized.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
        x, y, width, 24, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    settingsAddControl(control,page,x,y,width,24); return control;
}
HWND settingsButton(HWND parent, int page, int id, const wchar_t* text, int x, int y, int width = 180) {
    const std::wstring localized = uiText(text);
    HWND control = CreateWindowW(L"BUTTON", localized.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        x, y, width, 28, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), GetModuleHandleW(nullptr), nullptr);
    settingsAddControl(control,page,x,y,width,28); return control;
}
void setSettingsCheck(int id, bool checked) {
    if (gSettingsWindow) { HWND control = GetDlgItem(gSettingsWindow,id); if (control) SendMessageW(control,BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0); }
}
void refreshSettingsWindowState() {
    if (!gSettingsWindow) return;
    setSettingsCheck(IDC_CFG_AUTO_REFRESH,gAutoRefreshEnabled);
    setSettingsCheck(IDC_CFG_MINIMIZE_TRAY,gMinimizeToTray);
    setSettingsCheck(IDC_CFG_CLOSE_TRAY,gCloseToTray);
    setSettingsCheck(IDC_CFG_STARTUP,gRunAtStartup);
    setSettingsCheck(IDC_CFG_WORLD_IMAGES,gShowWorldImages);
    setSettingsCheck(IDC_CFG_GROUP_IMAGES,gShowGroupImages);
    setSettingsCheck(IDC_CFG_ROOM_IMAGES,gShowRoomImages);
    setSettingsCheck(IDC_CFG_PRINT_PREVIEWS,gShowPrintStickerPreviews);
    setSettingsCheck(IDC_CFG_RESOURCE_PREVIEWS,gShowResourcePreviews);
    setSettingsCheck(IDC_CFG_FRIEND_IMAGES,gShowFriendImages);
    setSettingsCheck(IDC_CFG_IMAGE_CACHE,gImageCacheEnabled.load());
    setSettingsCheck(IDC_CFG_UNFRIEND,gShowUnfriendAction);
    setSettingsCheck(IDC_CFG_BLOCK,gShowBlockAction);
    setSettingsCheck(IDC_CFG_COL_FRIEND_ADDED,gColumnFriendAdded);
    setSettingsCheck(IDC_CFG_COL_DATE_JOINED,gColumnDateJoined);
    setSettingsCheck(IDC_CFG_COL_VRCPLUS,gColumnVrcPlus);
    setSettingsCheck(IDC_CFG_COL_FAVORITE,gColumnFavorite);
    setSettingsCheck(IDC_CFG_COL_FAVORITE_FOLDERS,gColumnFavoriteFolders);
    setSettingsCheck(IDC_CFG_COL_LAST_LOGIN,gColumnLastLogin);
    setSettingsCheck(IDC_CFG_COL_DISCORD,gColumnDiscord);
    setSettingsCheck(IDC_CFG_BIRTHDAY_ENABLE,gBirthdayReminderEnabled);
    if (gBirthdaySoundPathEdit && IsWindow(gBirthdaySoundPathEdit))
        SetWindowTextW(gBirthdaySoundPathEdit, gBirthdayReminderSoundPath.c_str());
    const std::wstring tcIni = tcSettingsIniPath();
    setSettingsCheck(IDC_CFG_TC_AUTO_SCAN, GetPrivateProfileIntW(L"Discovery",L"AutoScan",1,tcIni.c_str()) != 0);
    setSettingsCheck(IDC_CFG_TC_MANUAL_ADD, GetPrivateProfileIntW(L"Advanced",L"ShowManualAdd",0,tcIni.c_str()) != 0);
    setSettingsCheck(IDC_CFG_TC_PROXY_ENABLED, GetPrivateProfileIntW(L"Proxy",L"Enabled",0,tcIni.c_str()) != 0);
    setSettingsCheck(IDC_CFG_TC_SHOW_VRCHAT_NAMES, GetPrivateProfileIntW(L"Privacy",L"ShowVrchatNames",1,tcIni.c_str()) != 0);
    HWND language = GetDlgItem(gSettingsWindow, IDC_CFG_LANGUAGE);
    if (language) SendMessageW(language, CB_SETCURSEL, gLanguageMode, 0);
    HWND combo = GetDlgItem(gSettingsWindow,IDC_CFG_IMAGE_LIMIT);
    if (combo) {
        const unsigned long long limit = gImageCacheMaxBytes.load();
        int selected = 0;
        if (limit == 1024ull*1024ull*1024ull) selected=1;
        else if (limit == 2ull*1024ull*1024ull*1024ull) selected=2;
        else if (limit == 5ull*1024ull*1024ull*1024ull) selected=3;
        else if (limit == 10ull*1024ull*1024ull*1024ull) selected=4;
        else if (limit == 0) selected=5;
        SendMessageW(combo,CB_SETCURSEL,selected,0);
    }
}
void showSettingsPage(int page) {
    for (const auto& item : gSettingsPageControls) ShowWindow(item.hwnd,item.page==page?SW_SHOW:SW_HIDE);
    if (gSettingsTab) {
        RECT area{}; GetClientRect(gSettingsTab,&area); TabCtrl_AdjustRect(gSettingsTab,FALSE,&area);
        for (const auto& item : gSettingsPageControls) if (item.page==page) {
            MoveWindow(item.hwnd,area.left+16+item.rect.left,area.top+16+item.rect.top,
                item.rect.right-item.rect.left,item.rect.bottom-item.rect.top,TRUE);
        }
    }
}
void layoutSettingsWindow(HWND hwnd) {
    RECT client{}; GetClientRect(hwnd,&client);
    if (gSettingsTab) MoveWindow(gSettingsTab,12,12,(std::max)(200,static_cast<int>(client.right)-24),(std::max)(180,static_cast<int>(client.bottom)-24),TRUE);
    const int page = gSettingsTab ? TabCtrl_GetCurSel(gSettingsTab) : 0;
    showSettingsPage(page<0?0:page);
}
LRESULT CALLBACK SettingsWindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND: {
        RECT rc{}; GetClientRect(hwnd, &rc);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH brush = gThemeWindowBrush ? gThemeWindowBrush : CreateSolidBrush(palette.window);
        FillRect(reinterpret_cast<HDC>(wp), &rc, brush);
        if (!gThemeWindowBrush) DeleteObject(brush);
        return 1;
    }
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR: {
        HDC dc = reinterpret_cast<HDC>(wp);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        const bool scrollbar = msg == WM_CTLCOLORSCROLLBAR;
        const bool content = msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLORBTN;
        SetTextColor(dc, palette.text);
        SetBkColor(dc, scrollbar ? palette.surfaceAlt : (content ? palette.surface : palette.window));
        // Opaque text backgrounds avoid stale glyph backing pixels on systems
        // without DWM composition (notably older Windows / classic themes).
        SetBkMode(dc, OPAQUE);
        HBRUSH brush = (content || scrollbar) ? gThemeSurfaceBrush : gThemeWindowBrush;
        return reinterpret_cast<LRESULT>(brush ? brush : GetSysColorBrush(COLOR_BTNFACE));
    }
    case WM_CREATE: {
        gSettingsWindow=hwnd; gSettingsPageControls.clear();
        gSettingsTab=CreateWindowExW(0,WC_TABCONTROLW,L"",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_TABSTOP,
            12,12,680,430,hwnd,reinterpret_cast<HMENU>(IDC_SETTINGS_TAB),GetModuleHandleW(nullptr),nullptr);
        const wchar_t* tabs[]={L"一般",L"連線",L"外觀與圖片",L"清單與操作",L"通知與歷史",L"TC 通訊"};
        std::array<std::wstring,6> localizedTabs;
        for (int i=0;i<6;++i) { localizedTabs[static_cast<size_t>(i)]=uiText(tabs[i]); TCITEMW item{}; item.mask=TCIF_TEXT; item.pszText=const_cast<LPWSTR>(localizedTabs[static_cast<size_t>(i)].c_str()); TabCtrl_InsertItem(gSettingsTab,i,&item); }
        if (gSettingsTab && gFont) {
            SendMessageW(gSettingsTab, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
            InvalidateRect(gSettingsTab, nullptr, TRUE);
        }
        if (gSettingsTab) applyClassic(gSettingsTab);
        HWND languageLabel=CreateWindowW(L"STATIC",uiText(L"語言：").c_str(),WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,8,120,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(languageLabel,0,16,8,120,24);
        HWND languageCombo=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,
            144,8,360,150,hwnd,reinterpret_cast<HMENU>(IDC_CFG_LANGUAGE),GetModuleHandleW(nullptr),nullptr);
        const wchar_t* languageOptions[]={L"依照 Windows 系統語言（自動）",L"繁體中文",L"日本語",L"한국어",L"English"};
        for (const auto* option : languageOptions) { const std::wstring translated=uiText(option); SendMessageW(languageCombo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(translated.c_str())); }
        settingsAddControl(languageCombo,0,144,8,360,150);
        settingsCheckBox(hwnd,0,IDC_CFG_AUTO_REFRESH,L"啟用背景自動更新",16,44);
        settingsCheckBox(hwnd,0,IDC_CFG_MINIMIZE_TRAY,L"最小化時收至通知區域（未勾選則留在工作列）",16,78);
        settingsCheckBox(hwnd,0,IDC_CFG_CLOSE_TRAY,L"按下關閉視窗時最小化至通知區域（未勾選則退出）",16,112);
        settingsCheckBox(hwnd,0,IDC_CFG_STARTUP,L"跟隨目前 Windows 使用者自動啟動",16,146);
        settingsButton(hwnd,1,IDC_CFG_PROXY,L"HTTP／HTTPS Proxy 設定…",16,8,220);
        settingsCheckBox(hwnd,2,IDC_CFG_WORLD_IMAGES,L"好友資料卡與世界資訊卡顯示世界封面",16,8);
        settingsCheckBox(hwnd,2,IDC_CFG_GROUP_IMAGES,L"好友資料卡顯示群組封面",16,40);
        settingsCheckBox(hwnd,2,IDC_CFG_ROOM_IMAGES,L"好友的位置顯示房間封面",16,72);
        settingsCheckBox(hwnd,2,IDC_CFG_PRINT_PREVIEWS,L"拍立得與貼圖管理顯示預覽（預設開啟）",16,104);
        settingsCheckBox(hwnd,2,IDC_CFG_RESOURCE_PREVIEWS,L"收藏／上傳的世界與模型顯示小縮圖（預設關閉）",16,136);
        settingsCheckBox(hwnd,2,IDC_CFG_FRIEND_IMAGES,L"好友清單在名稱前顯示背景／頭像縮圖（預設關閉）",16,168);
        settingsCheckBox(hwnd,2,IDC_CFG_IMAGE_CACHE,L"啟用獨立圖片快取（不影響 JSON／資料快取）",16,200);
        HWND cacheLabel=CreateWindowW(L"STATIC",uiText(L"圖片快取最大容量：").c_str(),WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,148,140,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(cacheLabel,2,16,236,140,24);
        HWND cacheCombo=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,
            164,236,170,150,hwnd,reinterpret_cast<HMENU>(IDC_CFG_IMAGE_LIMIT),GetModuleHandleW(nullptr),nullptr);
        const std::vector<std::wstring> limits={uiText(L"500 MB"),uiText(L"1 GB"),uiText(L"2 GB"),uiText(L"5 GB"),uiText(L"10 GB"),uiText(L"無限制（需確認）")};
        for (const auto& text:limits) SendMessageW(cacheCombo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
        settingsAddControl(cacheCombo,2,164,236,170,150);
        settingsCheckBox(hwnd,3,IDC_CFG_UNFRIEND,L"好友清單右鍵顯示解除好友",16,8);
        settingsCheckBox(hwnd,3,IDC_CFG_BLOCK,L"清單右鍵顯示加入黑名單",16,40);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_FRIEND_ADDED,L"顯示欄位：加入好友時間（本機追蹤）",16,82);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_DATE_JOINED,L"顯示欄位：加入 VRChat 時間",16,112);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_VRCPLUS,L"顯示欄位：VRC+",16,142);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_FAVORITE,L"顯示欄位：是否收藏",16,172);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_FAVORITE_FOLDERS,L"顯示欄位：收藏夾",16,202);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_LAST_LOGIN,L"顯示欄位：最後上線",16,232);
        settingsCheckBox(hwnd,3,IDC_CFG_COL_DISCORD,L"顯示欄位：Discord 綁定",16,262);
        HWND note=CreateWindowW(L"STATIC",uiText(L"自訂順序可在好友清單內拖曳項目；欄位標題可點擊排序。").c_str(),WS_CHILD|WS_VISIBLE|SS_LEFT,16,300,520,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(note,3,16,300,520,24);
        HWND historyNote=CreateWindowW(L"STATIC",uiText(L"通知音效與動態歷史設定。動態歷史僅保存在本機，不設自動容量上限，也不會自動刪除。清除歷史不會影響好友、世界、通知等資料快取或圖片快取。" ).c_str(),WS_CHILD|WS_VISIBLE|SS_LEFT,16,8,590,54,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(historyNote,4,16,8,590,54);
        settingsButton(hwnd,4,IDC_CFG_SOUND,L"通知音效設定…",16,78,220);
        settingsCheckBox(hwnd,4,IDC_CFG_BIRTHDAY_ENABLE,L"啟用 VRChat 好友生日提醒",16,112,320);
        HWND birthdaySoundIcon=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE|SS_ICON,16,146,24,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        if (birthdaySoundIcon && gBirthdayCakeIcon) SendMessageW(birthdaySoundIcon,STM_SETIMAGE,IMAGE_ICON,reinterpret_cast<LPARAM>(gBirthdayCakeIcon));
        settingsAddControl(birthdaySoundIcon,4,16,146,24,24);
        HWND birthdaySoundLabel=CreateWindowW(L"STATIC",L"生日提醒音效：",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,44,146,92,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(birthdaySoundLabel,4,44,146,92,24);
        gBirthdaySoundPathEdit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",gBirthdayReminderSoundPath.c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,
            140,146,300,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_BIRTHDAY_SOUND_PATH),GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(gBirthdaySoundPathEdit,4,140,146,300,24);
        settingsButton(hwnd,4,IDC_CFG_BIRTHDAY_SOUND_BROWSE,L"瀏覽…",448,144,72);
        settingsButton(hwnd,4,IDC_CFG_BIRTHDAY_SOUND_PREVIEW,L"預覽",526,144,72);
        HWND birthdaySoundNote=CreateWindowW(L"STATIC",L"支援 WAV／MP3；路徑留空時使用 Windows 系統提示音。提醒按當地日期每位好友每年一次。",WS_CHILD|WS_VISIBLE|SS_LEFT,16,178,590,30,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(birthdaySoundNote,4,16,178,590,30);
        HWND dangerNote=CreateWindowW(L"STATIC",uiText(L"危險操作：永久刪除所有帳號的本機資訊與動態歷史。此操作無法復原。").c_str(),WS_CHILD|WS_VISIBLE|SS_LEFT,16,222,590,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(dangerNote,4,16,222,590,24);
        settingsButton(hwnd,4,IDC_CFG_CLEAR_ACTIVITY,L"永久刪除本機資訊與動態歷史…",16,256,280);

        const std::wstring tcIni = tcSettingsIniPath();
        HWND tcIntro = CreateWindowW(L"STATIC", L"TC 使用獨立加密身分；以下設定只套用到目前 TC 身分。VRChat 密碼不會交給 TC。", WS_CHILD|WS_VISIBLE|SS_LEFT, 16, 8, 850, 24, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
        settingsAddControl(tcIntro,5,16,8,850,24);

        // Left column: discovery, privacy, proxy and identity.
        settingsCheckBox(hwnd,5,IDC_CFG_TC_AUTO_SCAN,L"啟用 VRChat 好友 Bio 背景掃描",16,40,370);
        HWND intervalLabel=CreateWindowW(L"STATIC",L"掃描間隔：",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,70,88,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(intervalLabel,5,16,70,88,24);
        HWND intervalCombo=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,108,70,120,140,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_INTERVAL),GetModuleHandleW(nullptr),nullptr);
        const int intervalValues[]={3,6,12,24,48,72,168};
        for (int value:intervalValues) { const std::wstring item=std::to_wstring(value)+L" 小時"; SendMessageW(intervalCombo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(item.c_str())); }
        const int savedInterval=GetPrivateProfileIntW(L"Discovery",L"IntervalHours",12,tcIni.c_str());
        int intervalIndex=2; for (int i=0;i<7;++i) if (intervalValues[i]==savedInterval) intervalIndex=i;
        SendMessageW(intervalCombo,CB_SETCURSEL,intervalIndex,0); settingsAddControl(intervalCombo,5,108,70,120,140);
        HWND autoRequestNote=CreateWindowW(L"STATIC",L"找到有效的 VRChat 好友 TC 標記時，程式會自動送出 Tox 好友請求；對方接受後才能聊天。",WS_CHILD|WS_VISIBLE|SS_LEFT,16,102,390,34,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(autoRequestNote,5,16,102,390,34);
        settingsCheckBox(hwnd,5,IDC_CFG_TC_MANUAL_ADD,L"顯示手動加入 TC 聯絡人（進階功能）",16,140,390);
        settingsCheckBox(hwnd,5,IDC_CFG_TC_SHOW_VRCHAT_NAMES,L"保存並顯示配對到的 VRChat 好友名稱",16,170,390);
        HWND privacyNote=CreateWindowW(L"STATIC",L"掃描只讀取好友公開 Profile；不保存 Bio 原文。關閉名稱選項會清除先前保存的顯示名稱。",WS_CHILD|WS_VISIBLE|SS_LEFT,16,198,390,34,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(privacyNote,5,16,198,390,34);

        HWND proxyHeader=CreateWindowW(L"STATIC",L"Proxy 設定",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,238,360,22,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(proxyHeader,5,16,238,360,22);
        settingsCheckBox(hwnd,5,IDC_CFG_TC_PROXY_ENABLED,L"TC 網路使用 Proxy",16,266,180);
        HWND proxyTypeLabel=CreateWindowW(L"STATIC",L"類型：",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,298,48,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        settingsAddControl(proxyTypeLabel,5,16,298,48,24);
        HWND proxyType=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST,68,298,110,120,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_PROXY_TYPE),GetModuleHandleW(nullptr),nullptr);
        SendMessageW(proxyType,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"SOCKS5")); SendMessageW(proxyType,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"HTTP"));
        wchar_t proxyTypeValue[32]{}; GetPrivateProfileStringW(L"Proxy",L"Type",L"socks5",proxyTypeValue,32,tcIni.c_str()); SendMessageW(proxyType,CB_SETCURSEL,_wcsicmp(proxyTypeValue,L"http")==0?1:0,0); settingsAddControl(proxyType,5,68,298,110,120);
        HWND proxyHostLabel=CreateWindowW(L"STATIC",L"主機：",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,330,48,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(proxyHostLabel,5,16,330,48,24);
        wchar_t proxyHostValue[256]{}; GetPrivateProfileStringW(L"Proxy",L"Host",L"127.0.0.1",proxyHostValue,256,tcIni.c_str());
        HWND proxyHost=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",proxyHostValue,WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,68,330,180,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_PROXY_HOST),GetModuleHandleW(nullptr),nullptr); settingsAddControl(proxyHost,5,68,330,180,24);
        HWND proxyPortLabel=CreateWindowW(L"STATIC",L"連接埠：",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,258,330,60,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(proxyPortLabel,5,258,330,60,24);
        const int proxyPortValue=GetPrivateProfileIntW(L"Proxy",L"Port",9050,tcIni.c_str());
        HWND proxyPort=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",std::to_wstring(proxyPortValue).c_str(),WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_NUMBER|ES_AUTOHSCROLL,322,330,72,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_PROXY_PORT),GetModuleHandleW(nullptr),nullptr); settingsAddControl(proxyPort,5,322,330,72,24);

        HWND identityHeader=CreateWindowW(L"STATIC",L"TC 身分與隱私",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,366,360,22,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(identityHeader,5,16,366,360,22);
        wchar_t tcId[128]{}; const bool haveTcId=VRCClassicTC_GetIdentityId(tcId,static_cast<unsigned int>(std::size(tcId)))!=0;
        HWND tcIdLabel=CreateWindowW(L"STATIC",L"TC ID：",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,16,394,56,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(tcIdLabel,5,16,394,56,24);
        HWND tcIdEdit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",haveTcId?tcId:L"開啟 TC 頁面後載入身分",WS_CHILD|WS_VISIBLE|ES_READONLY|ES_AUTOHSCROLL,76,394,236,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_ID),GetModuleHandleW(nullptr),nullptr); settingsAddControl(tcIdEdit,5,76,394,236,24);
        settingsButton(hwnd,5,IDC_CFG_TC_COPY_ID,L"複製",318,392,76);
        HWND keyNote=CreateWindowW(L"STATIC",L"TC 沒有傳統帳號密碼。公開 TC ID 可分享；私密金鑰與身分資料使用 Windows DPAPI 加密保存，不提供明文顯示。",WS_CHILD|WS_VISIBLE|SS_LEFT,16,426,380,44,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(keyNote,5,16,426,380,44);

        // Right column: compact rows for all six independent WAV/MP3 cues.
        HWND soundHeader=CreateWindowW(L"STATIC",L"TC 音效（WAV／MP3）",WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,410,40,410,22,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(soundHeader,5,410,40,410,22);
        const wchar_t* tcSoundLabels[]={L"收到訊息",L"傳送訊息",L"撥出電話",L"接聽電話",L"電話錯誤",L"訊息錯誤"};
        const wchar_t* tcSoundKeys[]={L"MessageIn",L"MessageOut",L"CallOut",L"CallIn",L"CallError",L"MessageError"};
        for (int i=0;i<6;++i) {
            const int y=70+i*31;
            HWND label=CreateWindowW(L"STATIC",tcSoundLabels[i],WS_CHILD|WS_VISIBLE|SS_LEFT|SS_CENTERIMAGE,410,y,66,24,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(label,5,410,y,66,24);
            wchar_t soundPath[MAX_PATH*4]{}; GetPrivateProfileStringW(L"Sounds",tcSoundKeys[i],L"",soundPath,static_cast<DWORD>(std::size(soundPath)),tcIni.c_str());
            gTcSoundPathControls[i]=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",soundPath,WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,480,y,218,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_SOUND_PATH_BASE+i),GetModuleHandleW(nullptr),nullptr); settingsAddControl(gTcSoundPathControls[i],5,480,y,218,24);
            gTcSoundBrowseControls[i]=CreateWindowW(L"BUTTON",L"瀏覽…",WS_CHILD|WS_VISIBLE|WS_TABSTOP,704,y,54,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_SOUND_BROWSE_BASE+i),GetModuleHandleW(nullptr),nullptr); settingsAddControl(gTcSoundBrowseControls[i],5,704,y,54,24);
            gTcSoundPreviewControls[i]=CreateWindowW(L"BUTTON",L"預覽",WS_CHILD|WS_VISIBLE|WS_TABSTOP,764,y,54,24,hwnd,reinterpret_cast<HMENU>(IDC_CFG_TC_SOUND_PREVIEW_BASE+i),GetModuleHandleW(nullptr),nullptr); settingsAddControl(gTcSoundPreviewControls[i],5,764,y,54,24);
        }
        HWND soundNote=CreateWindowW(L"STATIC",L"各音效可獨立指定 WAV／MP3，按「預覽」試聽。路徑留空時使用內建靜音 WAV；電話音效先行配置，待語音功能啟用後使用。",WS_CHILD|WS_VISIBLE|SS_LEFT,410,264,408,62,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr); settingsAddControl(soundNote,5,410,264,408,62);
        settingsButton(hwnd,5,IDC_CFG_TC_SAVE,L"保存 TC 設定",16,480,132);
        for (const auto& item:gSettingsPageControls) if (gFont) SendMessageW(item.hwnd,WM_SETFONT,reinterpret_cast<WPARAM>(gFont),TRUE);
        refreshSettingsWindowState(); showSettingsPage(0); return 0;
    }
    case WM_SIZE: layoutSettingsWindow(hwnd); return 0;
    case WM_TIMER:
        if (wp == IDT_ACTIVITY_DELETE_ARM && gActivityDeleteArmed && !gActivityDeleteReady) {
            const DWORD elapsed = GetTickCount() - gActivityDeleteStartedAt;
            const int remaining = elapsed >= 3000 ? 0 : static_cast<int>((3000 - elapsed + 999) / 1000);
            HWND button = GetDlgItem(hwnd, IDC_CFG_CLEAR_ACTIVITY);
            if (remaining > 0) {
                const std::wstring caption = L"請稍候…（" + std::to_wstring(remaining) + L"）";
                if (button) SetWindowTextW(button, caption.c_str());
            } else {
                KillTimer(hwnd, IDT_ACTIVITY_DELETE_ARM);
                gActivityDeleteReady = true;
                if (button) { SetWindowTextW(button, uiText(L"確認永久刪除").c_str()); EnableWindow(button, TRUE); SetFocus(button); }
                setStatus(L"確認按鈕已啟用。按下後才會刪除本機資訊與動態歷史。");
            }
            return 0;
        }
        break;
    case WM_NOTIFY: {
        const NMHDR* header=reinterpret_cast<NMHDR*>(lp);
        if (header && header->hwndFrom==gSettingsTab && header->code==TCN_SELCHANGE) {
            showSettingsPage(TabCtrl_GetCurSel(gSettingsTab)); return 0;
        }
        break;
    }
    case WM_COMMAND: {
        const int id=LOWORD(wp); const int notify=HIWORD(wp);
        auto send=[&](int command){ SendMessageW(gMain,WM_COMMAND,MAKEWPARAM(command,0),0); refreshSettingsWindowState(); };
        if (id == IDC_CFG_BIRTHDAY_ENABLE && notify == BN_CLICKED) {
            gBirthdayReminderEnabled = IsDlgButtonChecked(hwnd, IDC_CFG_BIRTHDAY_ENABLE) == BST_CHECKED;
            saveBirthdayReminderSettings();
            if (gBirthdayReminderEnabled) checkFriendBirthdayReminders();
            return 0;
        }
        if (id == IDC_CFG_BIRTHDAY_SOUND_BROWSE && notify == BN_CLICKED) {
            wchar_t fileName[MAX_PATH * 4]{};
            if (gBirthdaySoundPathEdit) GetWindowTextW(gBirthdaySoundPathEdit, fileName, static_cast<int>(std::size(fileName)));
            OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.hwndOwner = hwnd;
            ofn.lpstrFile = fileName; ofn.nMaxFile = static_cast<DWORD>(std::size(fileName));
            ofn.lpstrFilter = L"音效檔案 (*.wav;*.mp3)\0*.wav;*.mp3\0WAV (*.wav)\0*.wav\0MP3 (*.mp3)\0*.mp3\0所有檔案 (*.*)\0*.*\0\0";
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR; ofn.lpstrDefExt = L"wav";
            if (GetOpenFileNameW(&ofn)) {
                gBirthdayReminderSoundPath = fileName;
                if (gBirthdaySoundPathEdit) SetWindowTextW(gBirthdaySoundPathEdit, fileName);
                saveBirthdayReminderSettings();
            }
            return 0;
        }
        if (id == IDC_CFG_BIRTHDAY_SOUND_PREVIEW && notify == BN_CLICKED) {
            playBirthdayReminderSound();
            return 0;
        }
        if (id == IDC_CFG_BIRTHDAY_SOUND_PATH && notify == EN_KILLFOCUS) {
            gBirthdayReminderSoundPath = getText(gBirthdaySoundPathEdit);
            saveBirthdayReminderSettings();
            return 0;
        }
        if (id==IDC_CFG_IMAGE_LIMIT && notify==CBN_SELCHANGE) {
            const int selected=static_cast<int>(SendMessageW(reinterpret_cast<HWND>(lp),CB_GETCURSEL,0,0));
            const int commands[]={IDM_IMAGE_CACHE_500M,IDM_IMAGE_CACHE_1G,IDM_IMAGE_CACHE_2G,IDM_IMAGE_CACHE_5G,IDM_IMAGE_CACHE_10G,IDM_IMAGE_CACHE_UNLIMITED};
            if (selected>=0 && selected<6) send(commands[selected]); return 0;
        }
        if (id == IDC_CFG_LANGUAGE && notify == CBN_SELCHANGE) {
            HWND combo = GetDlgItem(hwnd, IDC_CFG_LANGUAGE);
            const int selected = combo ? static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0)) : 0;
            const wchar_t* values[] = {L"system",L"zh-TW",L"ja",L"ko",L"en"};
            const int safeSelection = (selected >= 0 && selected < 5) ? selected : 0;
            const std::wstring ini = settingsIniPath();
            WritePrivateProfileStringW(L"Program", L"Language", values[safeSelection], ini.c_str());
            gLanguageMode = safeSelection;
            const std::wstring message = uiText(L"語言偏好已儲存。請重新啟動 VRC Classic，完整套用新語言。\n\n第一次啟動時會依照 Windows 顯示語言自動選擇。 ");
            MessageBoxW(hwnd, message.c_str(), uiText(L"VRC Classic").c_str(), MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        if (id == IDC_CFG_TC_COPY_ID && notify == BN_CLICKED) {
            wchar_t idText[128]{};
            if (VRCClassicTC_GetIdentityId(idText, static_cast<unsigned int>(std::size(idText)))) {
                SetWindowTextW(GetDlgItem(hwnd, IDC_CFG_TC_ID), idText);
                copyTextToClipboard(hwnd, idText);
                setStatus(L"TC ID 已顯示並複製到剪貼簿。");
            }
            else MessageBoxW(hwnd,L"TC 身分尚未載入。請先開啟 TC 頁面，完成身分初始化後再複製。",L"VRC Classic — TC",MB_OK|MB_ICONINFORMATION);
            return 0;
        }
        if (id >= IDC_CFG_TC_SOUND_BROWSE_BASE && id < IDC_CFG_TC_SOUND_BROWSE_BASE + 6 && notify == BN_CLICKED) {
            const int index=id-IDC_CFG_TC_SOUND_BROWSE_BASE;
            wchar_t fileName[MAX_PATH*4]{}; GetWindowTextW(gTcSoundPathControls[index],fileName,static_cast<int>(std::size(fileName)));
            OPENFILENAMEW ofn{}; ofn.lStructSize=sizeof(ofn); ofn.hwndOwner=hwnd; ofn.lpstrFile=fileName; ofn.nMaxFile=static_cast<DWORD>(std::size(fileName));
            ofn.lpstrFilter=L"音效檔案 (*.wav;*.mp3)\0*.wav;*.mp3\0WAV (*.wav)\0*.wav\0MP3 (*.mp3)\0*.mp3\0所有檔案 (*.*)\0*.*\0\0";
            ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR; ofn.lpstrDefExt=L"wav";
            if(GetOpenFileNameW(&ofn)) SetWindowTextW(gTcSoundPathControls[index],fileName);
            return 0;
        }
        if (id >= IDC_CFG_TC_SOUND_PREVIEW_BASE && id < IDC_CFG_TC_SOUND_PREVIEW_BASE + 6 && notify == BN_CLICKED) { playTcSettingsSound(id-IDC_CFG_TC_SOUND_PREVIEW_BASE, getText(gTcSoundPathControls[id-IDC_CFG_TC_SOUND_PREVIEW_BASE])); return 0; }
        if (id == IDC_CFG_TC_SAVE && notify == BN_CLICKED) {
            const std::wstring ini=tcSettingsIniPath();
            bool manualAddEnabled = IsDlgButtonChecked(hwnd,IDC_CFG_TC_MANUAL_ADD)==BST_CHECKED;
            const bool warningAcknowledged = GetPrivateProfileIntW(L"Advanced",L"ManualAddWarningAcknowledged",0,ini.c_str()) != 0;
            if (manualAddEnabled && !warningAcknowledged) {
                const int consent = MessageBoxW(hwnd,
                    L"手動加入 TC 聯絡人是面向進階使用者的功能。\n\n"
                    L"啟用後，你可以輸入 76 位十六進位 Tox ID，手動加入非 VRChat 好友，或加入一般 Tox 使用者。\n\n"
                    L"這類聯絡人不會經過 VRChat 好友關係或公開 Bio 標記驗證；你必須自行確認 ID 來源與對象。錯誤或陌生的 ID 可能帶來不預期的聯絡請求、訊息及隱私風險，也可能涉及相容性、網路或其他未知因素。請勿加入來源不明的 ID。\n\n"
                    L"確定要顯示這項進階功能嗎？",
                    L"VRC Classic — 手動加入 TC（進階警告）",MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2);
                if (consent == IDYES) {
                    WritePrivateProfileStringW(L"Advanced",L"ManualAddWarningAcknowledged",L"1",ini.c_str());
                } else {
                    manualAddEnabled = false;
                    SendMessageW(GetDlgItem(hwnd,IDC_CFG_TC_MANUAL_ADD),BM_SETCHECK,BST_UNCHECKED,0);
                }
            }
            WritePrivateProfileStringW(L"Discovery",L"AutoScan",IsDlgButtonChecked(hwnd,IDC_CFG_TC_AUTO_SCAN)==BST_CHECKED?L"1":L"0",ini.c_str());
            const int intervalIndex=static_cast<int>(SendMessageW(GetDlgItem(hwnd,IDC_CFG_TC_INTERVAL),CB_GETCURSEL,0,0));
            const int intervalValues[]={3,6,12,24,48,72,168}; const int safeInterval=(intervalIndex>=0&&intervalIndex<7)?intervalValues[intervalIndex]:12;
            WritePrivateProfileStringW(L"Discovery",L"IntervalHours",std::to_wstring(safeInterval).c_str(),ini.c_str());
            WritePrivateProfileStringW(L"Proxy",L"Enabled",IsDlgButtonChecked(hwnd,IDC_CFG_TC_PROXY_ENABLED)==BST_CHECKED?L"1":L"0",ini.c_str());
            const int proxyTypeIndex=static_cast<int>(SendMessageW(GetDlgItem(hwnd,IDC_CFG_TC_PROXY_TYPE),CB_GETCURSEL,0,0));
            WritePrivateProfileStringW(L"Proxy",L"Type",proxyTypeIndex==1?L"http":L"socks5",ini.c_str());
            wchar_t proxyHost[256]{}; GetWindowTextW(GetDlgItem(hwnd,IDC_CFG_TC_PROXY_HOST),proxyHost,static_cast<int>(std::size(proxyHost)));
            wchar_t proxyPort[32]{}; GetWindowTextW(GetDlgItem(hwnd,IDC_CFG_TC_PROXY_PORT),proxyPort,static_cast<int>(std::size(proxyPort)));
            long portValue=wcstol(proxyPort,nullptr,10);
            if(portValue<1||portValue>65535) { MessageBoxW(hwnd,L"TC Proxy 連接埠必須介於 1 到 65535。",L"VRC Classic — TC 設定",MB_OK|MB_ICONWARNING); return 0; }
            if(!proxyHost[0] && IsDlgButtonChecked(hwnd,IDC_CFG_TC_PROXY_ENABLED)==BST_CHECKED) { MessageBoxW(hwnd,L"啟用 Proxy 時必須填寫主機名稱或 IP 位址。",L"VRC Classic — TC 設定",MB_OK|MB_ICONWARNING); return 0; }
            WritePrivateProfileStringW(L"Advanced",L"ShowManualAdd",manualAddEnabled?L"1":L"0",ini.c_str());
            WritePrivateProfileStringW(L"Proxy",L"Host",proxyHost,ini.c_str()); WritePrivateProfileStringW(L"Proxy",L"Port",std::to_wstring(portValue).c_str(),ini.c_str());
            WritePrivateProfileStringW(L"Privacy",L"ShowVrchatNames",IsDlgButtonChecked(hwnd,IDC_CFG_TC_SHOW_VRCHAT_NAMES)==BST_CHECKED?L"1":L"0",ini.c_str());
            const wchar_t* soundKeys[]={L"MessageIn",L"MessageOut",L"CallOut",L"CallIn",L"CallError",L"MessageError"};
            for(int i=0;i<6;++i){ wchar_t path[MAX_PATH*4]{}; GetWindowTextW(gTcSoundPathControls[i],path,static_cast<int>(std::size(path))); WritePrivateProfileStringW(L"Sounds",soundKeys[i],path,ini.c_str()); }
            VRCClassicTC_NotifySettingsChanged();
            setStatus(L"TC 設定已保存。好友掃描設定已通知背景工作執行緒；Proxy 變更將於下次啟動 TC 網路核心時套用。音效設定立即生效。");
            MessageBoxW(hwnd,L"TC 設定已保存。音效及隱私設定立即生效；Proxy 變更會在下次啟動 TC 網路核心時套用。",L"VRC Classic — TC 設定",MB_OK|MB_ICONINFORMATION);
            return 0;
        }
        if (notify==BN_CLICKED) {
            switch(id) {
            case IDC_CFG_AUTO_REFRESH: send(IDM_AUTO_REFRESH); return 0;
            case IDC_CFG_MINIMIZE_TRAY: send(IsDlgButtonChecked(hwnd,id)==BST_CHECKED?IDM_MINIMIZE_TRAY:IDM_MINIMIZE_TASKBAR); return 0;
            case IDC_CFG_CLOSE_TRAY: send(IsDlgButtonChecked(hwnd,id)==BST_CHECKED?IDM_CLOSE_TRAY:IDM_CLOSE_EXIT); return 0;
            case IDC_CFG_STARTUP: send(IDM_RUN_AT_STARTUP); return 0;
            case IDC_CFG_WORLD_IMAGES: send(IDM_SHOW_WORLD_IMAGES); return 0;
            case IDC_CFG_GROUP_IMAGES: send(IDM_SHOW_GROUP_IMAGES); return 0;
            case IDC_CFG_ROOM_IMAGES: send(IDM_SHOW_ROOM_IMAGES); return 0;
            case IDC_CFG_PRINT_PREVIEWS: send(IDM_SHOW_PRINT_PREVIEWS); return 0;
            case IDC_CFG_RESOURCE_PREVIEWS: send(IDM_SHOW_RESOURCE_PREVIEWS); return 0;
            case IDC_CFG_FRIEND_IMAGES: send(IDM_SHOW_FRIEND_IMAGES); return 0;
            case IDC_CFG_IMAGE_CACHE: send(IDM_IMAGE_CACHE_ENABLE); return 0;
            case IDC_CFG_UNFRIEND: send(IDM_SHOW_UNFRIEND); return 0;
            case IDC_CFG_BLOCK: send(IDM_SHOW_BLOCK); return 0;
            case IDC_CFG_COL_FRIEND_ADDED: send(IDM_COLUMN_FRIEND_ADDED); return 0;
            case IDC_CFG_COL_DATE_JOINED: send(IDM_COLUMN_DATE_JOINED); return 0;
            case IDC_CFG_COL_VRCPLUS: send(IDM_COLUMN_VRCPLUS); return 0;
            case IDC_CFG_COL_FAVORITE: send(IDM_COLUMN_FAVORITE); return 0;
            case IDC_CFG_COL_FAVORITE_FOLDERS: send(IDM_COLUMN_FAVORITE_FOLDERS); return 0;
            case IDC_CFG_COL_LAST_LOGIN: send(IDM_COLUMN_LAST_LOGIN); return 0;
            case IDC_CFG_COL_DISCORD: send(IDM_COLUMN_DISCORD); return 0;
            case IDC_CFG_PROXY: SendMessageW(gMain,WM_COMMAND,IDM_PROXY_SETTINGS,0); return 0;
            case IDC_CFG_SOUND: SendMessageW(gMain,WM_COMMAND,IDM_NOTIFICATION_SOUND_SETTINGS,0); return 0;
            case IDC_CFG_CLEAR_ACTIVITY: SendMessageW(gMain,WM_COMMAND,IDM_CLEAR_ACTIVITY,0); return 0;
            }
        }
        break;
    }
    case WM_CLOSE: DestroyWindow(hwnd); return 0;
    case WM_NCDESTROY:
        if (gActivityDeleteArmed) resetActivityDeleteArm();
        gSettingsWindow=nullptr; gSettingsTab=nullptr; gBirthdaySoundPathEdit=nullptr; gSettingsPageControls.clear(); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
void openSettingsWindow() {
    if (gSettingsWindow && IsWindow(gSettingsWindow)) { ShowWindow(gSettingsWindow,SW_SHOW); SetForegroundWindow(gSettingsWindow); refreshSettingsWindowState(); return; }
    static bool registered=false;
    if (!registered) {
        WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc=SettingsWindowProc; wc.hInstance=GetModuleHandleW(nullptr);
        wc.hCursor=LoadCursorW(nullptr,IDC_ARROW); wc.hbrBackground=reinterpret_cast<HBRUSH>(COLOR_BTNFACE+1);
        wc.lpszClassName=L"VRCClassicTabbedSettingsWindow";
        if (!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return;
        registered=true;
    }
    HWND window=CreateWindowExW(WS_EX_APPWINDOW|WS_EX_CONTROLPARENT,L"VRCClassicTabbedSettingsWindow",
        uiText(L"VRC Classic — 程式設定").c_str(),WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,920,640,gMain,nullptr,GetModuleHandleW(nullptr),nullptr);
    if (!window) return;
    if (VrcClassicIsCustomTheme(gUiTheme)) applySecondaryWindowTheme(window, true);
    ShowWindow(window,SW_SHOW); UpdateWindow(window);
}

bool loadValentineBitmapResource(int resourceId, std::unique_ptr<Gdiplus::Bitmap>& bitmap, IStream*& streamHold) {
    if (bitmap) return true;
    HMODULE module = GetModuleHandleW(nullptr);
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(resourceId), RT_RCDATA);
    if (!resource) return false;
    HGLOBAL loaded = LoadResource(module, resource);
    const DWORD size = SizeofResource(module, resource);
    const void* bytes = loaded ? LockResource(loaded) : nullptr;
    if (!bytes || size == 0) return false;
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!memory) return false;
    void* target = GlobalLock(memory);
    if (!target) { GlobalFree(memory); return false; }
    memcpy(target, bytes, size);
    GlobalUnlock(memory);
    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(memory, TRUE, &stream))) { GlobalFree(memory); return false; }
    std::unique_ptr<Gdiplus::Bitmap> candidate;
    try {
        candidate.reset(new Gdiplus::Bitmap(stream));
    } catch (...) {
        stream->Release();
        return false;
    }
    if (!candidate || candidate->GetLastStatus() != Gdiplus::Ok ||
        candidate->GetWidth() == 0 || candidate->GetHeight() == 0) {
        stream->Release();
        return false;
    }
    streamHold = stream;
    bitmap = std::move(candidate);
    return true;
}

void loadValentineThemeResources() {
    loadValentineBitmapResource(IDR_VALENTINE_HEADER, gValentineHeaderBitmap, gValentineHeaderStream);
    loadValentineBitmapResource(IDR_VALENTINE_WATERMARK, gValentineWatermarkBitmap, gValentineWatermarkStream);
    loadValentineBitmapResource(IDR_VALENTINE_BUTTON, gValentineButtonBitmap, gValentineButtonStream);
    loadValentineBitmapResource(IDR_VALENTINE_MENU, gValentineMenuBitmap, gValentineMenuStream);
    loadValentineBitmapResource(IDR_VALENTINE_TRANSFER_COMPUTER,
        gValentineTransferComputerBitmap, gValentineTransferComputerStream);
    loadValentineBitmapResource(IDR_VALENTINE_TRANSFER_SERVER,
        gValentineTransferServerBitmap, gValentineTransferServerStream);
    const int artworkIds[kImportedSkinCount] = { IDR_SKIN_ART_XMAS2008BLUE, IDR_SKIN_ART_PUMPKIN,
        IDR_SKIN_ART_SUMMER2008, IDR_SKIN_ART_SPRINGTIME, IDR_SKIN_ART_MONEYTWINS,
        IDR_SKIN_ART_DARKSIDE, IDR_SKIN_ART_OFFICE2007PINK, IDR_SKIN_ART_CARAMEL };
    const int buttonIds[kImportedSkinCount] = { IDR_SKIN_BUTTONS_XMAS2008BLUE, IDR_SKIN_BUTTONS_PUMPKIN,
        IDR_SKIN_BUTTONS_SUMMER2008, IDR_SKIN_BUTTONS_SPRINGTIME, IDR_SKIN_BUTTONS_MONEYTWINS,
        IDR_SKIN_BUTTONS_DARKSIDE, IDR_SKIN_BUTTONS_OFFICE2007PINK, IDR_SKIN_BUTTONS_CARAMEL };
    const int chromeHeaderIds[kImportedSkinCount] = { IDR_SKIN_CHROME_HEADER_XMAS2008BLUE,
        IDR_SKIN_CHROME_HEADER_PUMPKIN, IDR_SKIN_CHROME_HEADER_SUMMER2008,
        IDR_SKIN_CHROME_HEADER_SPRINGTIME, IDR_SKIN_CHROME_HEADER_MONEYTWINS,
        IDR_SKIN_CHROME_HEADER_DARKSIDE, 0, IDR_SKIN_CHROME_HEADER_CARAMEL };
    const int chromeMenuIds[kImportedSkinCount] = { IDR_SKIN_CHROME_MENU_XMAS2008BLUE,
        IDR_SKIN_CHROME_MENU_PUMPKIN, IDR_SKIN_CHROME_MENU_SUMMER2008,
        IDR_SKIN_CHROME_MENU_SPRINGTIME, IDR_SKIN_CHROME_MENU_MONEYTWINS,
        IDR_SKIN_CHROME_MENU_DARKSIDE, 0, IDR_SKIN_CHROME_MENU_CARAMEL };
    for (size_t i = 0; i < kImportedSkinCount; ++i) {
        loadValentineBitmapResource(artworkIds[i], gImportedSkinArtwork[i], gImportedSkinArtworkStreams[i]);
        loadValentineBitmapResource(buttonIds[i], gImportedSkinButtons[i], gImportedSkinButtonStreams[i]);
        if (chromeHeaderIds[i])
            loadValentineBitmapResource(chromeHeaderIds[i], gImportedSkinChromeHeader[i], gImportedSkinChromeHeaderStreams[i]);
        if (chromeMenuIds[i])
            loadValentineBitmapResource(chromeMenuIds[i], gImportedSkinChromeMenu[i], gImportedSkinChromeMenuStreams[i]);
    }
}

bool usesSkinnedMainChrome(int themeId) {
    // Keep WindowsUI and OFFICE2007PINK's existing native title/menu bars.
    // VALENTINE and every other imported skin get their own non-client artwork.
    return VrcClassicIsThemeIdValid(themeId) &&
        themeId != VRC_THEME_CLASSIC &&
        themeId != VRC_THEME_OFFICE2007PINK;
}

COLORREF importedThemeCaptionText(int themeId) {
    switch (themeId) {
    case VRC_THEME_XMAS2008BLUE: return RGB(12, 43, 75);
    case VRC_THEME_PUMPKIN: return RGB(255, 242, 211);
    case VRC_THEME_SUMMER2008: return RGB(58, 43, 69);
    case VRC_THEME_SPRINGTIME: return RGB(39, 68, 26);
    case VRC_THEME_MONEYTWINS: return RGB(12, 39, 73);
    case VRC_THEME_DARKSIDE: return RGB(247, 243, 224);
    case VRC_THEME_CARAMEL: return RGB(63, 45, 22);
    default: {
        const VrcThemePalette palette = VrcClassicGetThemePalette(themeId);
        return palette.headerText;
    }
    }
}

COLORREF importedThemeMenuText(int themeId) {
    // Menu strips do not always share the caption strip's luminance. Keep each
    // foreground paired with the extracted menu artwork rather than reusing a
    // caption colour that can disappear over the lighter/darker menu texture.
    switch (themeId) {
    case VRC_THEME_XMAS2008BLUE: return RGB(12, 43, 75);
    case VRC_THEME_PUMPKIN: return RGB(35, 20, 4);
    case VRC_THEME_SUMMER2008: return RGB(48, 34, 61);
    case VRC_THEME_SPRINGTIME: return RGB(35, 62, 23);
    case VRC_THEME_MONEYTWINS: return RGB(8, 31, 61);
    case VRC_THEME_DARKSIDE: return RGB(247, 243, 224);
    case VRC_THEME_CARAMEL: return RGB(63, 45, 22);
    default: return importedThemeCaptionText(themeId);
    }
}

std::wstring menuItemDisplayText(HMENU menu, int position) {
    wchar_t buffer[256]{};
    const int length = GetMenuStringW(menu, static_cast<UINT>(position), buffer,
        static_cast<int>(std::size(buffer)), MF_BYPOSITION);
    std::wstring text(buffer, length > 0 ? static_cast<size_t>(length) : 0);
    // The custom caption does not show mnemonic underlines. Drop the ampersand
    // markers and leave the mnemonic letter in its conventional parentheses.
    text.erase(std::remove(text.begin(), text.end(), L'&'), text.end());
    return text;
}

// SM_CXPADDEDBORDER is a single system metric shared by both axes;
// Windows exposes one padded-border metric for the caption frame; use it on both axes.
int valentineFrameBorderX() {
    const int frame = static_cast<int>(GetSystemMetrics(SM_CXSIZEFRAME));
    const int padded = static_cast<int>(GetSystemMetrics(SM_CXPADDEDBORDER));
    return (std::max)(4, frame + padded);
}

int valentineFrameBorderY() {
    const int frame = static_cast<int>(GetSystemMetrics(SM_CYSIZEFRAME));
    const int padded = static_cast<int>(GetSystemMetrics(SM_CXPADDEDBORDER));
    return (std::max)(4, frame + padded);
}

std::vector<RECT> getValentineMenuItemRects(HWND hwnd, int windowWidth) {
    std::vector<RECT> rects;
    if (!gMainMenu) return rects;
    HDC dc = GetWindowDC(hwnd);
    if (!dc) return rects;
    HFONT font = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    HGDIOBJ oldFont = SelectObject(dc, font);
    const int borderX = valentineFrameBorderX();
    const int borderY = valentineFrameBorderY();
    int x = borderX + 8;
    const int y = borderY + kValentineCaptionHeight;
    const int h = kValentineMenuHeight;
    const int count = GetMenuItemCount(gMainMenu);
    for (int i = 0; i < count; ++i) {
        const std::wstring label = menuItemDisplayText(gMainMenu, i);
        SIZE size{};
        GetTextExtentPoint32W(dc, label.c_str(), static_cast<int>(label.size()), &size);
        const int measuredWidth = static_cast<int>(size.cx);
        const int width = (std::max)(44, measuredWidth + 24);
        rects.push_back(RECT{x, y, std::min(windowWidth - borderX, x + width), y + h});
        x += width;
    }
    SelectObject(dc, oldFont);
    ReleaseDC(hwnd, dc);
    return rects;
}

void drawValentineButtonSprite(Gdiplus::Graphics& graphics, const Gdiplus::Rect& target, bool pressed) {
    if (!gValentineButtonBitmap || target.Width <= 0 || target.Height <= 0) return;
    const int sourceWidth = static_cast<int>(gValentineButtonBitmap->GetWidth());
    const int sourceHeight = static_cast<int>(gValentineButtonBitmap->GetHeight()) / 2;
    if (sourceWidth <= 0 || sourceHeight <= 0) return;

    // The supplied sprite contains two 38x21 states. Keep its rounded corners
    // intact and stretch only the middle cells so large controls do not look blurry.
    const int sourceCapX = std::min(6, sourceWidth / 3);
    const int sourceCapY = std::min(6, sourceHeight / 3);
    const int destCapX = std::min(sourceCapX, target.Width / 2);
    const int destCapY = std::min(sourceCapY, target.Height / 2);
    const int srcX[4] = { 0, sourceCapX, sourceWidth - sourceCapX, sourceWidth };
    const int srcY[4] = { 0, sourceCapY, sourceHeight - sourceCapY, sourceHeight };
    const int dstX[4] = { target.X, target.X + destCapX, target.X + target.Width - destCapX, target.X + target.Width };
    const int dstY[4] = { target.Y, target.Y + destCapY, target.Y + target.Height - destCapY, target.Y + target.Height };
    const int stateY = pressed ? sourceHeight : 0;

    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            const int sw = srcX[col + 1] - srcX[col];
            const int sh = srcY[row + 1] - srcY[row];
            const int dw = dstX[col + 1] - dstX[col];
            const int dh = dstY[row + 1] - dstY[row];
            if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) continue;
            graphics.DrawImage(gValentineButtonBitmap.get(),
                Gdiplus::Rect(dstX[col], dstY[row], dw, dh),
                srcX[col], stateY + srcY[row], sw, sh, Gdiplus::UnitPixel);
        }
    }
}

// Avoid a hard dependency on dwmapi.dll so the program remains compatible
// with older Windows builds where Desktop Window Manager is unavailable.
bool valentineDwmCompositionEnabled() {
    static DWORD lastCheck = 0;
    static BOOL cachedEnabled = FALSE;
    const DWORD now = GetTickCount();
    if (lastCheck == 0 || now - lastCheck > 2000) {
        lastCheck = now;
        HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
        bool releaseModule = false;
        if (!dwm) { dwm = LoadLibraryW(L"dwmapi.dll"); releaseModule = dwm != nullptr; }
        cachedEnabled = FALSE;
        if (dwm) {
            using DwmIsCompositionEnabledProc = HRESULT (WINAPI*)(BOOL*);
            auto query = reinterpret_cast<DwmIsCompositionEnabledProc>(GetProcAddress(dwm, "DwmIsCompositionEnabled"));
            if (query) {
                BOOL enabled = FALSE;
                if (SUCCEEDED(query(&enabled))) cachedEnabled = enabled;
            }
            if (releaseModule) FreeLibrary(dwm);
        }
    }
    return cachedEnabled != FALSE;
}

void invalidateLegacyThemeParent(HWND child) {
    if (valentineDwmCompositionEnabled()) return;
    HWND parent = child ? GetParent(child) : nullptr;
    if (!parent || !IsWindow(parent)) return;
    // Queue a single opaque parent repaint. Synchronous RDW_UPDATENOW plus a
    // second RDW_ALLCHILDREN pass made no-DWM view changes block on every child.
    // The normal message loop coalesces invalid regions and each child paints
    // itself when its own WM_PAINT is dispatched.
    InvalidateRect(parent, nullptr, TRUE);
    RedrawWindow(parent, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_NOCHILDREN);
}

void drawValentineButtonFace(Gdiplus::Graphics& graphics, const Gdiplus::RectF& area,
    bool hot, bool pressed, bool enabled) {
    if (area.Width <= 0 || area.Height <= 0) return;
    const Gdiplus::REAL radius = (std::min)(5.0f, (std::min)(area.Width, area.Height) / 3.0f);
    Gdiplus::GraphicsPath path;
    path.AddArc(area.X, area.Y, radius * 2, radius * 2, 180, 90);
    path.AddArc(area.X + area.Width - radius * 2, area.Y, radius * 2, radius * 2, 270, 90);
    path.AddArc(area.X + area.Width - radius * 2, area.Y + area.Height - radius * 2, radius * 2, radius * 2, 0, 90);
    path.AddArc(area.X, area.Y + area.Height - radius * 2, radius * 2, radius * 2, 90, 90);
    path.CloseFigure();

    const VrcThemePalette palette = VrcClassicGetThemePalette(VRC_THEME_VALENTINE);
    const auto toGdi = [](COLORREF color) {
        return Gdiplus::Color(255, GetRValue(color), GetGValue(color), GetBValue(color));
    };
    Gdiplus::Color top = toGdi(palette.surface);
    Gdiplus::Color bottom = toGdi(palette.surfaceAlt);
    const Gdiplus::Color edge = toGdi(palette.border);
    if (!enabled) {
        top = toGdi(palette.disabledSurface);
        bottom = toGdi(palette.window);
    } else if (pressed) {
        top = toGdi(palette.selection);
        bottom = toGdi(palette.surfaceAlt);
    } else if (hot) {
        top = toGdi(palette.surface);
        bottom = toGdi(palette.borderHighlight);
    }
    if (!valentineDwmCompositionEnabled()) {
        // Rounded/antialiased edges can expose stale background pixels on
        // classic desktops without DWM. Use an opaque square face instead.
        Gdiplus::LinearGradientBrush solidFace(area, top, bottom, Gdiplus::LinearGradientModeVertical);
        Gdiplus::Pen squareBorder(edge, 1.0f);
        graphics.FillRectangle(&solidFace, area);
        graphics.DrawRectangle(&squareBorder, area);
        return;
    }
    if (area.Width > 3.0f && area.Height > 3.0f) {
        Gdiplus::RectF shadowArea(area.X + 0.5f, area.Y + 1.0f, area.Width - 1.0f, area.Height - 1.0f);
        Gdiplus::GraphicsPath shadowPath;
        const Gdiplus::REAL shadowRadius = (std::min)(radius, (std::min)(shadowArea.Width, shadowArea.Height) / 3.0f);
        shadowPath.AddArc(shadowArea.X, shadowArea.Y, shadowRadius * 2, shadowRadius * 2, 180, 90);
        shadowPath.AddArc(shadowArea.X + shadowArea.Width - shadowRadius * 2, shadowArea.Y, shadowRadius * 2, shadowRadius * 2, 270, 90);
        shadowPath.AddArc(shadowArea.X + shadowArea.Width - shadowRadius * 2, shadowArea.Y + shadowArea.Height - shadowRadius * 2, shadowRadius * 2, shadowRadius * 2, 0, 90);
        shadowPath.AddArc(shadowArea.X, shadowArea.Y + shadowArea.Height - shadowRadius * 2, shadowRadius * 2, shadowRadius * 2, 90, 90);
        shadowPath.CloseFigure();
        Gdiplus::SolidBrush shadow(Gdiplus::Color(24, 105, 58, 72));
        graphics.FillPath(&shadow, &shadowPath);
    }
    Gdiplus::LinearGradientBrush fill(area, top, bottom, Gdiplus::LinearGradientModeVertical);
    Gdiplus::Pen border(edge, 0.85f);
    border.SetAlignment(Gdiplus::PenAlignmentInset);
    graphics.FillPath(&fill, &path);
    graphics.DrawPath(&border, &path);
    // A restrained top-edge sheen makes the button read as a finished control
    // without adding the old black Windows hover/focus outline.
    if (enabled && !pressed && area.Height > 10.0f) {
        Gdiplus::Pen sheen(Gdiplus::Color(hot ? 190 : 125, 255, 255, 255), 0.8f);
        graphics.DrawLine(&sheen, area.X + radius, area.Y + 1.0f,
            area.X + area.Width - radius, area.Y + 1.0f);
    }
}

bool drawImportedSkinButtonFace(Gdiplus::Graphics& graphics, const Gdiplus::RectF& area,
    bool hot, bool pressed, bool enabled) {
    const int index = gUiTheme - VRC_THEME_XMAS2008BLUE;
    if (index < 0 || index >= static_cast<int>(kImportedSkinCount) || !gImportedSkinButtons[index]) return false;
    Gdiplus::Bitmap* bitmap = gImportedSkinButtons[index].get();
    const int sourceW = static_cast<int>(bitmap->GetWidth());
    const int sourceH = static_cast<int>(bitmap->GetHeight());
    const int cellH = sourceH / 3;
    if (sourceW <= 8 || cellH <= 8 || area.Width <= 1.0f || area.Height <= 1.0f) return false;
    // A malformed or unexpectedly dark Pumpkin skin resource must never leave
    // all buttons black. Use the built-in warm palette fallback in that case.
    if (gUiTheme == VRC_THEME_PUMPKIN) {
        Gdiplus::Color sample{};
        if (bitmap->GetPixel(sourceW / 2, cellH / 2, &sample) != Gdiplus::Ok ||
            (static_cast<int>(sample.GetR()) + sample.GetG() + sample.GetB()) / 3 < 105)
            return false;
    }
    const int state = !enabled ? 0 : (pressed ? 2 : (hot ? 1 : 0));
    const int borderX = (std::min)(6, sourceW / 4);
    const int borderY = (std::min)(5, cellH / 3);
    const int sx[3] = { 0, borderX, sourceW - borderX };
    const int sw[3] = { borderX, sourceW - borderX * 2, borderX };
    const float dx[3] = { area.X, area.X + borderX, area.X + area.Width - borderX };
    const float dw[3] = { static_cast<float>(borderX), (std::max)(0.0f, area.Width - borderX * 2), static_cast<float>(borderX) };
    const int sy[3] = { state * cellH, state * cellH + borderY, (state + 1) * cellH - borderY };
    const int sh[3] = { borderY, cellH - borderY * 2, borderY };
    const float dy[3] = { area.Y, area.Y + borderY, area.Y + area.Height - borderY };
    const float dh[3] = { static_cast<float>(borderY), (std::max)(0.0f, area.Height - borderY * 2), static_cast<float>(borderY) };
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
            if (sw[col] <= 0 || sh[row] <= 0 || dw[col] <= 0 || dh[row] <= 0) continue;
            graphics.DrawImage(bitmap, Gdiplus::RectF(dx[col], dy[row], dw[col], dh[row]),
                sx[col], sy[row], sw[col], sh[row], Gdiplus::UnitPixel);
        }
    }
    return true;
}

void drawThemeButtonFace(Gdiplus::Graphics& graphics, const Gdiplus::RectF& area,
    bool hot, bool pressed, bool enabled) {
    if (gUiTheme == VRC_THEME_VALENTINE) {
        drawValentineButtonFace(graphics, area, hot, pressed, enabled);
        return;
    }
    const int index = gUiTheme - VRC_THEME_XMAS2008BLUE;
    if (index >= 0 && index < static_cast<int>(kImportedSkinCount) && gImportedSkinButtons[index] &&
        drawImportedSkinButtonFace(graphics, area, hot, pressed, enabled)) {
        return;
    }
    const VrcThemePalette p = VrcClassicGetThemePalette(gUiTheme);
    Gdiplus::Color top(255, GetRValue(p.surface), GetGValue(p.surface), GetBValue(p.surface));
    Gdiplus::Color bottom(255, GetRValue(p.surfaceAlt), GetGValue(p.surfaceAlt), GetBValue(p.surfaceAlt));
    if (!enabled) { top = Gdiplus::Color(255, GetRValue(p.disabledSurface), GetGValue(p.disabledSurface), GetBValue(p.disabledSurface)); bottom = top; }
    else if (pressed) { top = Gdiplus::Color(255, GetRValue(p.selection), GetGValue(p.selection), GetBValue(p.selection)); bottom = top; }
    else if (hot) { top = Gdiplus::Color(255, GetRValue(p.borderHighlight), GetGValue(p.borderHighlight), GetBValue(p.borderHighlight)); }
    Gdiplus::RectF face(area.X + 0.5f, area.Y + 0.5f, (std::max)(1.0f, area.Width - 1.0f), (std::max)(1.0f, area.Height - 1.0f));
    Gdiplus::LinearGradientBrush fill(face, top, bottom, Gdiplus::LinearGradientModeVertical);
    Gdiplus::Pen edge(Gdiplus::Color(255, GetRValue(p.border), GetGValue(p.border), GetBValue(p.border)), 1.0f);
    graphics.FillRectangle(&fill, face);
    graphics.DrawRectangle(&edge, face.X, face.Y, face.Width, face.Height);
}

void drawValentineCaptionButton(Gdiplus::Graphics& graphics, const RECT& rect, int kind, bool hot, bool pressed) {
    const Gdiplus::RectF area(static_cast<Gdiplus::REAL>(rect.left), static_cast<Gdiplus::REAL>(rect.top),
        static_cast<Gdiplus::REAL>(rect.right - rect.left), static_cast<Gdiplus::REAL>(rect.bottom - rect.top));
    drawValentineButtonFace(graphics, area, hot, pressed, true);
    Gdiplus::Pen glyph(kind == 2 ? Gdiplus::Color(255, 176, 55, 80) : Gdiplus::Color(255, 120, 75, 91), 1.5f);
    const float cx = static_cast<float>(rect.left + rect.right) / 2.0f;
    const float cy = static_cast<float>(rect.top + rect.bottom) / 2.0f;
    if (kind == 0) {
        graphics.DrawLine(&glyph, cx - 5, cy + 2, cx + 5, cy + 2);
    } else if (kind == 1) {
        graphics.DrawRectangle(&glyph, Gdiplus::RectF(cx - 5, cy - 5, 10, 10));
    } else {
        graphics.DrawLine(&glyph, cx - 4, cy - 4, cx + 4, cy + 4);
        graphics.DrawLine(&glyph, cx + 4, cy - 4, cx - 4, cy + 4);
    }
}

void drawValentineHeaderTexture(Gdiplus::Graphics& graphics, int x, int y, int width, int height) {
    // Keep the 481px artwork at native horizontal scale. The former full-width
    // stretch made the flowers/hearts noticeably wider on the main window.
    // Extend the sampled edge colors into the unused sides instead of tiling
    // this non-seamless artwork; secondary windows use the exact same rule.
    if (!gValentineHeaderBitmap || width <= 0 || height <= 0) return;
    const int imageWidth = static_cast<int>(gValentineHeaderBitmap->GetWidth());
    const int imageHeight = static_cast<int>(gValentineHeaderBitmap->GetHeight());
    if (imageWidth <= 0 || imageHeight <= 0) return;
    const int sourceY = (std::min)(65, (std::max)(0, imageHeight - height));
    const int sourceHeight = (std::min)(height, imageHeight - sourceY);
    if (sourceHeight <= 0) return;

    const double scale = (std::min)(1.0, static_cast<double>(width) / imageWidth);
    const int drawWidth = (std::max)(1, static_cast<int>(imageWidth * scale + 0.5));
    const int drawHeight = (std::max)(1, static_cast<int>(sourceHeight * scale + 0.5));
    const int drawX = x + (width - drawWidth) / 2;
    const int drawY = y + (height - drawHeight) / 2;

    // Sample both vertical edges of the cropped banner. A two-sided gradient
    // extends those colors to the window edges, avoiding seams and stretching.
    ULONGLONG leftR = 0, leftG = 0, leftB = 0;
    ULONGLONG rightR = 0, rightG = 0, rightB = 0;
    int samples = 0;
    for (int row = sourceY; row < sourceY + sourceHeight; ++row) {
        Gdiplus::Color leftPixel, rightPixel;
        if (gValentineHeaderBitmap->GetPixel(0, row, &leftPixel) == Gdiplus::Ok &&
            gValentineHeaderBitmap->GetPixel(imageWidth - 1, row, &rightPixel) == Gdiplus::Ok) {
            leftR += leftPixel.GetR(); leftG += leftPixel.GetG(); leftB += leftPixel.GetB();
            rightR += rightPixel.GetR(); rightG += rightPixel.GetG(); rightB += rightPixel.GetB();
            ++samples;
        }
    }
    const VrcThemePalette palette = VrcClassicGetThemePalette(VRC_THEME_VALENTINE);
    const Gdiplus::Color baseColor(255, GetRValue(palette.header), GetGValue(palette.header), GetBValue(palette.header));
    Gdiplus::Color leftColor = baseColor, rightColor = baseColor;
    if (samples > 0) {
        leftColor = Gdiplus::Color(255, static_cast<BYTE>(leftR / samples),
            static_cast<BYTE>(leftG / samples), static_cast<BYTE>(leftB / samples));
        rightColor = Gdiplus::Color(255, static_cast<BYTE>(rightR / samples),
            static_cast<BYTE>(rightG / samples), static_cast<BYTE>(rightB / samples));
    }
    if (drawX > x) {
        Gdiplus::Rect leftArea(x, y, drawX - x, height);
        Gdiplus::LinearGradientBrush leftFill(leftArea, baseColor, leftColor, Gdiplus::LinearGradientModeHorizontal);
        graphics.FillRectangle(&leftFill, leftArea);
    }
    const int imageRight = drawX + drawWidth;
    if (imageRight < x + width) {
        Gdiplus::Rect rightArea(imageRight, y, x + width - imageRight, height);
        Gdiplus::LinearGradientBrush rightFill(rightArea, rightColor, baseColor, Gdiplus::LinearGradientModeHorizontal);
        graphics.FillRectangle(&rightFill, rightArea);
    }

    Gdiplus::ImageAttributes attributes;
    Gdiplus::ColorMatrix matrix{};
    matrix.m[0][0] = 1.0f; matrix.m[1][1] = 1.0f; matrix.m[2][2] = 1.0f;
    matrix.m[3][3] = 0.96f; matrix.m[4][4] = 1.0f;
    attributes.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);
    graphics.DrawImage(gValentineHeaderBitmap.get(),
        Gdiplus::Rect(drawX, drawY, drawWidth, drawHeight),
        0, sourceY, imageWidth, sourceHeight, Gdiplus::UnitPixel, &attributes);
}

void drawValentineChromeTexture(Gdiplus::Graphics& graphics, int x, int y, int width, int height) {
    // The menu texture is a truly seamless 167x24 tile (its left and right
    // edge pixels match). Repeat at native width; never stretch it across the
    // full menu bar, which distorted the heart pattern on wide windows.
    if (!gValentineMenuBitmap || width <= 0 || height <= 0) return;
    const int tileWidth = static_cast<int>(gValentineMenuBitmap->GetWidth());
    const int tileHeight = static_cast<int>(gValentineMenuBitmap->GetHeight());
    if (tileWidth <= 0 || tileHeight <= 0) return;
    const int drawHeight = (std::min)(tileHeight, height);
    const int sourceY = (tileHeight - drawHeight) / 2;
    const int drawY = y + (height - drawHeight) / 2;
    Gdiplus::ImageAttributes attributes;
    Gdiplus::ColorMatrix matrix{};
    matrix.m[0][0] = 1.0f; matrix.m[1][1] = 1.0f; matrix.m[2][2] = 1.0f;
    matrix.m[3][3] = 0.78f; matrix.m[4][4] = 1.0f;
    attributes.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);
    for (int offset = 0; offset < width; offset += tileWidth) {
        const int partWidth = (std::min)(tileWidth, width - offset);
        graphics.DrawImage(gValentineMenuBitmap.get(),
            Gdiplus::Rect(x + offset, drawY, partWidth, drawHeight),
            0, sourceY, partWidth, drawHeight, Gdiplus::UnitPixel, &attributes);
    }
}

void paintValentineNonClient(HWND hwnd) {
    if (gUiTheme != VRC_THEME_VALENTINE) return;
    RECT windowRect{};
    if (!GetWindowRect(hwnd, &windowRect)) return;
    const int width = windowRect.right - windowRect.left;
    const int height = windowRect.bottom - windowRect.top;
    if (width <= 0 || height <= 0) return;
    const int borderX = valentineFrameBorderX();
    const int borderY = valentineFrameBorderY();
    HDC dc = GetWindowDC(hwnd);
    if (!dc) return;
    HFONT menuFont = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    HGDIOBJ oldMenuFont = SelectObject(dc, menuFont);
    RECT chrome{borderX, borderY, width - borderX, borderY + kValentineChromeHeight};
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    HBRUSH base = CreateSolidBrush(palette.header);
    FillRect(dc, &chrome, base);
    DeleteObject(base);
    {
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
            ? Gdiplus::InterpolationModeHighQualityBicubic : Gdiplus::InterpolationModeBilinear);
        // Use the original banner artwork for the caption and the compact
        // 167x24 strip only for the menu row. Both are drawn at native height.
        drawValentineHeaderTexture(graphics, borderX, borderY,
            width - borderX * 2, kValentineCaptionHeight);
        drawValentineChromeTexture(graphics, borderX, borderY + kValentineCaptionHeight,
            width - borderX * 2, kValentineMenuHeight);
        if (!gValentineHeaderBitmap && !gValentineMenuBitmap) {
            Gdiplus::LinearGradientBrush fallback(
                Gdiplus::Rect(borderX, borderY, width - borderX * 2, kValentineChromeHeight),
                Gdiplus::Color(255, 255, 232, 238), Gdiplus::Color(255, 231, 185, 200),
                Gdiplus::LinearGradientModeVertical);
            graphics.FillRectangle(&fallback, borderX, borderY, width - borderX * 2, kValentineChromeHeight);
        }
        const int menuTop = borderY + kValentineCaptionHeight;
        const int menuBottom = menuTop + kValentineMenuHeight;
        const std::vector<RECT> menuRects = getValentineMenuItemRects(hwnd, width);
        for (size_t i = 0; i < menuRects.size(); ++i) {
            const RECT& item = menuRects[i];
            if (static_cast<int>(i) == gValentineHotMenuItem) {
                Gdiplus::Rect hot(item.left, item.top + 2, item.right - item.left, item.bottom - item.top - 4);
                Gdiplus::LinearGradientBrush hotFill(hot, Gdiplus::Color(150, 255, 255, 255),
                    Gdiplus::Color(170, 245, 190, 207), Gdiplus::LinearGradientModeVertical);
                Gdiplus::Pen hotBorder(Gdiplus::Color(190, GetRValue(palette.borderHighlight),
                    GetGValue(palette.borderHighlight), GetBValue(palette.borderHighlight)), 1.0f);
                graphics.FillRectangle(&hotFill, hot);
                graphics.DrawRectangle(&hotBorder, hot);
            }
            const std::wstring label = menuItemDisplayText(gMainMenu, static_cast<int>(i));
            RECT textRect = item;
            textRect.left += 12; textRect.right -= 8;
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, palette.headerText);
            DrawTextW(dc, label.c_str(), static_cast<int>(label.size()), &textRect,
                DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
        Gdiplus::Pen separator(Gdiplus::Color(210, 194, 145, 161), 1.0f);
        graphics.DrawLine(&separator, static_cast<Gdiplus::REAL>(borderX),
            static_cast<Gdiplus::REAL>(menuBottom - 1), static_cast<Gdiplus::REAL>(width - borderX),
            static_cast<Gdiplus::REAL>(menuBottom - 1));

        const int buttonW = 38, buttonH = 20, gap = 3;
        const int right = width - borderX - 7;
        RECT closeRect{right - buttonW, borderY + 5, right, borderY + 5 + buttonH};
        RECT maxRect{closeRect.left - gap - buttonW, closeRect.top, closeRect.left - gap, closeRect.bottom};
        RECT minRect{maxRect.left - gap - buttonW, closeRect.top, maxRect.left - gap, closeRect.bottom};
        drawValentineCaptionButton(graphics, minRect, 0, gValentineHotCaptionButton == 1, false);
        drawValentineCaptionButton(graphics, maxRect, 1, gValentineHotCaptionButton == 2, IsZoomed(hwnd) != FALSE);
        drawValentineCaptionButton(graphics, closeRect, 2, gValentineHotCaptionButton == 3, false);

        HICON icon = reinterpret_cast<HICON>(SendMessageW(hwnd, WM_GETICON, ICON_SMALL, 0));
        if (!icon) icon = reinterpret_cast<HICON>(SendMessageW(hwnd, WM_GETICON, ICON_BIG, 0));
        if (!icon) icon = gAppIconSmall;
        if (!icon) icon = LoadIconW(nullptr, IDI_APPLICATION);
        if (icon) DrawIconEx(dc, borderX + 8, borderY + 7, icon, 18, 18, 0, nullptr, DI_NORMAL);
        wchar_t title[256]{};
        GetWindowTextW(hwnd, title, static_cast<int>(std::size(title)));
        RECT titleRect{borderX + 32, borderY + 1, minRect.left - 8, borderY + kValentineCaptionHeight - 1};
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, palette.headerText);
        HFONT titleFont = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldTitleFont = SelectObject(dc, titleFont);
        DrawTextW(dc, title, -1, &titleRect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        SelectObject(dc, oldTitleFont);
    }
    HPEN pen = CreatePen(PS_SOLID, 1, VrcClassicGetThemePalette(VRC_THEME_VALENTINE).border);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Rectangle(dc, 0, 0, width, height);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
    SelectObject(dc, oldMenuFont);
    ReleaseDC(hwnd, dc);
}

int valentineMenuIndexAt(HWND hwnd, POINT screenPoint) {
    if (!gMainMenu) return -1;
    RECT wr{}; if (!GetWindowRect(hwnd, &wr)) return -1;
    const int by = valentineFrameBorderY();
    const int localY = screenPoint.y - wr.top;
    if (localY < by + kValentineCaptionHeight || localY >= by + kValentineChromeHeight) return -1;
    const std::vector<RECT> rects = getValentineMenuItemRects(hwnd, wr.right - wr.left);
    const int localX = screenPoint.x - wr.left;
    for (size_t i = 0; i < rects.size(); ++i) {
        if (localX >= rects[i].left && localX < rects[i].right) return static_cast<int>(i);
    }
    return -1;
}

void openValentineMenuAt(HWND hwnd, POINT screenPoint) {
    const int index = valentineMenuIndexAt(hwnd, screenPoint);
    if (index < 0 || !gMainMenu) return;
    HMENU popup = GetSubMenu(gMainMenu, index);
    if (!popup) return;
    RECT wr{}; GetWindowRect(hwnd, &wr);
    const int by = valentineFrameBorderY();
    const std::vector<RECT> rects = getValentineMenuItemRects(hwnd, wr.right - wr.left);
    if (index >= static_cast<int>(rects.size())) return;
    const RECT& item = rects[index];
    applyPopupMenuTheme(popup);
                        TrackPopupMenu(popup, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
        wr.left + item.left, wr.top + by + kValentineChromeHeight, 0, hwnd, nullptr);
}

void paintValentineButton(HWND button, HDC dc) {
    RECT rc{}; GetClientRect(button, &rc);
    const LONG_PTR style = GetWindowLongPtrW(button, GWL_STYLE);
    const UINT type = static_cast<UINT>(style & BS_TYPEMASK);
    if (type == BS_GROUPBOX || type == BS_OWNERDRAW) return;
    const int width = rc.right - rc.left, height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    // Imported button PNGs include transparent rounded corners. Child buttons
    // suppress WM_ERASEBKGND, so explicitly paint a theme-colored underlay before
    // alpha-compositing the sprite; otherwise untouched pixels can appear black.
    HBRUSH underlay = CreateSolidBrush(palette.surface);
    if (underlay) { FillRect(dc, &rc, underlay); DeleteObject(underlay); }
    HFONT buttonFont = reinterpret_cast<HFONT>(SendMessageW(button, WM_GETFONT, 0, 0));
    if (!buttonFont) buttonFont = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    HGDIOBJ oldButtonFont = SelectObject(dc, buttonFont);
    Gdiplus::Graphics graphics(dc);
    graphics.SetSmoothingMode(valentineDwmCompositionEnabled()
        ? Gdiplus::SmoothingModeAntiAlias : Gdiplus::SmoothingModeNone);
    graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
        ? Gdiplus::InterpolationModeHighQualityBicubic : Gdiplus::InterpolationModeBilinear);
    const bool enabled = IsWindowEnabled(button) != FALSE;
    const bool pushed = (SendMessageW(button, BM_GETSTATE, 0, 0) & BST_PUSHED) != 0;
    POINT cursor{};
    RECT buttonScreenRect{};
    const bool hot = GetCursorPos(&cursor) && GetWindowRect(button, &buttonScreenRect) &&
        PtInRect(&buttonScreenRect, cursor) != FALSE;
    if (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX || type == BS_3STATE || type == BS_AUTO3STATE ||
        type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON) {
        const bool radio = type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON;
        const int box = std::min(15, height - 4);
        const int top = (height - box) / 2;
        Gdiplus::RectF mark(3.0f, static_cast<Gdiplus::REAL>(top), static_cast<Gdiplus::REAL>(box), static_cast<Gdiplus::REAL>(box));
        Gdiplus::LinearGradientBrush fill(mark, Gdiplus::Color(255, 255, 255, 255),
            Gdiplus::Color(255, 244, 217, 224), Gdiplus::LinearGradientModeVertical);
        Gdiplus::Pen border(Gdiplus::Color(255, GetRValue(palette.border),
            GetGValue(palette.border), GetBValue(palette.border)), 1.0f);
        if (radio) { graphics.FillEllipse(&fill, mark); graphics.DrawEllipse(&border, mark); }
        else { graphics.FillRectangle(&fill, mark); graphics.DrawRectangle(&border, mark.X, mark.Y, mark.Width, mark.Height); }
        const LRESULT check = SendMessageW(button, BM_GETCHECK, 0, 0);
        if (check == BST_CHECKED || check == BST_INDETERMINATE) {
            Gdiplus::Pen tick(Gdiplus::Color(255, GetRValue(palette.headerText),
                GetGValue(palette.headerText), GetBValue(palette.headerText)), 2.0f);
            if (radio) {
                Gdiplus::SolidBrush radioFill(Gdiplus::Color(255, GetRValue(palette.header),
                    GetGValue(palette.header), GetBValue(palette.header)));
                graphics.FillEllipse(&radioFill, mark.X + 4, mark.Y + 4, mark.Width - 8, mark.Height - 8);
            } else {
                graphics.DrawLine(&tick, mark.X + 3, mark.Y + 8, mark.X + 6, mark.Y + 11);
                graphics.DrawLine(&tick, mark.X + 6, mark.Y + 11, mark.X + 12, mark.Y + 4);
            }
        }
        wchar_t text[512]{}; GetWindowTextW(button, text, static_cast<int>(std::size(text)));
        RECT textRect{box + 8, 0, width - 2, height};
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, enabled ? palette.text : palette.mutedText);
        DrawTextW(dc, text, -1, &textRect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    } else {
        drawThemeButtonFace(graphics,
            Gdiplus::RectF(0.5f, 0.5f, static_cast<Gdiplus::REAL>(width - 1), static_cast<Gdiplus::REAL>(height - 1)),
            hot, pushed, enabled);
        wchar_t text[512]{}; GetWindowTextW(button, text, static_cast<int>(std::size(text)));
        RECT textRect{4, 1, width - 4, height - 1};
        SetBkMode(dc, TRANSPARENT); SetTextColor(dc, enabled ? palette.text : palette.mutedText);
        DrawTextW(dc, text, -1, &textRect, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_END_ELLIPSIS);
    }
    SelectObject(dc, oldButtonFont);
}

LRESULT CALLBACK ValentineButtonSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineButtonSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_NCPAINT) return 0;
    if (msg == WM_NCACTIVATE) return 1;
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (dc) paintValentineButton(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_MOUSEMOVE) {
        TRACKMOUSEEVENT track{}; track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE; track.hwndTrack = hwnd; TrackMouseEvent(&track);
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, TRUE);
        return result;
    }
    if (msg == WM_MOUSELEAVE || msg == WM_MOUSEHOVER || msg == WM_ENABLE || msg == WM_UPDATEUISTATE ||
        msg == WM_CANCELMODE || msg == WM_CAPTURECHANGED || msg == BM_SETCHECK || msg == BM_SETSTATE ||
        msg == BM_SETSTYLE || msg == WM_SETTEXT || msg == WM_SETFOCUS || msg == WM_KILLFOCUS ||
        msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP ||
        msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, TRUE);
        if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) invalidateLegacyThemeParent(hwnd);
        return result;
    }
    (void)refData;
    return DefSubclassProc(hwnd, msg, wp, lp);
}


LRESULT CALLBACK ValentineGroupBoxSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineGroupBoxSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_NCPAINT) return 0;
    if (msg == WM_NCACTIVATE) return 1;
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH bg = CreateSolidBrush(palette.window);
        FillRect(dc, &rc, bg); DeleteObject(bg);
        wchar_t label[256]{}; GetWindowTextW(hwnd, label, static_cast<int>(std::size(label)));
        HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
        if (!font) font = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldFont = SelectObject(dc, font);
        SIZE extent{}; GetTextExtentPoint32W(dc, label, lstrlenW(label), &extent);
        const int labelW = (std::min)(static_cast<int>(rc.right) - 14, static_cast<int>(extent.cx) + 12);
        RECT labelRect{10, 0, 10 + labelW, 18};
        SetBkColor(dc, palette.window); SetTextColor(dc, palette.headerText);
        ExtTextOutW(dc, 12, 1, ETO_OPAQUE, &labelRect, label, lstrlenW(label), nullptr);
        HPEN pen = CreatePen(PS_SOLID, 1, palette.border);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        if (valentineDwmCompositionEnabled())
            RoundRect(dc, 1, 9, rc.right - 1, rc.bottom - 1, 8, 8);
        else
            Rectangle(dc, 1, 9, rc.right - 1, rc.bottom - 1);
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(pen);
        SelectObject(dc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_SETTEXT || msg == WM_SETFONT || msg == WM_ENABLE ||
        msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, TRUE);
        if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) invalidateLegacyThemeParent(hwnd);
        return result;
    }
    (void)refData;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

void applyButtonTheme(HWND button, bool enable) {
    if (!button || !IsWindow(button)) return;
    wchar_t className[32]{}; GetClassNameW(button, className, static_cast<int>(std::size(className)));
    if (_wcsicmp(className, L"BUTTON") != 0) return;
    const LONG_PTR style = GetWindowLongPtrW(button, GWL_STYLE);
    const UINT type = static_cast<UINT>(style & BS_TYPEMASK);
    if (type == BS_OWNERDRAW) return;
    if (enable) {
        SetWindowTheme(button, L"", L"");
        if (type == BS_GROUPBOX) {
            SetWindowSubclass(button, ValentineGroupBoxSubclassProc, kValentineButtonSubclassId, 0);
        } else {
            SetWindowSubclass(button, ValentineButtonSubclassProc, kValentineButtonSubclassId, 0);
        }
        InvalidateRect(button, nullptr, TRUE);
    } else {
        RemoveWindowSubclass(button, ValentineButtonSubclassProc, kValentineButtonSubclassId);
        RemoveWindowSubclass(button, ValentineGroupBoxSubclassProc, kValentineButtonSubclassId);
        SetWindowTheme(button, nullptr, nullptr);
        InvalidateRect(button, nullptr, TRUE);
    }
}

BOOL CALLBACK ApplyButtonThemeEnumProc(HWND child, LPARAM enable) {
    applyButtonTheme(child, enable != 0);
    return TRUE;
}

// Shared themed client background. VALENTINE keeps its original subdued watermark;
// imported dxSkin themes draw their own extracted artwork without tiling or stretching.
void paintValentineClientBackground(HDC dc, const RECT& client) {
    if (!dc) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    HBRUSH base = gThemeWindowBrush ? gThemeWindowBrush : CreateSolidBrush(palette.window);
    FillRect(dc, &client, base);
    if (!gThemeWindowBrush) DeleteObject(base);
    if (client.right <= client.left || client.bottom <= client.top) return;
    if (gUiTheme >= VRC_THEME_XMAS2008BLUE && gUiTheme < VRC_THEME_COUNT) {
        const int index = gUiTheme - VRC_THEME_XMAS2008BLUE;
        if (index >= 0 && index < static_cast<int>(kImportedSkinCount) && gImportedSkinArtwork[index]) {
            Gdiplus::Bitmap* art = gImportedSkinArtwork[index].get();
            const int sourceW = static_cast<int>(art->GetWidth());
            const int sourceH = static_cast<int>(art->GetHeight());
            const int clientW = static_cast<int>(client.right - client.left);
            const int clientH = static_cast<int>(client.bottom - client.top);
            if (sourceW > 0 && sourceH > 0 && clientW > 80 && clientH > 80) {
                const double maxW = (std::min)(360.0, static_cast<double>(clientW) * 0.40);
                const double maxH = (std::min)(190.0, static_cast<double>(clientH) * 0.38);
                const double scale = (std::min)(maxW / sourceW, maxH / sourceH);
                const int drawW = (std::max)(1, static_cast<int>(sourceW * scale + 0.5));
                const int drawH = (std::max)(1, static_cast<int>(sourceH * scale + 0.5));
                const int x = static_cast<int>(client.right) - drawW - 18;
                const int y = static_cast<int>(client.bottom) - drawH - 24;
                Gdiplus::Graphics graphics(dc);
                graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
                    ? Gdiplus::InterpolationModeHighQualityBicubic : Gdiplus::InterpolationModeBilinear);
                Gdiplus::ImageAttributes attributes;
                Gdiplus::ColorMatrix matrix{};
                matrix.m[0][0] = 1.0f; matrix.m[1][1] = 1.0f; matrix.m[2][2] = 1.0f;
                matrix.m[3][3] = gUiTheme == VRC_THEME_PUMPKIN ? 0.58f :
                    (gUiTheme == VRC_THEME_CARAMEL ? 0.15f :
                    (gUiTheme == VRC_THEME_DARKSIDE ? 0.28f : 0.30f));
                matrix.m[4][4] = 1.0f;
                attributes.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);
                graphics.DrawImage(art, Gdiplus::Rect(x, y, drawW, drawH), 0, 0, sourceW, sourceH,
                    Gdiplus::UnitPixel, &attributes);
            }
        }
        return;
    }
    if (gUiTheme != VRC_THEME_VALENTINE || !gValentineWatermarkBitmap) return;
    // Restore the subdued VALENTINE watermark artwork from the previous theme
    // version. It is a single watermark anchored at the lower-right, not tiled.
    Gdiplus::Graphics graphics(dc);
    graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
        ? Gdiplus::InterpolationModeHighQualityBicubic : Gdiplus::InterpolationModeBilinear);
    Gdiplus::ImageAttributes attributes;
    Gdiplus::ColorMatrix matrix{};
    matrix.m[0][0] = 1.0f; matrix.m[1][1] = 1.0f; matrix.m[2][2] = 1.0f;
    matrix.m[3][3] = 0.32f; matrix.m[4][4] = 1.0f;
    attributes.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);
    const int sourceW = static_cast<int>(gValentineWatermarkBitmap->GetWidth());
    const int sourceH = static_cast<int>(gValentineWatermarkBitmap->GetHeight());
    const int clientW = static_cast<int>(client.right - client.left);
    const int clientH = static_cast<int>(client.bottom - client.top);
    if (sourceW <= 0 || sourceH <= 0 || clientW <= 48 || clientH <= 48) return;
    // Keep the watermark close to the proportions used by the original
    // Valentine preview. It is intentionally decorative and modest in size;
    // both bounds feed one scale factor so the bitmap is never stretched.
    const double maxW = (std::min)(226.0, static_cast<double>(clientW) * 0.24);
    const double maxH = (std::min)(208.0, static_cast<double>(clientH) * 0.36);
    const double scale = (std::min)(maxW / sourceW, maxH / sourceH);
    if (!(scale > 0.0)) return;
    const int drawW = (std::max)(1, static_cast<int>(sourceW * scale + 0.5));
    const int drawH = (std::max)(1, static_cast<int>(sourceH * scale + 0.5));
    const int x = static_cast<int>(client.right) - drawW - 22;
    const int y = static_cast<int>(client.bottom) - drawH - 40;
    Gdiplus::Rect destination(x, y, drawW, drawH);
    graphics.DrawImage(gValentineWatermarkBitmap.get(), destination,
        0, 0, sourceW, sourceH, Gdiplus::UnitPixel, &attributes);
}

constexpr UINT_PTR kValentineWindowSubclassId = 0x56435732;
constexpr wchar_t kValentineWindowStateProperty[] = L"VRCClassic.ValentineWindowState.051";
constexpr wchar_t kValentineControlThemeProperty[] = L"VRCClassic.ValentineControlTheme.051";
struct ValentineWindowThemeState {
    LONG_PTR originalStyle = 0;
    int hotButton = 0;
};

void drawImportedChromeStrip(Gdiplus::Graphics& graphics, Gdiplus::Bitmap* bitmap,
    const Gdiplus::Rect& target, COLORREF baseColor, bool menuStrip) {
    if (target.Width <= 0 || target.Height <= 0) return;
    Gdiplus::GraphicsState saved = graphics.Save();
    graphics.SetClip(target, Gdiplus::CombineModeIntersect);
    graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
        ? Gdiplus::InterpolationModeHighQualityBilinear : Gdiplus::InterpolationModeBilinear);

    const int sourceWFull = bitmap ? static_cast<int>(bitmap->GetWidth()) : 0;
    const int sourceH = bitmap ? static_cast<int>(bitmap->GetHeight()) : 0;
    const int sourceW = sourceWFull > 0 ? sourceWFull / 2 : 0; // first half is the source, second is its mirror

    if (gUiTheme == VRC_THEME_DARKSIDE) {
        // DARKSIDE's original artwork is an abstract arc, not a seamless tile.
        // Use it once at the right edge over a full-width charcoal gradient.
        Gdiplus::Color top(255, 48, 49, 53);
        Gdiplus::Color bottom(255, 29, 30, 33);
        Gdiplus::LinearGradientBrush background(target, top, bottom, Gdiplus::LinearGradientModeVertical);
        graphics.FillRectangle(&background, target);
        if (bitmap && sourceW > 0 && sourceH > 0) {
            const double scale = static_cast<double>(target.Height) / sourceH;
            const int drawW = (std::max)(1, static_cast<int>(sourceW * scale + 0.5));
            Gdiplus::ImageAttributes attributes;
            Gdiplus::ColorMatrix matrix{};
            matrix.m[0][0] = 1.0f; matrix.m[1][1] = 1.0f; matrix.m[2][2] = 1.0f;
            matrix.m[3][3] = menuStrip ? 0.88f : 0.92f;
            matrix.m[4][4] = 1.0f;
            attributes.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);
            graphics.DrawImage(bitmap, Gdiplus::Rect(target.X + target.Width - drawW, target.Y, drawW, target.Height),
                0, 0, sourceW, sourceH, Gdiplus::UnitPixel, &attributes);
        }
        graphics.Restore(saved);
        return;
    }

    Gdiplus::Color base(255, GetRValue(baseColor), GetGValue(baseColor), GetBValue(baseColor));
    Gdiplus::SolidBrush fill(base);
    graphics.FillRectangle(&fill, target);
    if (!bitmap || sourceW <= 0 || sourceH <= 0) {
        graphics.Restore(saved);
        return;
    }

    Gdiplus::ImageAttributes attributes;
    Gdiplus::ColorMatrix matrix{};
    matrix.m[0][0] = 1.0f; matrix.m[1][1] = 1.0f; matrix.m[2][2] = 1.0f;
    matrix.m[3][3] = menuStrip ? 0.98f : 1.0f;
    matrix.m[4][4] = 1.0f;
    attributes.SetColorMatrix(&matrix, Gdiplus::ColorMatrixFlagsDefault, Gdiplus::ColorAdjustTypeBitmap);

    if ((gUiTheme == VRC_THEME_XMAS2008BLUE || gUiTheme == VRC_THEME_SUMMER2008) && !menuStrip) {
        // These caption strips contain repeated decorative motifs. Drawing them
        // edge-to-edge (even as one stretched image) makes the mirrored motif
        // read like a patch. Paint one native-scale composition only; its alpha
        // fades naturally into the palette header fill at both horizontal edges.
        const double scale = (std::min)(1.0, static_cast<double>(target.Height) / sourceH);
        const int drawW = (std::max)(1, static_cast<int>(sourceWFull * scale + 0.5));
        const int drawH = (std::max)(1, static_cast<int>(sourceH * scale + 0.5));
        const int drawY = target.Y + (target.Height - drawH) / 2;
        graphics.DrawImage(bitmap, Gdiplus::Rect(target.X, drawY, drawW, drawH),
            0, 0, sourceWFull, sourceH, Gdiplus::UnitPixel, &attributes);
        graphics.Restore(saved);
        return;
    }

    if (gUiTheme == VRC_THEME_MONEYTWINS || gUiTheme == VRC_THEME_CARAMEL) {
        // These resources are smooth gradients, so scale only their horizontal
        // extent to the available bar width. There is no decorative motif to distort.
        graphics.DrawImage(bitmap, target, 0, 0, sourceW, sourceH, Gdiplus::UnitPixel, &attributes);
        graphics.Restore(saved);
        return;
    }

    // XMAS/PUMPKIN/SUMMER/SPRING strips are stored as a source followed by its
    // horizontal mirror. Repeating this paired image keeps the edges seamless.
    const double scale = static_cast<double>(target.Height) / sourceH;
    const int drawW = (std::max)(1, static_cast<int>(sourceWFull * scale + 0.5));
    for (int x = target.X; x < target.X + target.Width; x += drawW) {
        graphics.DrawImage(bitmap, Gdiplus::Rect(x, target.Y, drawW, target.Height),
            0, 0, sourceWFull, sourceH, Gdiplus::UnitPixel, &attributes);
    }
    graphics.Restore(saved);
}

void drawImportedCaptionButton(Gdiplus::Graphics& graphics, const RECT& rect,
    int kind, bool hot, bool pressed) {
    Gdiplus::RectF area(static_cast<Gdiplus::REAL>(rect.left), static_cast<Gdiplus::REAL>(rect.top),
        static_cast<Gdiplus::REAL>(rect.right - rect.left), static_cast<Gdiplus::REAL>(rect.bottom - rect.top));
    drawThemeButtonFace(graphics, area, hot, pressed, true);
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    Gdiplus::Pen glyph(Gdiplus::Color(255, GetRValue(palette.text), GetGValue(palette.text), GetBValue(palette.text)), 1.45f);
    const Gdiplus::REAL cx = (rect.left + rect.right) / 2.0f;
    const Gdiplus::REAL cy = (rect.top + rect.bottom) / 2.0f;
    if (kind == 0) graphics.DrawLine(&glyph, cx - 5, cy + 2, cx + 5, cy + 2);
    else if (kind == 1) graphics.DrawRectangle(&glyph, Gdiplus::RectF(cx - 4.5f, cy - 4.5f, 9.0f, 9.0f));
    else {
        graphics.DrawLine(&glyph, cx - 4, cy - 4, cx + 4, cy + 4);
        graphics.DrawLine(&glyph, cx + 4, cy - 4, cx - 4, cy + 4);
    }
}

void paintImportedMainNonClient(HWND hwnd) {
    if (!usesSkinnedMainChrome(gUiTheme) || gUiTheme == VRC_THEME_VALENTINE) return;
    RECT wr{};
    if (!GetWindowRect(hwnd, &wr)) return;
    const int width = wr.right - wr.left;
    const int height = wr.bottom - wr.top;
    if (width <= 0 || height <= 0) return;
    const int borderX = valentineFrameBorderX();
    const int borderY = valentineFrameBorderY();
    const int skinIndex = gUiTheme - VRC_THEME_XMAS2008BLUE;
    if (skinIndex < 0 || skinIndex >= static_cast<int>(kImportedSkinCount)) return;
    HDC dc = GetWindowDC(hwnd);
    if (!dc) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    RECT outer{borderX, borderY, width - borderX, borderY + kValentineChromeHeight};
    HBRUSH base = CreateSolidBrush(palette.header);
    FillRect(dc, &outer, base);
    DeleteObject(base);
    {
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
            ? Gdiplus::InterpolationModeHighQualityBilinear : Gdiplus::InterpolationModeBilinear);
        drawImportedChromeStrip(graphics, gImportedSkinChromeHeader[skinIndex].get(),
            Gdiplus::Rect(borderX, borderY, width - borderX * 2, kValentineCaptionHeight), palette.header, false);
        drawImportedChromeStrip(graphics, gImportedSkinChromeMenu[skinIndex].get(),
            Gdiplus::Rect(borderX, borderY + kValentineCaptionHeight,
                width - borderX * 2, kValentineMenuHeight), palette.surfaceAlt, true);

        const int buttonW = 38, buttonH = 20, gap = 3;
        int right = width - borderX - 7;
        RECT closeRect{}, maxRect{}, minRect{};
        const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        const bool hasClose = (style & WS_SYSMENU) != 0;
        const bool hasMax = (style & WS_MAXIMIZEBOX) != 0;
        const bool hasMin = (style & WS_MINIMIZEBOX) != 0;
        if (hasClose) { closeRect = RECT{right - buttonW, borderY + 5, right, borderY + 5 + buttonH}; right = closeRect.left - gap; }
        if (hasMax) { maxRect = RECT{right - buttonW, borderY + 5, right, borderY + 5 + buttonH}; right = maxRect.left - gap; }
        if (hasMin) { minRect = RECT{right - buttonW, borderY + 5, right, borderY + 5 + buttonH}; right = minRect.left - gap; }
        if (hasMin) drawImportedCaptionButton(graphics, minRect, 0, gValentineHotCaptionButton == 1, false);
        if (hasMax) drawImportedCaptionButton(graphics, maxRect, 1, gValentineHotCaptionButton == 2, IsZoomed(hwnd) != FALSE);
        if (hasClose) drawImportedCaptionButton(graphics, closeRect, 2, gValentineHotCaptionButton == 3, false);

        if (gAppIconSmall) DrawIconEx(dc, borderX + 8, borderY + 7, gAppIconSmall, 16, 16, 0, nullptr, DI_NORMAL);
        wchar_t title[256]{};
        GetWindowTextW(hwnd, title, static_cast<int>(std::size(title)));
        RECT titleRect{borderX + 32, borderY + 1, right - 4, borderY + kValentineCaptionHeight - 1};
        HFONT font = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, importedThemeCaptionText(gUiTheme));
        DrawTextW(dc, title, -1, &titleRect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        SelectObject(dc, oldFont);

        const std::vector<RECT> menuRects = getValentineMenuItemRects(hwnd, width);
        // Keep menu rendering on the same application font used to measure the
        // native menu item rectangles. This preserves CJK glyph coverage and
        // avoids the stock-font size jump when imported chrome is active.
        HFONT importedMenuFont = gFont ? static_cast<HFONT>(gFont) :
            static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldImportedMenuFont = SelectObject(dc, importedMenuFont);
        for (size_t i = 0; i < menuRects.size(); ++i) {
            const RECT& item = menuRects[i];
            const bool hot = static_cast<int>(i) == gValentineHotMenuItem;
            if (hot) {
                Gdiplus::Rect hotRect(item.left, item.top + 1, item.right - item.left, item.bottom - item.top - 2);
                Gdiplus::Color highlight(190, GetRValue(palette.selection), GetGValue(palette.selection), GetBValue(palette.selection));
                Gdiplus::SolidBrush hotBrush(highlight);
                Gdiplus::Pen hotPen(Gdiplus::Color(220, GetRValue(palette.borderHighlight),
                    GetGValue(palette.borderHighlight), GetBValue(palette.borderHighlight)), 1.0f);
                graphics.FillRectangle(&hotBrush, hotRect);
                graphics.DrawRectangle(&hotPen, hotRect);
            }
            const std::wstring label = menuItemDisplayText(gMainMenu, static_cast<int>(i));
            RECT textRect = item; textRect.left += 12; textRect.right -= 8;
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, hot ? palette.selectionText : importedThemeMenuText(gUiTheme));
            DrawTextW(dc, label.c_str(), static_cast<int>(label.size()), &textRect,
                DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
        }
        SelectObject(dc, oldImportedMenuFont);
    }
    HPEN pen = CreatePen(PS_SOLID, 1, palette.border);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Rectangle(dc, 0, 0, width, height);
    SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(pen);
    ReleaseDC(hwnd, dc);
}

void paintValentineSecondaryNonClient(HWND hwnd, const ValentineWindowThemeState* state) {
    RECT wr{};
    if (!GetWindowRect(hwnd, &wr)) return;
    const int width = wr.right - wr.left;
    const int height = wr.bottom - wr.top;
    if (width <= 0 || height <= 0) return;
    const int bx = valentineFrameBorderX();
    const int by = valentineFrameBorderY();
    HDC dc = GetWindowDC(hwnd);
    if (!dc) return;
    RECT caption{bx, by, width - bx, by + kValentineCaptionHeight};
    HBRUSH base = CreateSolidBrush(VrcClassicGetThemePalette(VRC_THEME_VALENTINE).header);
    FillRect(dc, &caption, base);
    DeleteObject(base);
    {
        Gdiplus::Graphics graphics(dc);
        graphics.SetInterpolationMode(valentineDwmCompositionEnabled()
            ? Gdiplus::InterpolationModeHighQualityBicubic : Gdiplus::InterpolationModeBilinear);
        drawValentineHeaderTexture(graphics, bx, by, width - bx * 2, kValentineCaptionHeight);
        const LONG_PTR style = state ? state->originalStyle : GetWindowLongPtrW(hwnd, GWL_STYLE);
        const int buttonW = 38, buttonH = 20, gap = 3;
        int right = width - bx - 7;
        RECT closeRect{}, maxRect{}, minRect{};
        const bool hasClose = (style & WS_SYSMENU) != 0;
        const bool hasMax = (style & WS_MAXIMIZEBOX) != 0;
        const bool hasMin = (style & WS_MINIMIZEBOX) != 0;
        if (hasClose) { closeRect = RECT{right - buttonW, by + 5, right, by + 5 + buttonH}; right = closeRect.left - gap; }
        if (hasMax) { maxRect = RECT{right - buttonW, by + 5, right, by + 5 + buttonH}; right = maxRect.left - gap; }
        if (hasMin) { minRect = RECT{right - buttonW, by + 5, right, by + 5 + buttonH}; right = minRect.left - gap; }
        if (hasMin) drawValentineCaptionButton(graphics, minRect, 0, state && state->hotButton == 1, false);
        if (hasMax) drawValentineCaptionButton(graphics, maxRect, 1, state && state->hotButton == 2, IsZoomed(hwnd) != FALSE);
        if (hasClose) drawValentineCaptionButton(graphics, closeRect, 2, state && state->hotButton == 3, false);
        HICON icon = reinterpret_cast<HICON>(SendMessageW(hwnd, WM_GETICON, ICON_SMALL, 0));
        if (!icon) icon = reinterpret_cast<HICON>(SendMessageW(hwnd, WM_GETICON, ICON_BIG, 0));
        if (!icon) icon = gAppIconSmall;
        if (icon) DrawIconEx(dc, bx + 8, by + 8, icon, 16, 16, 0, nullptr, DI_NORMAL);
        wchar_t title[256]{}; GetWindowTextW(hwnd, title, static_cast<int>(std::size(title)));
        RECT titleRect{bx + (icon ? 32 : 12), by + 1, right - 3, by + kValentineCaptionHeight - 1};
        HFONT font = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, VrcClassicGetThemePalette(VRC_THEME_VALENTINE).headerText);
        DrawTextW(dc, title, -1, &titleRect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        SelectObject(dc, oldFont);
    }
    HPEN pen = CreatePen(PS_SOLID, 1, VrcClassicGetThemePalette(VRC_THEME_VALENTINE).border);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    Rectangle(dc, 0, 0, width, height);
    SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(pen);
    ReleaseDC(hwnd, dc);
}

LRESULT CALLBACK ValentineSecondaryWindowSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    auto* state = reinterpret_cast<ValentineWindowThemeState*>(refData);
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineSecondaryWindowSubclassProc, subclassId);
        RemovePropW(hwnd, kValentineWindowStateProperty);
        delete state;
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (gUiTheme != VRC_THEME_VALENTINE) return DefSubclassProc(hwnd, msg, wp, lp);
    switch (msg) {
    case WM_PARENTNOTIFY:
        if (LOWORD(wp) == WM_CREATE) {
            HWND child = reinterpret_cast<HWND>(lp);
            if (child && IsWindow(child)) applyOneControlTheme(child, true);
        }
        break;
    case WM_ERASEBKGND: {
        HDC dc = reinterpret_cast<HDC>(wp);
        RECT client{}; GetClientRect(hwnd, &client);
        const VrcThemePalette palette = VrcClassicGetThemePalette(VRC_THEME_VALENTINE);
        HBRUSH brush = gThemeWindowBrush ? gThemeWindowBrush : CreateSolidBrush(palette.window);
        if (brush) FillRect(dc, &client, brush);
        if (!gThemeWindowBrush && brush) DeleteObject(brush);
        return 1;
    }
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR: {
        HDC dc = reinterpret_cast<HDC>(wp);
        HWND control = reinterpret_cast<HWND>(lp);
        const VrcThemePalette palette = VrcClassicGetThemePalette(VRC_THEME_VALENTINE);
        const bool scrollbar = msg == WM_CTLCOLORSCROLLBAR;
        const bool content = msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX;
        const bool enabled = !control || IsWindowEnabled(control);
        SetTextColor(dc, enabled ? palette.text : palette.disabledText);
        SetBkColor(dc, scrollbar ? palette.surfaceAlt : (content ? palette.surface : palette.window));
        // Opaque text backgrounds avoid stale glyph backing pixels on systems
        // without DWM composition (notably older Windows / classic themes).
        SetBkMode(dc, OPAQUE);
        HBRUSH brush = (content || scrollbar) ? gThemeSurfaceBrush : gThemeWindowBrush;
        return reinterpret_cast<LRESULT>(brush ? brush : GetSysColorBrush(COLOR_BTNFACE));
    }
    case WM_NCCALCSIZE: {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        RECT* client = wp ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(lp)->rgrc[0]
                          : reinterpret_cast<RECT*>(lp);
        if (client) client->top += kValentineCaptionHeight;
        return result;
    }
    case WM_NCPAINT:
        DefSubclassProc(hwnd, msg, wp, lp);
        paintValentineSecondaryNonClient(hwnd, state);
        return 0;
    case WM_NCACTIVATE: {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        paintValentineSecondaryNonClient(hwnd, state);
        return result;
    }
    case WM_NCHITTEST: {
        RECT wr{}; if (!GetWindowRect(hwnd, &wr)) return HTCLIENT;
        const int bx = valentineFrameBorderX(), by = valentineFrameBorderY();
        const int x = GET_X_LPARAM(lp) - wr.left, y = GET_Y_LPARAM(lp) - wr.top;
        const int width = wr.right - wr.left, height = wr.bottom - wr.top;
        const LONG_PTR style = state ? state->originalStyle : GetWindowLongPtrW(hwnd, GWL_STYLE);
        if ((style & WS_THICKFRAME) && !IsZoomed(hwnd)) {
            if (x < bx && y < by) return HTTOPLEFT;
            if (x >= width - bx && y < by) return HTTOPRIGHT;
            if (x < bx && y >= height - by) return HTBOTTOMLEFT;
            if (x >= width - bx && y >= height - by) return HTBOTTOMRIGHT;
            if (x < bx) return HTLEFT;
            if (x >= width - bx) return HTRIGHT;
            if (y < by) return HTTOP;
            if (y >= height - by) return HTBOTTOM;
        }
        if (y >= by && y < by + kValentineCaptionHeight) {
            const LONG_PTR style = state ? state->originalStyle : GetWindowLongPtrW(hwnd, GWL_STYLE);
            int right = width - bx - 7;
            if (style & WS_SYSMENU) { if (x >= right - 38) return HTCLOSE; right -= 41; }
            if (style & WS_MAXIMIZEBOX) { if (x >= right - 38) return HTMAXBUTTON; right -= 41; }
            if (style & WS_MINIMIZEBOX) { if (x >= right - 38) return HTMINBUTTON; }
            return HTCAPTION;
        }
        break;
    }
    case WM_NCMOUSEMOVE: {
        const int hot = wp == HTMINBUTTON ? 1 : wp == HTMAXBUTTON ? 2 : wp == HTCLOSE ? 3 : 0;
        if (state && hot != state->hotButton) {
            state->hotButton = hot;
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
        }
        TRACKMOUSEEVENT track{}; track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE | TME_NONCLIENT; track.hwndTrack = hwnd; TrackMouseEvent(&track);
        return 0;
    }
    case WM_NCMOUSELEAVE:
        if (state) state->hotButton = 0;
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
        return 0;
    case WM_NCLBUTTONDOWN:
        if (wp == HTCLOSE) { SendMessageW(hwnd, WM_CLOSE, 0, 0); return 0; }
        if (wp == HTMINBUTTON) { ShowWindow(hwnd, SW_MINIMIZE); return 0; }
        if (wp == HTMAXBUTTON) { SendMessageW(hwnd, WM_SYSCOMMAND, IsZoomed(hwnd) ? SC_RESTORE : SC_MAXIMIZE, 0); return 0; }
        break;
    case WM_SIZE:
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
        break;
    }
    const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (!valentineDwmCompositionEnabled() &&
        (msg == WM_SIZE || msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW || msg == WM_THEMECHANGED)) {
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
    return result;
}

LRESULT CALLBACK ValentineTabSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineTabSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        invalidateLegacyThemeParent(hwnd);
        return result;
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
        RECT client{}; GetClientRect(hwnd, &client);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH base = CreateSolidBrush(palette.surface);
        FillRect(dc, &client, base); DeleteObject(base);
        HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
        if (!font) font = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        const int selected = TabCtrl_GetCurSel(hwnd);
        const int count = TabCtrl_GetItemCount(hwnd);
        for (int i = 0; i < count; ++i) {
            RECT tab{};
            if (!TabCtrl_GetItemRect(hwnd, i, &tab)) continue;
            const bool active = i == selected;
            InflateRect(&tab, -1, -1);
            HBRUSH tabBrush = CreateSolidBrush(active ? palette.surface : palette.surfaceAlt);
            HPEN tabPen = CreatePen(PS_SOLID, 1, palette.border);
            HGDIOBJ oldBrush = SelectObject(dc, tabBrush);
            HGDIOBJ oldPen = SelectObject(dc, tabPen);
            if (valentineDwmCompositionEnabled()) RoundRect(dc, tab.left, tab.top, tab.right, tab.bottom, 7, 7);
            else Rectangle(dc, tab.left, tab.top, tab.right, tab.bottom);
            SelectObject(dc, oldBrush); SelectObject(dc, oldPen);
            DeleteObject(tabBrush); DeleteObject(tabPen);
            wchar_t label[256]{};
            TCITEMW item{}; item.mask = TCIF_TEXT; item.pszText = label; item.cchTextMax = static_cast<int>(std::size(label));
            TabCtrl_GetItem(hwnd, i, &item);
            SetTextColor(dc, active ? palette.text : palette.mutedText);
            RECT text = tab; InflateRect(&text, -5, -1);
            DrawTextW(dc, label, -1, &text, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        HPEN basePen = CreatePen(PS_SOLID, 1, palette.border);
        HGDIOBJ oldPen = SelectObject(dc, basePen);
        MoveToEx(dc, client.left, client.bottom - 1, nullptr);
        LineTo(dc, client.right, client.bottom - 1);
        SelectObject(dc, oldPen); DeleteObject(basePen);
        SelectObject(dc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_SETFONT || msg == TCM_INSERTITEMW || msg == TCM_DELETEITEM ||
        msg == TCM_DELETEALLITEMS || msg == TCM_SETITEMW || msg == TCM_SETCURSEL ||
        msg == WM_SIZE || msg == WM_ENABLE) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, TRUE);
        return result;
    }
    (void)refData;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

LRESULT CALLBACK ValentineEdgeSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineEdgeSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        invalidateLegacyThemeParent(hwnd);
        return result;
    }
    if (msg == WM_NCPAINT) {
        // Suppress the native gray/black sunken edge and replace it with one
        // clean Valentine border. This also covers WS_EX_STATICEDGE panels.
        HDC dc = GetWindowDC(hwnd);
        if (dc) {
            RECT wr{}; GetWindowRect(hwnd, &wr);
            const int width = wr.right - wr.left, height = wr.bottom - wr.top;
            RECT frame{0, 0, width, height};
            const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
            HBRUSH border = CreateSolidBrush(palette.border);
            if (border && width > 0 && height > 0) FrameRect(dc, &frame, border);
            if (border) DeleteObject(border);
            ReleaseDC(hwnd, dc);
        }
        (void)wp; (void)lp; (void)refData;
        return 0;
    }
    (void)refData;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

LRESULT CALLBACK ValentineFrameSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineFrameSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{}; HDC dc = BeginPaint(hwnd, &ps);
        RECT rc{}; GetClientRect(hwnd, &rc);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH face = CreateSolidBrush(palette.window);
        FillRect(dc, &rc, face); DeleteObject(face);
        HPEN edge = CreatePen(PS_SOLID, 1, palette.border);
        HGDIOBJ oldPen = SelectObject(dc, edge);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        const UINT staticType = static_cast<UINT>(GetWindowLongPtrW(hwnd, GWL_STYLE) & SS_TYPEMASK);
        if (staticType == SS_ETCHEDHORZ) {
            const int y = (rc.top + rc.bottom) / 2;
            MoveToEx(dc, rc.left, y, nullptr); LineTo(dc, rc.right, y);
        } else if (staticType == SS_ETCHEDVERT) {
            const int x = (rc.left + rc.right) / 2;
            MoveToEx(dc, x, rc.top, nullptr); LineTo(dc, x, rc.bottom);
        } else {
            if (valentineDwmCompositionEnabled()) RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, 8, 8);
            else Rectangle(dc, rc.left, rc.top, rc.right, rc.bottom);
        }
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(edge);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_SIZE || msg == WM_ENABLE) InvalidateRect(hwnd, nullptr, TRUE);
    (void)wp; (void)lp; (void)refData;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

constexpr UINT_PTR kValentineHeaderSubclassId = kValentineButtonSubclassId + 3;

LRESULT CALLBACK ValentineHeaderSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineHeaderSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (!dc) return 0;
        RECT client{};
        GetClientRect(hwnd, &client);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        HBRUSH background = CreateSolidBrush(palette.surfaceAlt);
        FillRect(dc, &client, background);
        DeleteObject(background);

        HFONT font = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
        if (!font) font = gFont ? static_cast<HFONT>(gFont) : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        HGDIOBJ oldFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        const int count = Header_GetItemCount(hwnd);
        for (int i = 0; i < count; ++i) {
            RECT itemRect{};
            if (!Header_GetItemRect(hwnd, i, &itemRect)) continue;
            HDITEMW item{};
            wchar_t label[256]{};
            item.mask = HDI_TEXT | HDI_FORMAT;
            item.pszText = label;
            item.cchTextMax = static_cast<int>(std::size(label));
            Header_GetItem(hwnd, i, &item);

            HBRUSH itemBrush = CreateSolidBrush(palette.surfaceAlt);
            FillRect(dc, &itemRect, itemBrush);
            DeleteObject(itemBrush);

            RECT textRect = itemRect;
            InflateRect(&textRect, -7, -1);
            UINT flags = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX;
            if (item.fmt & HDF_RIGHT) flags |= DT_RIGHT;
            else if (item.fmt & HDF_CENTER) flags |= DT_CENTER;
            else flags |= DT_LEFT;
            SetTextColor(dc, palette.headerText);
            DrawTextW(dc, label, -1, &textRect, flags);

            // Preserve the familiar sort cue without relying on theme-specific
            // header messages which are not part of the Win32 header API.
            if (item.fmt & (HDF_SORTUP | HDF_SORTDOWN)) {
                const int cx = itemRect.right - 12;
                const int cy = (itemRect.top + itemRect.bottom) / 2;
                POINT arrow[3]{};
                if (item.fmt & HDF_SORTUP) {
                    arrow[0] = POINT{cx - 4, cy + 2};
                    arrow[1] = POINT{cx + 4, cy + 2};
                    arrow[2] = POINT{cx, cy - 3};
                } else {
                    arrow[0] = POINT{cx - 4, cy - 2};
                    arrow[1] = POINT{cx + 4, cy - 2};
                    arrow[2] = POINT{cx, cy + 3};
                }
                HBRUSH arrowBrush = CreateSolidBrush(palette.mutedText);
                HGDIOBJ oldBrush = SelectObject(dc, arrowBrush);
                HPEN arrowPen = CreatePen(PS_SOLID, 1, palette.mutedText);
                HGDIOBJ oldPen = SelectObject(dc, arrowPen);
                Polygon(dc, arrow, 3);
                SelectObject(dc, oldPen);
                SelectObject(dc, oldBrush);
                DeleteObject(arrowPen);
                DeleteObject(arrowBrush);
            }

            if (i < count - 1) {
                HPEN divider = CreatePen(PS_SOLID, 1, palette.border);
                HGDIOBJ oldPen = SelectObject(dc, divider);
                MoveToEx(dc, itemRect.right - 1, itemRect.top + 4, nullptr);
                LineTo(dc, itemRect.right - 1, itemRect.bottom - 4);
                SelectObject(dc, oldPen);
                DeleteObject(divider);
            }
        }
        SelectObject(dc, oldFont);
        EndPaint(hwnd, &ps);
        return 0;
    }
    if (msg == WM_SIZE || msg == WM_SETFONT || msg == HDM_SETITEMW ||
        msg == HDM_INSERTITEMW || msg == HDM_DELETEITEM || msg == WM_ENABLE) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        InvalidateRect(hwnd, nullptr, TRUE);
        return result;
    }
    if (msg == WM_MOUSEMOVE) {
        TRACKMOUSEEVENT track{};
        track.cbSize = sizeof(track);
        track.dwFlags = TME_LEAVE;
        track.hwndTrack = hwnd;
        TrackMouseEvent(&track);
    } else if (msg == WM_MOUSELEAVE) {
        InvalidateRect(hwnd, nullptr, TRUE);
    }
    (void)refData;
    return DefSubclassProc(hwnd, msg, wp, lp);
}

constexpr UINT_PTR kValentineScrollFrameSubclassId = kValentineButtonSubclassId + 4;
constexpr UINT_PTR kValentineScrollControlSubclassId = kValentineButtonSubclassId + 5;
constexpr UINT_PTR kValentineComboSubclassId = kValentineButtonSubclassId + 6;

void drawValentineScrollArrow(HDC dc, const RECT& bounds, bool vertical, bool reverse,
    COLORREF color) {
    if (!dc || bounds.right - bounds.left < 5 || bounds.bottom - bounds.top < 5) return;
    const int cx = (bounds.left + bounds.right) / 2;
    const int cy = (bounds.top + bounds.bottom) / 2;
    // RECT coordinates are LONG; convert dimensions explicitly before using
    // std::min so MSVC does not have to deduce one template type from LONG/int.
    const int width = static_cast<int>(bounds.right - bounds.left);
    const int height = static_cast<int>(bounds.bottom - bounds.top);
    const int half = (std::min)(4, (std::min)(width, height) / 4);
    POINT points[3]{};
    if (vertical) {
        const bool up = !reverse;
        points[0] = POINT{cx - half, cy + (up ? half / 2 : -half / 2)};
        points[1] = POINT{cx + half, cy + (up ? half / 2 : -half / 2)};
        points[2] = POINT{cx, cy + (up ? -half : half)};
    } else {
        const bool left = !reverse;
        points[0] = POINT{cx + (left ? half / 2 : -half / 2), cy - half};
        points[1] = POINT{cx + (left ? half / 2 : -half / 2), cy + half};
        points[2] = POINT{cx + (left ? -half : half), cy};
    }
    HBRUSH brush = CreateSolidBrush(color);
    if (!brush) return;
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    Polygon(dc, points, 3);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(brush);
}

void fillValentineScrollButton(HDC dc, const RECT& rect, bool hot, bool pressed,
    const VrcThemePalette& palette) {
    if (!dc || rect.right <= rect.left || rect.bottom <= rect.top) return;
    const COLORREF face = pressed ? palette.selection : (hot ? palette.borderHighlight : palette.surfaceAlt);
    HBRUSH brush = CreateSolidBrush(face);
    if (brush) { FillRect(dc, &rect, brush); DeleteObject(brush); }
    if (hot || pressed) {
        HPEN pen = CreatePen(PS_SOLID, 1, palette.border);
        if (pen) {
            HGDIOBJ oldPen = SelectObject(dc, pen);
            HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
            Rectangle(dc, rect.left, rect.top, rect.right, rect.bottom);
            SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(pen);
        }
    }
}

void drawValentineScrollThumb(HDC dc, RECT thumb, bool vertical, const VrcThemePalette& palette, bool hot = false, bool pressed = false) {
    if (!dc || thumb.right - thumb.left < 3 || thumb.bottom - thumb.top < 3) return;
    InflateRect(&thumb, vertical ? -3 : -2, vertical ? -2 : -3);
    if (thumb.right <= thumb.left || thumb.bottom <= thumb.top) return;
    const COLORREF thumbFace = pressed ? palette.selection : (hot ? palette.borderHighlight : palette.header);
    HBRUSH brush = CreateSolidBrush(thumbFace);
    HPEN pen = CreatePen(PS_SOLID, 1, palette.border);
    if (!brush || !pen) {
        if (brush) DeleteObject(brush);
        if (pen) DeleteObject(pen);
        return;
    }
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    if (valentineDwmCompositionEnabled()) RoundRect(dc, thumb.left, thumb.top, thumb.right, thumb.bottom, 7, 7);
    else Rectangle(dc, thumb.left, thumb.top, thumb.right, thumb.bottom);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
}

void fillValentineScrollPage(HDC dc, const RECT& rect, DWORD state,
    const VrcThemePalette& palette) {
    if (!dc || rect.right <= rect.left || rect.bottom <= rect.top) return;
    const bool pressed = (state & 0x00000008u) != 0;
    const bool hot = (state & 0x00000080u) != 0;
    const COLORREF face = pressed ? palette.selection :
        (hot ? palette.borderHighlight : palette.surface);
    HBRUSH brush = CreateSolidBrush(face);
    if (brush) {
        FillRect(dc, &rect, brush);
        DeleteObject(brush);
    }
}

bool calculateValentineThumb(const SCROLLINFO& info, int trackStart, int trackLength,
    bool vertical, bool tracking, int& thumbStart, int& thumbEnd) {
    if (trackLength <= 0) return false;
    const long long range = (std::max)(1LL,
        static_cast<long long>(info.nMax) - static_cast<long long>(info.nMin) + 1LL);
    const long long page = (std::min)(range, static_cast<long long>(info.nPage));
    const int minThumb = (std::max)(8, GetSystemMetrics(vertical ? SM_CYVTHUMB : SM_CXHTHUMB));
    long long thumbLength64 = page > 0
        ? (static_cast<long long>(trackLength) * page) / range
        : static_cast<long long>(minThumb);
    thumbLength64 = (std::max)(static_cast<long long>(minThumb), thumbLength64);
    thumbLength64 = (std::min)(static_cast<long long>(trackLength), thumbLength64);
    const int thumbLength = static_cast<int>(thumbLength64);
    const int available = (std::max)(0, trackLength - thumbLength);

    // Win32's effective maximum position accounts for nPage - 1 because
    // nMax is inclusive. This keeps horizontal and vertical drag geometry
    // consistent with the system's actual scroll range.
    const long long pageTail = page > 0 ? page - 1LL : 0LL;
    const long long maxPosition = (std::max)(static_cast<long long>(info.nMin),
        static_cast<long long>(info.nMax) - pageTail);
    const long long position = (std::max)(static_cast<long long>(info.nMin),
        (std::min)(maxPosition, static_cast<long long>(tracking ? info.nTrackPos : info.nPos)));
    const long long moveRange = maxPosition - static_cast<long long>(info.nMin);
    const int offset = moveRange > 0
        ? static_cast<int>((static_cast<long long>(available) *
            (position - static_cast<long long>(info.nMin))) / moveRange)
        : 0;
    thumbStart = trackStart + offset;
    thumbEnd = thumbStart + thumbLength;
    return true;
}

void paintValentineNonClientScrollBar(HWND hwnd, LONG objectId, bool vertical, HDC dc,
    const RECT& windowRect, const VrcThemePalette& palette) {
    SCROLLBARINFO barInfo{};
    barInfo.cbSize = sizeof(barInfo);
    const bool haveBarInfo = GetScrollBarInfo(hwnd, objectId, &barInfo) != FALSE;
    if (haveBarInfo) {
        constexpr DWORD kStateInvisible = 0x00008000u;
        // rgstate[0] describes the scrollbar as a whole; child-part states can
        // remain stale while Windows is hiding/recreating the non-client bar.
        if ((barInfo.rgstate[0] & kStateInvisible) != 0) return;
    }

    SCROLLINFO scroll{};
    scroll.cbSize = sizeof(scroll);
    scroll.fMask = SIF_ALL | SIF_TRACKPOS;
    const int barCode = vertical ? SB_VERT : SB_HORZ;
    const bool haveScrollInfo = GetScrollInfo(hwnd, barCode, &scroll) != FALSE;

    RECT bar{};
    if (haveBarInfo && barInfo.rcScrollBar.right > barInfo.rcScrollBar.left &&
        barInfo.rcScrollBar.bottom > barInfo.rcScrollBar.top) {
        bar = barInfo.rcScrollBar; // screen coordinates
    } else {
        const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        if (vertical ? !(style & WS_VSCROLL) : !(style & WS_HSCROLL)) return;
        RECT client{};
        if (!GetClientRect(hwnd, &client)) return;
        POINT points[2]{{client.left, client.top}, {client.right, client.bottom}};
        MapWindowPoints(hwnd, nullptr, points, 2);
        if (vertical) {
            const int width = GetSystemMetrics(SM_CXVSCROLL);
            bar = RECT{points[1].x, points[0].y,
                (std::min)(windowRect.right, points[1].x + width), points[1].y};
        } else {
            const int height = GetSystemMetrics(SM_CYHSCROLL);
            bar = RECT{points[0].x, points[1].y, points[1].x,
                (std::min)(windowRect.bottom, points[1].y + height)};
        }
    }
    if (bar.right <= bar.left || bar.bottom <= bar.top) return;
    OffsetRect(&bar, -windowRect.left, -windowRect.top);

    const int axisLength = vertical ? bar.bottom - bar.top : bar.right - bar.left;
    const int systemButton = GetSystemMetrics(vertical ? SM_CYVSCROLL : SM_CXHSCROLL);
    constexpr DWORD kStateInvisible = 0x00008000u;
    const bool firstArrowVisible = !haveBarInfo || (barInfo.rgstate[1] & kStateInvisible) == 0;
    const bool lastArrowVisible = !haveBarInfo || (barInfo.rgstate[2] & kStateInvisible) == 0;
    int button = haveBarInfo && barInfo.dxyLineButton > 0 ? barInfo.dxyLineButton : systemButton;
    button = (std::max)(0, (std::min)(button, axisLength / 2));
    const int firstButton = firstArrowVisible ? button : 0;
    const int lastButton = lastArrowVisible ? button : 0;
    RECT track = bar;
    if (vertical) { track.top += firstButton; track.bottom -= lastButton; }
    else { track.left += firstButton; track.right -= lastButton; }

    HBRUSH barBrush = CreateSolidBrush(palette.surfaceAlt);
    HBRUSH trackBrush = CreateSolidBrush(palette.surface);
    if (barBrush) FillRect(dc, &bar, barBrush);
    if (trackBrush && track.right > track.left && track.bottom > track.top)
        FillRect(dc, &track, trackBrush);

    int thumbStart = vertical ? track.top : track.left;
    int thumbEnd = thumbStart;
    const int trackStart = vertical ? track.top : track.left;
    const int trackLength = vertical ? track.bottom - track.top : track.right - track.left;
    const DWORD thumbState = haveBarInfo ? barInfo.rgstate[5] : 0;
    const bool thumbVisible = !haveBarInfo || (thumbState & 0x00008000u) == 0;
    const bool tracking = GetCapture() == hwnd || (thumbState & 0x00000008u) != 0;
    if (haveScrollInfo && thumbVisible && calculateValentineThumb(scroll, trackStart, trackLength,
        vertical, tracking, thumbStart, thumbEnd)) {
        RECT pageBefore = track;
        RECT pageAfter = track;
        if (vertical) {
            pageBefore.bottom = thumbStart;
            pageAfter.top = thumbEnd;
        } else {
            pageBefore.right = thumbStart;
            pageAfter.left = thumbEnd;
        }
        const DWORD pageBeforeState = haveBarInfo ? barInfo.rgstate[3] : 0;
        const DWORD pageAfterState = haveBarInfo ? barInfo.rgstate[4] : 0;
        fillValentineScrollPage(dc, pageBefore, pageBeforeState, palette);
        fillValentineScrollPage(dc, pageAfter, pageAfterState, palette);
        RECT thumb = bar;
        if (vertical) { thumb.top = thumbStart; thumb.bottom = thumbEnd; }
        else { thumb.left = thumbStart; thumb.right = thumbEnd; }
        drawValentineScrollThumb(dc, thumb, vertical, palette,
            (thumbState & 0x00000080u) != 0, (thumbState & 0x00000008u) != 0);
    }

    if (firstButton > 0) {
        RECT first = bar;
        if (vertical) first.bottom = bar.top + firstButton;
        else first.right = bar.left + firstButton;
        const DWORD state = haveBarInfo ? barInfo.rgstate[1] : 0;
        fillValentineScrollButton(dc, first, (state & 0x00000080u) != 0,
            (state & 0x00000008u) != 0, palette);
        const bool disabled = (state & 0x00000001u) != 0;
        drawValentineScrollArrow(dc, first, vertical, false,
            disabled ? palette.disabledText : palette.mutedText);
    }
    if (lastButton > 0) {
        RECT last = bar;
        if (vertical) last.top = bar.bottom - lastButton;
        else last.left = bar.right - lastButton;
        const DWORD state = haveBarInfo ? barInfo.rgstate[2] : 0;
        fillValentineScrollButton(dc, last, (state & 0x00000080u) != 0,
            (state & 0x00000008u) != 0, palette);
        const bool disabled = (state & 0x00000001u) != 0;
        drawValentineScrollArrow(dc, last, vertical, true,
            disabled ? palette.disabledText : palette.mutedText);
    }
    HPEN edge = CreatePen(PS_SOLID, 1, palette.border);
    if (edge) {
        HGDIOBJ oldPen = SelectObject(dc, edge);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, bar.left, bar.top, bar.right, bar.bottom);
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(edge);
    }
    if (barBrush) DeleteObject(barBrush);
    if (trackBrush) DeleteObject(trackBrush);
}

void paintValentineNonClientScrollBars(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd) || !VrcClassicIsCustomTheme(gUiTheme)) return;
    RECT windowRect{};
    if (!GetWindowRect(hwnd, &windowRect)) return;
    HDC dc = GetWindowDC(hwnd);
    if (!dc) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    // Query both objects even when WS_VSCROLL/WS_HSCROLL are not present in
    // the current style snapshot. Common controls can create/destroy their
    // scroll regions dynamically as content and layout change.
    paintValentineNonClientScrollBar(hwnd, OBJID_VSCROLL, true, dc, windowRect, palette);
    paintValentineNonClientScrollBar(hwnd, OBJID_HSCROLL, false, dc, windowRect, palette);

    // When both non-client bars are present, also theme their shared corner.
    SCROLLBARINFO verticalInfo{}; verticalInfo.cbSize = sizeof(verticalInfo);
    SCROLLBARINFO horizontalInfo{}; horizontalInfo.cbSize = sizeof(horizontalInfo);
    const bool haveVertical = GetScrollBarInfo(hwnd, OBJID_VSCROLL, &verticalInfo) != FALSE;
    const bool haveHorizontal = GetScrollBarInfo(hwnd, OBJID_HSCROLL, &horizontalInfo) != FALSE;
    auto objectVisible = [](const SCROLLBARINFO& info) {
        constexpr DWORD kInvisible = 0x00008000u;
        return (info.rgstate[0] & kInvisible) == 0;
    };
    if (haveVertical && haveHorizontal && objectVisible(verticalInfo) && objectVisible(horizontalInfo)) {
        RECT client{};
        if (GetClientRect(hwnd, &client)) {
            POINT points[2]{{client.left, client.top}, {client.right, client.bottom}};
            MapWindowPoints(hwnd, nullptr, points, 2);
            RECT corner{points[1].x - windowRect.left, points[1].y - windowRect.top,
                windowRect.right - windowRect.left, windowRect.bottom - windowRect.top};
            if (corner.right > corner.left && corner.bottom > corner.top) {
                HBRUSH cornerBrush = CreateSolidBrush(palette.surfaceAlt);
                if (cornerBrush) { FillRect(dc, &corner, cornerBrush); DeleteObject(cornerBrush); }
                HPEN cornerPen = CreatePen(PS_SOLID, 1, palette.border);
                if (cornerPen) {
                    HGDIOBJ oldPen = SelectObject(dc, cornerPen);
                    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
                    Rectangle(dc, corner.left, corner.top, corner.right, corner.bottom);
                    SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(cornerPen);
                }
            }
        }
    }
    ReleaseDC(hwnd, dc);
}

void paintValentineScrollBarControl(HWND hwnd, HDC dc) {
    if (!hwnd || !dc) return;
    RECT client{};
    if (!GetClientRect(hwnd, &client)) return;
    const bool vertical = (GetWindowLongPtrW(hwnd, GWL_STYLE) & SBS_VERT) != 0;
    const int axisLength = vertical ? client.bottom - client.top : client.right - client.left;
    const int crossLength = vertical ? client.right - client.left : client.bottom - client.top;
    if (axisLength <= 0 || crossLength <= 0) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);

    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_ALL | SIF_TRACKPOS;
    const bool haveInfo = GetScrollInfo(hwnd, SB_CTL, &info) != FALSE;
    SCROLLBARINFO barInfo{};
    barInfo.cbSize = sizeof(barInfo);
    const bool haveBarInfo = GetScrollBarInfo(hwnd, OBJID_CLIENT, &barInfo) != FALSE;
    const int systemButton = GetSystemMetrics(vertical ? SM_CYVSCROLL : SM_CXHSCROLL);
    constexpr DWORD kStateInvisible = 0x00008000u;
    const bool firstArrowVisible = !haveBarInfo || (barInfo.rgstate[1] & kStateInvisible) == 0;
    const bool lastArrowVisible = !haveBarInfo || (barInfo.rgstate[2] & kStateInvisible) == 0;
    int buttonSize = haveBarInfo && barInfo.dxyLineButton > 0 ? barInfo.dxyLineButton : systemButton;
    buttonSize = (std::max)(0, (std::min)(buttonSize, axisLength / 2));
    const int firstButton = firstArrowVisible ? buttonSize : 0;
    const int lastButton = lastArrowVisible ? buttonSize : 0;
    const int trackStart = firstButton;
    const int trackEnd = axisLength - lastButton;
    const int trackLength = (std::max)(0, trackEnd - trackStart);

    HBRUSH trackBrush = CreateSolidBrush(palette.surfaceAlt);
    if (trackBrush) { FillRect(dc, &client, trackBrush); DeleteObject(trackBrush); }
    RECT track = client;
    if (vertical) { track.top = trackStart; track.bottom = trackEnd; }
    else { track.left = trackStart; track.right = trackEnd; }
    HBRUSH faceBrush = CreateSolidBrush(palette.surface);
    if (faceBrush) { FillRect(dc, &track, faceBrush); DeleteObject(faceBrush); }

    if (haveInfo) {
        int thumbStart = trackStart, thumbEnd = trackStart;
        const DWORD thumbState = haveBarInfo ? barInfo.rgstate[5] : 0;
        const bool thumbVisible = !haveBarInfo || (thumbState & 0x00008000u) == 0;
        const bool tracking = GetCapture() == hwnd || (thumbState & 0x00000008u) != 0;
        if (thumbVisible && calculateValentineThumb(info, trackStart, trackLength, vertical, tracking, thumbStart, thumbEnd)) {
            RECT pageBefore = track;
            RECT pageAfter = track;
            if (vertical) {
                pageBefore.bottom = thumbStart;
                pageAfter.top = thumbEnd;
            } else {
                pageBefore.right = thumbStart;
                pageAfter.left = thumbEnd;
            }
            const DWORD pageBeforeState = haveBarInfo ? barInfo.rgstate[3] : 0;
            const DWORD pageAfterState = haveBarInfo ? barInfo.rgstate[4] : 0;
            fillValentineScrollPage(dc, pageBefore, pageBeforeState, palette);
            fillValentineScrollPage(dc, pageAfter, pageAfterState, palette);
            RECT thumb = client;
            if (vertical) { thumb.top = thumbStart; thumb.bottom = thumbEnd; }
            else { thumb.left = thumbStart; thumb.right = thumbEnd; }
            drawValentineScrollThumb(dc, thumb, vertical, palette,
                (thumbState & 0x00000080u) != 0, (thumbState & 0x00000008u) != 0);
        }
    }

    if (firstButton > 0 || lastButton > 0) {
        if (firstButton > 0) {
            RECT first = client;
            if (vertical) first.bottom = firstButton; else first.right = firstButton;
            const DWORD state = haveBarInfo ? barInfo.rgstate[1] : 0;
            fillValentineScrollButton(dc, first, (state & 0x00000080u) != 0,
                (state & 0x00000008u) != 0, palette);
            const bool disabled = (state & 0x00000001u) != 0;
            drawValentineScrollArrow(dc, first, vertical, false,
                disabled ? palette.disabledText : palette.mutedText);
        }
        if (lastButton > 0) {
            RECT last = client;
            if (vertical) last.top = axisLength - lastButton; else last.left = axisLength - lastButton;
            const DWORD state = haveBarInfo ? barInfo.rgstate[2] : 0;
            fillValentineScrollButton(dc, last, (state & 0x00000080u) != 0,
                (state & 0x00000008u) != 0, palette);
            const bool disabled = (state & 0x00000001u) != 0;
            drawValentineScrollArrow(dc, last, vertical, true,
                disabled ? palette.disabledText : palette.mutedText);
        }
    }
    HPEN edge = CreatePen(PS_SOLID, 1, palette.border);
    if (edge) {
        HGDIOBJ oldPen = SelectObject(dc, edge);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
        Rectangle(dc, client.left, client.top, client.right, client.bottom);
        SelectObject(dc, oldBrush); SelectObject(dc, oldPen); DeleteObject(edge);
    }
}

LRESULT CALLBACK ValentineScrollFrameSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineScrollFrameSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_NCPAINT || msg == WM_NCACTIVATE) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        paintValentineNonClientScrollBars(hwnd);
        return result;
    }
    if (msg == WM_PAINT) {
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        // Common controls often update their client and non-client scrollbar
        // parts in separate paint cycles. Repaint after the client paint too.
        paintValentineNonClientScrollBars(hwnd);
        return result;
    }
    const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) invalidateLegacyThemeParent(hwnd);
    if (msg == WM_SIZE || msg == WM_WINDOWPOSCHANGED || msg == WM_STYLECHANGED ||
        msg == WM_VSCROLL || msg == WM_HSCROLL || msg == WM_MOUSEWHEEL ||
        msg == WM_MOUSEHWHEEL || msg == WM_KEYUP || msg == WM_ENABLE || msg == WM_THEMECHANGED ||
        msg == WM_NCMOUSEMOVE || msg == WM_NCLBUTTONDOWN || msg == WM_NCLBUTTONUP ||
        msg == WM_CAPTURECHANGED) {
        // Keep scrolling and thumb tracking entirely native. Queue a frame
        // repaint after USER32 has processed the input; never force a nested,
        // synchronous NC paint during WM_HSCROLL/WM_VSCROLL or capture changes.
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_NOCHILDREN);
    }
    (void)refData;
    return result;
}

LRESULT CALLBACK ValentineScrollBarControlSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineScrollBarControlSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = BeginPaint(hwnd, &ps);
        if (dc) paintValentineScrollBarControl(hwnd, dc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) invalidateLegacyThemeParent(hwnd);
    // Standard Win32 scroll-bar control messages. Extended ranges are applied
    // through SBM_SETSCROLLINFO / SetScrollInfo.
    if (msg == WM_SIZE || msg == WM_ENABLE || msg == SBM_SETPOS || msg == SBM_SETRANGE ||
        msg == SBM_SETRANGEREDRAW || msg == SBM_SETSCROLLINFO || msg == WM_THEMECHANGED ||
        msg == WM_MOUSEMOVE || msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP ||
        msg == WM_CAPTURECHANGED || msg == WM_KEYDOWN || msg == WM_KEYUP) {
        InvalidateRect(hwnd, nullptr, TRUE);
    }
    (void)refData;
    return result;
}


void drawValentineComboArrow(HDC dc, const RECT& arrowRect, bool hot, bool enabled,
    const VrcThemePalette& palette) {
    if (!dc || arrowRect.right <= arrowRect.left || arrowRect.bottom <= arrowRect.top) return;
    HBRUSH face = CreateSolidBrush(hot && enabled ? palette.borderHighlight : palette.surfaceAlt);
    if (face) { FillRect(dc, &arrowRect, face); DeleteObject(face); }
    const int cx = (arrowRect.left + arrowRect.right) / 2;
    const int cy = (arrowRect.top + arrowRect.bottom) / 2;
    POINT triangle[3]{{cx - 4, cy - 2}, {cx + 4, cy - 2}, {cx, cy + 3}};
    HBRUSH arrow = CreateSolidBrush(enabled ? palette.headerText : palette.disabledText);
    if (arrow) {
        HGDIOBJ oldBrush = SelectObject(dc, arrow);
        HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
        Polygon(dc, triangle, 3);
        SelectObject(dc, oldPen); SelectObject(dc, oldBrush); DeleteObject(arrow);
    }
}

void paintValentineComboButton(HWND hwnd, HDC dc) {
    if (!hwnd || !dc) return;
    const UINT comboType = static_cast<UINT>(GetWindowLongPtrW(hwnd, GWL_STYLE) & static_cast<LONG_PTR>(0x0003u));
    if (comboType == CBS_SIMPLE) return;
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    const bool enabled = IsWindowEnabled(hwnd) != FALSE;
    const bool dropped = SendMessageW(hwnd, CB_GETDROPPEDSTATE, 0, 0) != 0;
    RECT button{};
    COMBOBOXINFO info{};
    info.cbSize = sizeof(info);
    if (GetComboBoxInfo(hwnd, &info) &&
        info.rcButton.right > info.rcButton.left && info.rcButton.bottom > info.rcButton.top) {
        POINT points[2]{{info.rcButton.left, info.rcButton.top},
                         {info.rcButton.right, info.rcButton.bottom}};
        MapWindowPoints(nullptr, hwnd, points, 2);
        button = RECT{points[0].x, points[0].y, points[1].x, points[1].y};
    } else {
        RECT client{};
        if (!GetClientRect(hwnd, &client)) return;
        const int width = static_cast<int>(client.right - client.left);
        const int arrowWidth = (std::min)(width, (std::max)(16, GetSystemMetrics(SM_CXVSCROLL)));
        button = RECT{client.right - arrowWidth, client.top, client.right, client.bottom};
    }
    RECT client{};
    if (!GetClientRect(hwnd, &client)) return;
    if (button.left < client.left) button.left = client.left;
    if (button.top < client.top) button.top = client.top;
    if (button.right > client.right) button.right = client.right;
    if (button.bottom > client.bottom) button.bottom = client.bottom;
    if (button.right <= button.left || button.bottom <= button.top) return;

    const int saved = SaveDC(dc);
    IntersectClipRect(dc, button.left, button.top, button.right, button.bottom);
    drawValentineComboArrow(dc, button, dropped || GetFocus() == hwnd, enabled, palette);
    HPEN border = CreatePen(PS_SOLID, 1, palette.border);
    if (border) {
        HGDIOBJ oldPen = SelectObject(dc, border);
        MoveToEx(dc, button.left, button.top + 1, nullptr);
        LineTo(dc, button.left, button.bottom - 1);
        SelectObject(dc, oldPen);
        DeleteObject(border);
    }
    if (saved != 0) RestoreDC(dc, saved);
}

LRESULT CALLBACK ValentineComboBoxSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
    UINT_PTR subclassId, DWORD_PTR refData) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ValentineComboBoxSubclassProc, subclassId);
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (!VrcClassicIsCustomTheme(gUiTheme)) return DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_ERASEBKGND) {
        // Keep the native erase path. ComboBox edit/list subwindows own parts of
        // the face, so suppressing their background erase can make the control
        // look blank even though its hit target remains active.
        return DefSubclassProc(hwnd, msg, wp, lp);
    }
    if (msg == WM_PAINT) {
        // Let USER32 draw the selection text, edit child, focus state and native
        // layout first. Then replace only the arrow button face; this avoids
        // taking ownership of the entire ComboBox paint protocol.
        const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
        HDC dc = GetDC(hwnd);
        if (dc) {
            paintValentineComboButton(hwnd, dc);
            ReleaseDC(hwnd, dc);
        }
        return result;
    }
    const LRESULT result = DefSubclassProc(hwnd, msg, wp, lp);
    if (msg == WM_WINDOWPOSCHANGED || msg == WM_SHOWWINDOW) invalidateLegacyThemeParent(hwnd);
    if (msg == CB_SHOWDROPDOWN && wp != 0) {
        COMBOBOXINFO info{}; info.cbSize = sizeof(info);
        if (GetComboBoxInfo(hwnd, &info) && info.hwndList)
            applyOneControlTheme(info.hwndList, true);
    }
    if (msg == CB_SETCURSEL || msg == CB_ADDSTRING || msg == CB_INSERTSTRING ||
        msg == CB_DELETESTRING || msg == CB_RESETCONTENT || msg == CB_SELECTSTRING ||
        msg == CB_SETITEMHEIGHT || msg == CB_SETEXTENDEDUI || msg == WM_SETTEXT ||
        msg == WM_ENABLE || msg == WM_SIZE || msg == WM_STYLECHANGED ||
        msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == WM_MOUSEMOVE ||
        msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP || msg == WM_CAPTURECHANGED ||
        msg == CB_SHOWDROPDOWN || msg == WM_THEMECHANGED) {
        InvalidateRect(hwnd, nullptr, TRUE);
        if (msg == CB_SHOWDROPDOWN) invalidateLegacyThemeParent(hwnd);
    }
    (void)refData;
    return result;
}

void applyOneControlTheme(HWND child, bool enable) {
    if (!child || !IsWindow(child)) return;
    const bool wasThemed = GetPropW(child, kValentineControlThemeProperty) != nullptr;
    if (enable && wasThemed) return;
    if (!enable && !wasThemed) return;
    wchar_t cls[64]{}; GetClassNameW(child, cls, static_cast<int>(std::size(cls)));
    const bool isComboBox = _wcsicmp(cls, L"COMBOBOX") == 0;
    // Combo boxes use a dedicated face painter; their popup list and editable
    // child retain native input/selection behavior while receiving theme colors.
    SetWindowTheme(child, enable ? L"" : nullptr, enable ? L"" : nullptr);
    if (isComboBox) {
        if (enable) SetWindowSubclass(child, ValentineComboBoxSubclassProc, kValentineComboSubclassId, 0);
        else RemoveWindowSubclass(child, ValentineComboBoxSubclassProc, kValentineComboSubclassId);
        COMBOBOXINFO info{}; info.cbSize = sizeof(info);
        if (GetComboBoxInfo(child, &info)) {
            if (info.hwndItem) SetWindowTheme(info.hwndItem, enable ? L"" : nullptr, enable ? L"" : nullptr);
            // The drop-down list is a separate ComboLBox HWND. Theme it through
            // the normal control pipeline so its vertical non-client scrollbar
            // receives the same scrollbar subclass as ListView/Edit controls.
            if (info.hwndList) applyOneControlTheme(info.hwndList, enable);
        }
    }
    if (enable && gFont) SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE);
    applyButtonTheme(child, enable);
    const VrcThemePalette p = VrcClassicGetThemePalette(enable ? gUiTheme : VRC_THEME_CLASSIC);
    const LONG_PTR style = GetWindowLongPtrW(child, GWL_STYLE);
    const LONG_PTR exStyle = GetWindowLongPtrW(child, GWL_EXSTYLE);
    const UINT staticType = static_cast<UINT>(style & SS_TYPEMASK);
    const bool isScrollBarControl = _wcsicmp(cls, L"SCROLLBAR") == 0;
    const bool isScrollableHost = _wcsicmp(cls, WC_LISTVIEWW) == 0 ||
        _wcsicmp(cls, WC_TREEVIEWW) == 0 || _wcsicmp(cls, L"EDIT") == 0 ||
        _wcsicmp(cls, L"RICHEDIT20W") == 0 || _wcsicmp(cls, L"RICHEDIT50W") == 0;
    const bool hasNonClientScrollBars = !isComboBox &&
        (((style & (WS_VSCROLL | WS_HSCROLL)) != 0) || isScrollableHost);
    // The generic edge painter must be inserted first. The scroll-frame
    // subclass is installed afterwards so it receives WM_NCPAINT first,
    // delegates border painting, and then paints the scrollbars over it.
    const bool etchedFrame = _wcsicmp(cls, L"STATIC") == 0 &&
        (staticType == SS_ETCHEDFRAME || staticType == SS_ETCHEDHORZ || staticType == SS_ETCHEDVERT);
    const bool customEdge = !isComboBox && (exStyle & (WS_EX_CLIENTEDGE | WS_EX_STATICEDGE)) != 0;
    if (enable && customEdge)
        SetWindowSubclass(child, ValentineEdgeSubclassProc, kValentineButtonSubclassId + 1, 0);
    else
        RemoveWindowSubclass(child, ValentineEdgeSubclassProc, kValentineButtonSubclassId + 1);
    if (enable && isScrollBarControl)
        SetWindowSubclass(child, ValentineScrollBarControlSubclassProc, kValentineScrollControlSubclassId, 0);
    else
        RemoveWindowSubclass(child, ValentineScrollBarControlSubclassProc, kValentineScrollControlSubclassId);
    if (enable && !isScrollBarControl && hasNonClientScrollBars)
        SetWindowSubclass(child, ValentineScrollFrameSubclassProc, kValentineScrollFrameSubclassId, 0);
    else
        RemoveWindowSubclass(child, ValentineScrollFrameSubclassProc, kValentineScrollFrameSubclassId);
    if (etchedFrame) {
        if (enable) SetWindowSubclass(child, ValentineFrameSubclassProc, kValentineButtonSubclassId + 2, 0);
        else RemoveWindowSubclass(child, ValentineFrameSubclassProc, kValentineButtonSubclassId + 2);
    }
    if (_wcsicmp(cls, WC_TREEVIEWW) == 0) {
        TreeView_SetBkColor(child, p.surface); TreeView_SetTextColor(child, p.text);
    } else if (_wcsicmp(cls, WC_LISTVIEWW) == 0) {
        ListView_SetBkColor(child, p.surface); ListView_SetTextBkColor(child, p.surface); ListView_SetTextColor(child, p.text);
    } else if (_wcsicmp(cls, WC_TABCONTROLW) == 0) {
        // Tab background and tab faces are painted by ValentineTabSubclassProc;
        // the tab control background is entirely handled by this custom painter.
        if (enable) SetWindowSubclass(child, ValentineTabSubclassProc, kValentineButtonSubclassId, 0);
        else RemoveWindowSubclass(child, ValentineTabSubclassProc, kValentineButtonSubclassId);
    } else if (_wcsicmp(cls, STATUSCLASSNAMEW) == 0) {
        SendMessageW(child, SB_SETBKCOLOR, 0, enable ? p.window : GetSysColor(COLOR_BTNFACE));
    } else if (_wcsicmp(cls, PROGRESS_CLASSW) == 0) {
        SendMessageW(child, PBM_SETBKCOLOR, 0, enable ? p.surfaceAlt : GetSysColor(COLOR_BTNFACE));
        SendMessageW(child, PBM_SETBARCOLOR, 0, enable ? p.header : GetSysColor(COLOR_HIGHLIGHT));
    } else if (_wcsicmp(cls, WC_HEADERW) == 0) {
        if (enable) SetWindowSubclass(child, ValentineHeaderSubclassProc, kValentineHeaderSubclassId, 0);
        else RemoveWindowSubclass(child, ValentineHeaderSubclassProc, kValentineHeaderSubclassId);
    }
    if (enable) SetPropW(child, kValentineControlThemeProperty, reinterpret_cast<HANDLE>(1));
    else RemovePropW(child, kValentineControlThemeProperty);
    InvalidateRect(child, nullptr, TRUE);
    RedrawWindow(child, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
}

BOOL CALLBACK ApplyChildThemeEnumProc(HWND child, LPARAM enable) {
    applyOneControlTheme(child, enable != 0);
    return TRUE;
}

void applyThemeToControlsInternal(HWND root, int themeId) {
    if (!root || !IsWindow(root)) return;
    EnumChildWindows(root, ApplyChildThemeEnumProc, VrcClassicIsCustomTheme(themeId) ? TRUE : FALSE);
}

void applySecondaryWindowTheme(HWND hwnd, bool enable) {
    if (!hwnd || !IsWindow(hwnd) || hwnd == gMain) return;
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (style & WS_CHILD) return;
    if (!(style & (WS_CAPTION | WS_THICKFRAME | WS_SYSMENU)) &&
        !GetPropW(hwnd, kValentineWindowStateProperty)) return;
    DWORD ownerPid = 0; GetWindowThreadProcessId(hwnd, &ownerPid);
    if (ownerPid != GetCurrentProcessId()) return;
    wchar_t cls[64]{}; GetClassNameW(hwnd, cls, static_cast<int>(std::size(cls)));
    if (_wcsicmp(cls, L"tooltips_class32") == 0 ||
        _wcsicmp(cls, L"VRCClassicProfileImagePreview") == 0 ||
        _wcsicmp(cls, L"#32768") == 0) return;
    auto* state = reinterpret_cast<ValentineWindowThemeState*>(GetPropW(hwnd, kValentineWindowStateProperty));
    if (enable && gUiTheme != VRC_THEME_VALENTINE) {
        // The eight imported dxSkin themes use normal Windows caption chrome;
        // they theme client controls only. Restore a Valentine frame if the
        // user switched themes while this owned window was already open.
        if (state) {
            SetWindowLongPtrW(hwnd, GWL_STYLE, state->originalStyle);
            RemoveWindowSubclass(hwnd, ValentineSecondaryWindowSubclassProc, kValentineWindowSubclassId);
            RemovePropW(hwnd, kValentineWindowStateProperty);
            delete state;
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
        applyThemeToControlsInternal(hwnd, gUiTheme);
        InvalidateRect(hwnd, nullptr, TRUE);
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
        return;
    }
    if (enable) {
        if (state) {
            // The activation hook and the 1000 ms fallback can both encounter
            // an already-themed window. Never toggle visibility or reapply its
            // frame styles; only discover child controls created afterwards.
            applyThemeToControlsInternal(hwnd, VRC_THEME_VALENTINE);
            return;
        }

        // Install the marker/subclass before changing the non-client frame.
        state = new (std::nothrow) ValentineWindowThemeState();
        if (!state) return;
        state->originalStyle = style;
        if (!SetPropW(hwnd, kValentineWindowStateProperty, state)) { delete state; return; }
        if (!SetWindowSubclass(hwnd, ValentineSecondaryWindowSubclassProc, kValentineWindowSubclassId,
            reinterpret_cast<DWORD_PTR>(state))) {
            RemovePropW(hwnd, kValentineWindowStateProperty);
            delete state;
            return;
        }

        // Apply the frame in-place. The CBT activation hook calls this before
        // the first visible activation, so there is no need to hide/show the
        // dialog (which itself caused a noticeable flash on older systems).
        style &= ~static_cast<LONG_PTR>(WS_CAPTION);
        if (!(state->originalStyle & WS_THICKFRAME)) style &= ~static_cast<LONG_PTR>(WS_THICKFRAME);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOREDRAW);

        applyThemeToControlsInternal(hwnd, VRC_THEME_VALENTINE);
        InvalidateRect(hwnd, nullptr, TRUE);
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
    } else {
        applyThemeToControlsInternal(hwnd, VRC_THEME_CLASSIC);
        if (state) {
            SetWindowLongPtrW(hwnd, GWL_STYLE, state->originalStyle);
            RemoveWindowSubclass(hwnd, ValentineSecondaryWindowSubclassProc, kValentineWindowSubclassId);
            RemovePropW(hwnd, kValentineWindowStateProperty);
            delete state;
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
        InvalidateRect(hwnd, nullptr, TRUE);
    }
}

BOOL CALLBACK ApplyTopLevelThemeEnumProc(HWND hwnd, LPARAM enable) {
    applySecondaryWindowTheme(hwnd, enable != 0);
    return TRUE;
}

void applyAllSecondaryWindowsTheme(bool enable) {
    EnumThreadWindows(GetCurrentThreadId(), ApplyTopLevelThemeEnumProc, enable ? TRUE : FALSE);
}

LRESULT CALLBACK ThemeCbtHookProc(int code, WPARAM wp, LPARAM lp) {
    if (code == HCBT_ACTIVATE && VrcClassicIsCustomTheme(gUiTheme)) {
        HWND candidate = reinterpret_cast<HWND>(wp);
        if (candidate && IsWindow(candidate) && candidate != gMain)
            applySecondaryWindowTheme(candidate, true);
    }
    return CallNextHookEx(gThemeCbtHook, code, wp, lp);
}

void installThemeCbtHook() {
    if (!gThemeCbtHook)
        gThemeCbtHook = SetWindowsHookExW(WH_CBT, ThemeCbtHookProc, nullptr, GetCurrentThreadId());
}

void uninstallThemeCbtHook() {
    if (gThemeCbtHook) {
        UnhookWindowsHookEx(gThemeCbtHook);
        gThemeCbtHook = nullptr;
    }
}

void applyPopupMenuTheme(HMENU menu) {
    if (!menu) return;
    const bool themed = VrcClassicIsCustomTheme(gUiTheme);
    if (themed && !gThemeMenuBrush)
        gThemeMenuBrush = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surfaceAlt);
    MENUINFO info{}; info.cbSize = sizeof(info);
    info.fMask = MIM_BACKGROUND;
    info.hbrBack = themed && gThemeMenuBrush ? gThemeMenuBrush : GetSysColorBrush(COLOR_MENU);
    SetMenuInfo(menu, &info);
    const int count = GetMenuItemCount(menu);
    for (int i = 0; i < count; ++i) {
        HMENU child = GetSubMenu(menu, i);
        if (child) applyPopupMenuTheme(child);
    }
}

void applyMenuBackgroundTheme(bool enable) {
    if (gThemeMenuBrush) { DeleteObject(gThemeMenuBrush); gThemeMenuBrush = nullptr; }
    if (!gMainMenu) return;
    if (enable) gThemeMenuBrush = CreateSolidBrush(VrcClassicGetThemePalette(gUiTheme).surfaceAlt);
    MENUINFO info{}; info.cbSize = sizeof(info);
    info.fMask = MIM_BACKGROUND | MIM_APPLYTOSUBMENUS;
    info.dwStyle = 0;
    info.hbrBack = gThemeMenuBrush ? gThemeMenuBrush : GetSysColorBrush(COLOR_MENU);
    SetMenuInfo(gMainMenu, &info);
    for (int i = 0; i < GetMenuItemCount(gMainMenu); ++i) {
        HMENU sub = GetSubMenu(gMainMenu, i);
        if (sub) SetMenuInfo(sub, &info);
    }
}

void applyMainTheme(HWND hwnd) {
    const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
    if (gThemeWindowBrush) DeleteObject(gThemeWindowBrush);
    if (gThemeSurfaceBrush) DeleteObject(gThemeSurfaceBrush);
    gThemeWindowBrush = CreateSolidBrush(palette.window);
    gThemeSurfaceBrush = CreateSolidBrush(palette.surface);
    refreshThemePlaceholderImages();
    const bool customChrome = usesSkinnedMainChrome(gUiTheme);
    const bool customTheme = VrcClassicIsCustomTheme(gUiTheme);
    applyMenuBackgroundTheme(customTheme);
    if (hwnd && IsWindow(hwnd)) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        if (customChrome) {
            style &= ~static_cast<LONG_PTR>(WS_CAPTION);
            style |= WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
            SetWindowLongPtrW(hwnd, GWL_STYLE, style);
            SetMenu(hwnd, nullptr);
        } else {
            style |= WS_CAPTION | WS_THICKFRAME;
            SetWindowLongPtrW(hwnd, GWL_STYLE, style);
            SetMenu(hwnd, gMainMenu);
        }
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        if (customChrome) {
            // Paint the selected skin's caption/menu immediately after the
            // native frame recalculation, not only when Windows later queues
            // another WM_NCPAINT for the newly-switched style.
            if (gUiTheme == VRC_THEME_VALENTINE) paintValentineNonClient(hwnd);
            else paintImportedMainNonClient(hwnd);
        }
    }
    if (gTree) { TreeView_SetBkColor(gTree, palette.surface); TreeView_SetTextColor(gTree, palette.text); }
    if (gList) { ListView_SetBkColor(gList, palette.surface); ListView_SetTextBkColor(gList, palette.surface); ListView_SetTextColor(gList, palette.text); }
    if (gTcPage) VRCClassicTC_SetTheme(gUiTheme);
    if (gThemeMenu) {
        CheckMenuItem(gThemeMenu, IDM_THEME_CLASSIC, MF_BYCOMMAND | (gUiTheme == VRC_THEME_CLASSIC ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(gThemeMenu, IDM_THEME_VALENTINE, MF_BYCOMMAND | (gUiTheme == VRC_THEME_VALENTINE ? MF_CHECKED : MF_UNCHECKED));
        const UINT ids[] = { IDM_THEME_XMAS2008BLUE, IDM_THEME_PUMPKIN, IDM_THEME_SUMMER2008,
            IDM_THEME_SPRINGTIME, IDM_THEME_MONEYTWINS, IDM_THEME_DARKSIDE,
            IDM_THEME_OFFICE2007PINK, IDM_THEME_CARAMEL };
        const int themes[] = { VRC_THEME_XMAS2008BLUE, VRC_THEME_PUMPKIN, VRC_THEME_SUMMER2008,
            VRC_THEME_SPRINGTIME, VRC_THEME_MONEYTWINS, VRC_THEME_DARKSIDE,
            VRC_THEME_OFFICE2007PINK, VRC_THEME_CARAMEL };
        for (size_t i = 0; i < std::size(ids); ++i)
            CheckMenuItem(gThemeMenu, ids[i], MF_BYCOMMAND | (gUiTheme == themes[i] ? MF_CHECKED : MF_UNCHECKED));
    }
    if (hwnd && IsWindow(hwnd)) {
        applyThemeToControlsInternal(hwnd, gUiTheme);
        if (gList && IsWindow(gList)) {
            ListView_SetBkColor(gList, palette.surface);
            ListView_SetTextBkColor(gList, palette.surface);
            ListView_SetTextColor(gList, palette.text);
            HWND header = ListView_GetHeader(gList);
            if (header) applyOneControlTheme(header, customTheme);
        }
        applyAllSecondaryWindowsTheme(customTheme);
        if (gCalendarPage && IsWindow(gCalendarPage)) InvalidateRect(gCalendarPage, nullptr, TRUE);
        InvalidateRect(hwnd, nullptr, TRUE);
        // Let the message loop coalesce the full tree repaint. Avoid blocking
        // the UI thread on every child when DWM composition is unavailable.
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
    }
}
BOOL CALLBACK UpdateOwnedWindowIconEnumProc(HWND window, LPARAM) {
    wchar_t className[128]{};
    GetClassNameW(window, className, static_cast<int>(std::size(className)));
    if (wcsncmp(className, L"VRCClassic", 10) != 0) return TRUE;
    if (gAppIconLarge) SendMessageW(window, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(gAppIconLarge));
    if (gAppIconSmall) SendMessageW(window, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(gAppIconSmall));
    SetClassLongPtrW(window, GCLP_HICON, reinterpret_cast<LONG_PTR>(gAppIconLarge));
    SetClassLongPtrW(window, GCLP_HICONSM, reinterpret_cast<LONG_PTR>(gAppIconSmall));
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
    return TRUE;
}

void selectAppIconStyle(int style, bool saveSetting = true) {
    gAppIconStyle = style == 0 ? 0 : 1;
    gAppIconLarge = gAppIconStyle ? gAppIconValentineLarge : gAppIconLegacyLarge;
    gAppIconSmall = gAppIconStyle ? gAppIconValentineSmall : gAppIconLegacySmall;
    if (!gAppIconLarge) gAppIconLarge = gAppIconSmall;
    if (!gAppIconSmall) gAppIconSmall = gAppIconLarge;
    if (saveSetting) {
        const std::wstring ini = appearanceSettingsIniPath();
        WritePrivateProfileStringW(L"Appearance", L"AppIcon", gAppIconStyle ? L"1" : L"0", ini.c_str());
        WritePrivateProfileStringW(nullptr, nullptr, nullptr, ini.c_str());
    }
    if (gMain && IsWindow(gMain)) {
        EnumThreadWindows(GetCurrentThreadId(), UpdateOwnedWindowIconEnumProc, 0);
        if (gTrayIconAdded) {
            NOTIFYICONDATAW nid{};
            nid.cbSize = sizeof(nid); nid.hWnd = gMain; nid.uID = 1;
            nid.uFlags = NIF_ICON; nid.hIcon = gAppIconSmall;
            Shell_NotifyIconW(NIM_MODIFY, &nid);
        }
    }
    if (gAppIconMenu) {
        CheckMenuItem(gAppIconMenu, IDM_APPICON_CURRENT,
            MF_BYCOMMAND | (gAppIconStyle ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(gAppIconMenu, IDM_APPICON_0556,
            MF_BYCOMMAND | (!gAppIconStyle ? MF_CHECKED : MF_UNCHECKED));
    }
}

void selectMainTheme(HWND hwnd, int themeId) {
    gUiTheme = VrcClassicIsThemeIdValid(themeId) ? themeId : VRC_THEME_CLASSIC;
    const std::wstring ini = appearanceSettingsIniPath();
    WritePrivateProfileStringW(L"Appearance", L"Theme", std::to_wstring(gUiTheme).c_str(), ini.c_str());
    WritePrivateProfileStringW(nullptr, nullptr, nullptr, ini.c_str());
    applyMainTheme(hwnd);
    setStatus(gUiTheme == VRC_THEME_CLASSIC
        ? L"已切換為 WindowsUI。"
        : (L"已套用 " + std::wstring(VrcClassicThemeName(gUiTheme)) + L" 主題。"));
}

void setupMenu(HWND hwnd) {
    HMENU menu = CreateMenu(); HMENU file = CreatePopupMenu(); HMENU view = CreatePopupMenu();
    gSettingsMenu = CreatePopupMenu(); HMENU help = CreatePopupMenu(); gThemeMenu = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, 1, uiText(L"登入...").c_str()); AppendMenuW(file, MF_STRING, 2, uiText(L"登出／切換帳戶").c_str()); AppendMenuW(file, MF_SEPARATOR, 0, nullptr); AppendMenuW(file, MF_STRING, 3, uiText(L"結束").c_str());
    AppendMenuW(view, MF_STRING, 4, uiText(L"重新整理\tF5").c_str());
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_CLASSIC, L"WindowsUI");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_VALENTINE, L"VALENTINE");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_XMAS2008BLUE, L"XMAS2008BLUE");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_PUMPKIN, L"PUMPKIN");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_SUMMER2008, L"SUMMER2008");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_SPRINGTIME, L"SPRINGTIME");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_MONEYTWINS, L"MONEYTWINS");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_DARKSIDE, L"DARKSIDE");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_OFFICE2007PINK, L"OFFICE2007PINK");
    AppendMenuW(gThemeMenu, MF_STRING, IDM_THEME_CARAMEL, L"CARAMEL");
    AppendMenuW(view, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(view, MF_POPUP, reinterpret_cast<UINT_PTR>(gThemeMenu), L"主題");
    AppendMenuW(gSettingsMenu, MF_STRING, IDM_OPEN_SETTINGS, uiText(L"開啟程式設定…").c_str());
    gAppIconMenu = CreatePopupMenu();
    AppendMenuW(gAppIconMenu, MF_STRING, IDM_APPICON_CURRENT, L"目前圖示（紅心）");
    AppendMenuW(gAppIconMenu, MF_STRING, IDM_APPICON_0556, L"0.5.56 原版圖示");
    AppendMenuW(gSettingsMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(gAppIconMenu), L"程式圖示");
    CheckMenuItem(gAppIconMenu, IDM_APPICON_CURRENT,
        MF_BYCOMMAND | (gAppIconStyle ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(gAppIconMenu, IDM_APPICON_0556,
        MF_BYCOMMAND | (!gAppIconStyle ? MF_CHECKED : MF_UNCHECKED));
    AppendMenuW(help, MF_STRING, 5, uiText(L"關於 VRC Classic").c_str()); AppendMenuW(help, MF_STRING, 6, uiText(L"VRChat API 使用說明").c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(file), uiText(L"檔案(&F)").c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(view), uiText(L"檢視(&V)").c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(gSettingsMenu), uiText(L"設定(&S)").c_str());
    AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(help), uiText(L"說明(&H)").c_str());
    gMainMenu = menu;
    if (usesSkinnedMainChrome(gUiTheme)) SetMenu(hwnd, nullptr);
    else SetMenu(hwnd, gMainMenu);
}
void openPrintStickerPreview(HWND owner, const Json& item) {
    const std::string url = resourceImageUrl(ViewKind::PrintsStickers, item);
    if (url.empty()) {
        setStatus(L"此項目沒有可預覽的圖片 URL。");
        return;
    }
    auto state = std::make_shared<ProfileWindowState>();
    state->window = owner ? owner : gMain;
    state->entityKind = ProfileEntityKind::World;
    state->title = uiText(L"拍立得／貼圖預覽");
    state->bannerUrl = url;
    state->openPreviewWhenLoaded = true;
    gPendingResourcePreviews.push_back(state);
    beginProfileImageDownload(state, ProfileImageKind::Banner, url);
    setStatus(L"正在載入圖片預覽…");
}

void paintValentineClientBackground(HDC dc, const RECT& client);

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_NCCALCSIZE:
        if (usesSkinnedMainChrome(gUiTheme)) {
            const LRESULT base = DefWindowProcW(hwnd, msg, wp, lp);
            RECT* client = wp ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(lp)->rgrc[0]
                              : reinterpret_cast<RECT*>(lp);
            if (client) client->top += kValentineChromeHeight;
            return base;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    case WM_NCPAINT:
        if (usesSkinnedMainChrome(gUiTheme)) {
            DefWindowProcW(hwnd, msg, wp, lp);
            if (gUiTheme == VRC_THEME_VALENTINE) paintValentineNonClient(hwnd);
            else paintImportedMainNonClient(hwnd);
            return 0;
        }
        break;
    case WM_NCACTIVATE:
        if (usesSkinnedMainChrome(gUiTheme)) {
            const LRESULT result = DefWindowProcW(hwnd, msg, wp, lp);
            if (gUiTheme == VRC_THEME_VALENTINE) paintValentineNonClient(hwnd);
            else paintImportedMainNonClient(hwnd);
            return result;
        }
        break;
    case WM_NCHITTEST:
        if (usesSkinnedMainChrome(gUiTheme)) {
            RECT wr{}; if (!GetWindowRect(hwnd, &wr)) return HTCLIENT;
            const int bx = valentineFrameBorderX();
            const int by = valentineFrameBorderY();
            const int x = GET_X_LPARAM(lp) - wr.left;
            const int y = GET_Y_LPARAM(lp) - wr.top;
            const int width = wr.right - wr.left;
            const int height = wr.bottom - wr.top;
            if (!IsZoomed(hwnd)) {
                if (x < bx && y < by) return HTTOPLEFT;
                if (x >= width - bx && y < by) return HTTOPRIGHT;
                if (x < bx && y >= height - by) return HTBOTTOMLEFT;
                if (x >= width - bx && y >= height - by) return HTBOTTOMRIGHT;
                if (x < bx) return HTLEFT;
                if (x >= width - bx) return HTRIGHT;
                if (y < by) return HTTOP;
                if (y >= height - by) return HTBOTTOM;
            }
            if (y >= by && y < by + kValentineCaptionHeight) {
                const int right = width - bx - 7;
                if (x >= right - 38) return HTCLOSE;
                if (x >= right - 38 - 3 - 38) return HTMAXBUTTON;
                if (x >= right - 38 - 3 - 38 - 3 - 38) return HTMINBUTTON;
                return HTCAPTION;
            }
            if (y >= by + kValentineCaptionHeight && y < by + kValentineChromeHeight) return HTCLIENT;
        }
        break;
    case WM_NCMOUSEMOVE:
        if (usesSkinnedMainChrome(gUiTheme)) {
            const int hot = wp == HTMINBUTTON ? 1 : wp == HTMAXBUTTON ? 2 : wp == HTCLOSE ? 3 : 0;
            if (hot != gValentineHotCaptionButton) {
                gValentineHotCaptionButton = hot;
                RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
            }
            TRACKMOUSEEVENT track{}; track.cbSize = sizeof(track);
            track.dwFlags = TME_LEAVE | TME_NONCLIENT; track.hwndTrack = hwnd;
            TrackMouseEvent(&track);
            return 0;
        }
        break;
    case WM_MOUSELEAVE:
        if (usesSkinnedMainChrome(gUiTheme) && gValentineHotMenuItem != -1) {
            gValentineHotMenuItem = -1;
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
            return 0;
        }
        break;
    case WM_NCMOUSELEAVE:
        if (usesSkinnedMainChrome(gUiTheme)) {
            gValentineHotCaptionButton = 0;
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
            return 0;
        }
        break;
    case WM_NCLBUTTONDOWN:
        if (usesSkinnedMainChrome(gUiTheme)) {
            if (wp == HTCLOSE) { SendMessageW(hwnd, WM_CLOSE, 0, 0); return 0; }
            if (wp == HTMINBUTTON) { ShowWindow(hwnd, SW_MINIMIZE); return 0; }
            if (wp == HTMAXBUTTON) { SendMessageW(hwnd, WM_SYSCOMMAND, IsZoomed(hwnd) ? SC_RESTORE : SC_MAXIMIZE, 0); return 0; }
        }
        break;
    case WM_ERASEBKGND: {
        HDC dc = reinterpret_cast<HDC>(wp);
        RECT client{}; GetClientRect(hwnd, &client);
        paintValentineClientBackground(dc, client);
        return 1;
    }
    case WM_CTLCOLORMSGBOX:
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORSCROLLBAR: {
        HDC dc = reinterpret_cast<HDC>(wp);
        const VrcThemePalette palette = VrcClassicGetThemePalette(gUiTheme);
        const bool scrollbar = msg == WM_CTLCOLORSCROLLBAR;
        const bool content = msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX || msg == WM_CTLCOLORBTN;
        SetTextColor(dc, palette.text);
        SetBkColor(dc, scrollbar ? palette.surfaceAlt : (content ? palette.surface : palette.window));
        // Opaque text backgrounds avoid stale glyph backing pixels on systems
        // without DWM composition (notably older Windows / classic themes).
        SetBkMode(dc, OPAQUE);
        HBRUSH brush = (content || scrollbar) ? gThemeSurfaceBrush : gThemeWindowBrush;
        return reinterpret_cast<LRESULT>(brush ? brush : GetSysColorBrush(COLOR_BTNFACE));
    }
    case WM_CREATE: {
        gMain = hwnd;
        loadBirthdayReminderSettings();
        gBirthdayCakeIcon = static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_BIRTHDAY_CAKE),
            IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
        registerCalendarPageClass(GetModuleHandleW(nullptr));
        if (gAppIconLarge) SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(gAppIconLarge));
        if (gAppIconSmall) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(gAppIconSmall));
        loadProgramSettings(); trimImageCache(); loadNotificationSoundSettings(); loadWindowSettings();
        const std::wstring appearanceIni = appearanceSettingsIniPath();
        int savedTheme = GetPrivateProfileIntW(L"Appearance", L"Theme", -1, appearanceIni.c_str());
        if (savedTheme < 0) savedTheme = GetPrivateProfileIntW(L"Appearance", L"Theme", VRC_THEME_CLASSIC, settingsIniPath().c_str());
        gUiTheme = VrcClassicIsThemeIdValid(savedTheme) ? savedTheme : VRC_THEME_CLASSIC;
        loadValentineThemeResources();
        // CBT activation hook themes newly-created top-level windows before
        // their first visible activation; the discovery timer remains a fallback.
        installThemeCbtHook();
        { const std::wstring ini = settingsIniPath();
          gColumnFriendAdded = GetPrivateProfileIntW(L"Columns",L"FriendAdded",0,ini.c_str()) != 0;
          gColumnDateJoined = GetPrivateProfileIntW(L"Columns",L"DateJoined",0,ini.c_str()) != 0;
          gColumnVrcPlus = GetPrivateProfileIntW(L"Columns",L"VrcPlus",0,ini.c_str()) != 0;
          gColumnFavorite = GetPrivateProfileIntW(L"Columns",L"Favorite",0,ini.c_str()) != 0;
          gColumnFavoriteFolders = GetPrivateProfileIntW(L"Columns",L"FavoriteFolders",0,ini.c_str()) != 0;
          gColumnLastLogin = GetPrivateProfileIntW(L"Columns",L"LastLogin",0,ini.c_str()) != 0;
          gColumnDiscord = GetPrivateProfileIntW(L"Columns",L"Discord",0,ini.c_str()) != 0; } gFont = createApplicationFont();
        setupMenu(hwnd);
        addTrayNotificationIcon(hwnd);
        loadTransferIcons();
        WNDCLASSEXW transferClass{sizeof(transferClass)};
        transferClass.lpfnWndProc = TransferPanelProc; transferClass.hInstance = GetModuleHandleW(nullptr);
        transferClass.hCursor = LoadCursor(nullptr, IDC_APPSTARTING);
        transferClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        transferClass.lpszClassName = L"VRCClassicTransferPanel";
        RegisterClassExW(&transferClass);
        gUser = CreateWindowExW(WS_EX_CLIENTEDGE, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL, 0,0,0,180, hwnd, reinterpret_cast<HMENU>(IDC_USERNAME), nullptr, nullptr);
        gPass = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PASSWORD), nullptr, nullptr);
        gLogin = CreateWindowW(L"BUTTON", uiText(L"登入 VRChat").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_LOGIN), nullptr, nullptr);
        gRememberAccount = CreateWindowW(L"BUTTON", uiText(L"記住帳號").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_REMEMBER_ACCOUNT), nullptr, nullptr);
        gRememberPassword = CreateWindowW(L"BUTTON", uiText(L"記住密碼").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_REMEMBER_PASSWORD), nullptr, nullptr);
        gAccount = CreateWindowW(L"STATIC", uiText(L"未登入").c_str(), WS_CHILD | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_ACCOUNT), nullptr, nullptr);
        gSignalIndicator = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_NOTIFY, 0, 0, 18, 18, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (gSignalIndicator) SetWindowSubclass(gSignalIndicator, NetworkSignalSubclassProc, 1, 0);
        gOtpLabel = CreateWindowW(L"STATIC", uiText(L"Email 驗證碼：").c_str(), WS_CHILD | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_OTP_LABEL), nullptr, nullptr);
        gOtpCode = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_OTP_CODE), nullptr, nullptr);
        gOtpVerify = CreateWindowW(L"BUTTON", uiText(L"驗證").c_str(), WS_CHILD | WS_TABSTOP | BS_DEFPUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_OTP_VERIFY), nullptr, nullptr);
        gOtpCancel = CreateWindowW(L"BUTTON", uiText(L"取消").c_str(), WS_CHILD | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_OTP_CANCEL), nullptr, nullptr);
        gSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_SEARCH), nullptr, nullptr);
        gSearchClear = CreateWindowW(L"BUTTON", L"×", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_SEARCH_CLEAR), nullptr, nullptr);
        gSearchButton = CreateWindowW(L"BUTTON", uiText(L"搜尋").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_SEARCH_BUTTON), nullptr, nullptr);
        gRefresh = CreateWindowW(L"BUTTON", uiText(L"重新整理").c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_REFRESH), nullptr, nullptr);
        gResourceUploadButton = CreateWindowW(L"BUTTON", uiText(L"上傳…").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_RESOURCE_UPLOAD), nullptr, nullptr);
        gSortLabel = CreateWindowW(L"STATIC", uiText(L"排序：").c_str(), WS_CHILD | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_SORT_LABEL), nullptr, nullptr);
        gSort = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_SORT), nullptr, nullptr);
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"自訂順序"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"名稱 A → Z"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"狀態：線上優先"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"位置 A → Z"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"平台 A → Z"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"房間名稱 A → Z"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"房間好友數量 ↓"));
        SendMessageW(gSort, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"平均親密值 ↓"));
        SendMessageW(gSort, CB_SETCURSEL, 0, 0);
        gMoveUp = CreateWindowW(L"BUTTON", uiText(L"上移").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_MOVE_UP), nullptr, nullptr);
        gMoveDown = CreateWindowW(L"BUTTON", uiText(L"下移").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_MOVE_DOWN), nullptr, nullptr);
        gPageSizeLabel = CreateWindowW(L"STATIC", uiText(L"每頁：").c_str(), WS_CHILD | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_SIZE_LABEL), nullptr, nullptr);
        gPageLabel = CreateWindowW(L"STATIC", uiText(L"第 1 / ? 頁").c_str(), WS_CHILD | SS_LEFT | SS_CENTERIMAGE, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_LABEL), nullptr, nullptr);
        gPageJumpEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_JUMP), nullptr, nullptr);
        gPageJumpButton = CreateWindowW(L"BUTTON", uiText(L"跳轉").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_JUMP_BUTTON), nullptr, nullptr);
        gPageJumpBackButton = CreateWindowW(L"BUTTON", uiText(L"回跳轉前").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_JUMP_BACK_BUTTON), nullptr, nullptr);
        gPageSizeCombo = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | CBS_DROPDOWN | WS_VSCROLL | CBS_AUTOHSCROLL, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_SIZE), nullptr, nullptr);
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"10 筆"));
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"25 筆"));
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"50 筆"));
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"100 筆"));
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"500 筆"));
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"1000 筆"));
        SendMessageW(gPageSizeCombo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"自訂…"));
        gPagePrevious = CreateWindowW(L"BUTTON", uiText(L"上一頁").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_PREVIOUS), nullptr, nullptr);
        gPageNext = CreateWindowW(L"BUTTON", uiText(L"下一頁").c_str(), WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_PAGE_NEXT), nullptr, nullptr);
        SetWindowSubclass(gPagePrevious, PageButtonSubclassProc, 1, 0);
        SetWindowSubclass(gPageNext, PageButtonSubclassProc, 2, 0);
        gTree = CreateWindowExW(WS_EX_CLIENTEDGE, WC_TREEVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | TVS_SHOWSELALWAYS, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_TREE), nullptr, nullptr);
        gList = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS, 0,0,0,0, hwnd, reinterpret_cast<HMENU>(IDC_LIST), nullptr, nullptr);
        if (gList) { applyClassic(gList); SetWindowSubclass(gList, FriendLocationListSubclassProc, 4, 0); }
        gOverviewBannerControl = CreateWindowExW(WS_EX_CLIENTEDGE, L"STATIC", L"", WS_CHILD | WS_CLIPSIBLINGS | SS_NOTIFY,
            191, 104, 640, 96, hwnd, reinterpret_cast<HMENU>(IDC_OVERVIEW_BANNER), GetModuleHandleW(nullptr), nullptr);
        if (gOverviewBannerControl) SetWindowSubclass(gOverviewBannerControl, OverviewBannerSubclassProc, 1, 0);
        // Deliberately omit WS_CLIPSIBLINGS: the panel must cover the list control while busy.
        gTransferPanel = CreateWindowExW(WS_EX_STATICEDGE, L"VRCClassicTransferPanel", L"", WS_CHILD, 0,0,420,164, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
        gStatus = CreateWindowExW(0, STATUSCLASSNAMEW, uiText(L"就緒。請先登入 VRChat。").c_str(), WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0,0,0,0, hwnd, nullptr, nullptr, nullptr);
        gCalendarPage = CreateWindowExW(0, L"VRCClassicCalendarPage", L"", WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
            191, 40, 640, 480, hwnd, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (gCalendarPage) { ShowWindow(gCalendarPage, SW_HIDE); if (gFont) SendMessageW(gCalendarPage, WM_SETFONT, reinterpret_cast<WPARAM>(gFont), TRUE); }
        HWND controls[] = {gUser,gPass,gLogin,gRememberAccount,gRememberPassword,gAccount,gSignalIndicator,gOtpLabel,gOtpCode,gOtpVerify,gOtpCancel,gSearch,gSearchClear,gSearchButton,gRefresh,gResourceUploadButton,gSortLabel,gSort,gMoveUp,gMoveDown,gPageSizeLabel,gPageSizeCombo,gPagePrevious,gPageNext,gPageLabel,gPageJumpEdit,gPageJumpButton,gPageJumpBackButton,gTree,gList,gOverviewBannerControl,gTransferPanel,gStatus};
        for (HWND c : controls) { setFont(c); applyClassic(c); }
        SendMessageW(gList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER | LVS_EX_HEADERDRAGDROP);
        setupColumnsForView(ViewKind::Overview);
        HTREEITEM root = addTreeItem(L"VRC Classic", static_cast<LPARAM>(-1)); TreeView_Expand(gTree, root, TVE_EXPAND);
        gOverviewTreeItem = addTreeItem(L"賬戶資訊", static_cast<LPARAM>(ViewKind::Overview), root);
        HTREEITEM social = addTreeItem(L"社交", static_cast<LPARAM>(-1), root); TreeView_Expand(gTree, social, TVE_EXPAND);
        addTreeItem(L"資訊與動態", static_cast<LPARAM>(ViewKind::Activity), social);
        addTreeItem(L"好友的位置", static_cast<LPARAM>(ViewKind::FriendLocations), social);
        addTreeItem(L"VRChat 線上", static_cast<LPARAM>(ViewKind::OnlineFriends), social);
        addTreeItem(L"WEB 線上", static_cast<LPARAM>(ViewKind::WebOnlineFriends), social);
        addTreeItem(L"所有好友", static_cast<LPARAM>(ViewKind::Friends), social);
        gFavoriteCategoryItems[0] = addTreeItem(L"收藏好友", static_cast<LPARAM>(ViewKind::FavoriteFriends), social);
        HTREEITEM resources = addTreeItem(L"資源管理", static_cast<LPARAM>(-1), root); TreeView_Expand(gTree, resources, TVE_EXPAND);
        gFavoriteCategoryItems[1] = addTreeItem(L"收藏世界", static_cast<LPARAM>(ViewKind::FavoriteWorlds), resources);
        gFavoriteCategoryItems[2] = addTreeItem(L"收藏模型／Avatar", static_cast<LPARAM>(ViewKind::FavoriteAvatars), resources);
        addTreeItem(L"上傳的模型", static_cast<LPARAM>(ViewKind::UploadedAvatars), resources);
        addTreeItem(L"上傳的世界", static_cast<LPARAM>(ViewKind::UploadedWorlds), resources);
        addTreeItem(L"拍立得與貼圖管理", static_cast<LPARAM>(ViewKind::PrintsStickers), resources);
        addTreeItem(L"使用者搜尋", static_cast<LPARAM>(ViewKind::Users), root);
        addTreeItem(L"世界搜尋", static_cast<LPARAM>(ViewKind::Worlds), root);
        addTreeItem(L"收件箱", static_cast<LPARAM>(ViewKind::Notifications), root);
        addTreeItem(L"行事曆", kCalendarNavigationItemData, root);
        addTreeItem(L"TC", kTcNavigationItemData, root);
        layout(hwnd);
        loadPagingSettings();
        SetTimer(hwnd, IDT_AUTO_REFRESH, 5000, nullptr);
        SetTimer(hwnd, IDT_THEME_DISCOVERY, 1000, nullptr);
        SetTimer(hwnd, IDT_BIRTHDAY_CHECK, 60000, nullptr);
        CheckDlgButton(hwnd, IDC_REMEMBER_ACCOUNT, BST_CHECKED);
        CheckDlgButton(hwnd, IDC_REMEMBER_PASSWORD, BST_UNCHECKED);
        loadSavedAccounts();
        updateLoggedInUi();
        restoreSavedSession();
        ShowWindow(gSortLabel, SW_HIDE); ShowWindow(gSort, SW_HIDE); ShowWindow(gMoveUp, SW_HIDE); ShowWindow(gMoveDown, SW_HIDE);
        applyMainTheme(hwnd);
        setStatus(uiText(L"就緒。可輸入帳號，或使用帳號欄的下拉箭頭選擇已保存帳號。")); return 0;
    }
    case WM_SIZE:
        if (wp == SIZE_MINIMIZED && gMinimizeToTray) { ShowWindow(hwnd, SW_HIDE); return 0; }
        layout(hwnd);
        if (VrcClassicIsCustomTheme(gUiTheme)) applyThemeToControlsInternal(hwnd, gUiTheme);
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_WINDOWPOSCHANGED:
        if (usesSkinnedMainChrome(gUiTheme))
            RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME | RDW_NOCHILDREN);
        break;
    case WM_CLOSE:
        if (gCloseToTray) { ShowWindow(hwnd, SW_HIDE); return 0; }
        DestroyWindow(hwnd); return 0;
    case WM_PARENTNOTIFY:
        if (VrcClassicIsCustomTheme(gUiTheme) && LOWORD(wp) == WM_CREATE) {
            HWND child = reinterpret_cast<HWND>(lp);
            // Theme only the newly-created child here. The discovery timer is
            // the fallback for descendants created later by nested controls.
            if (child && IsWindow(child)) applyOneControlTheme(child, true);
        }
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDM_THEME_CLASSIC: selectMainTheme(hwnd, VRC_THEME_CLASSIC); return 0;
        case IDM_THEME_VALENTINE: selectMainTheme(hwnd, VRC_THEME_VALENTINE); return 0;
        case IDM_THEME_XMAS2008BLUE: selectMainTheme(hwnd, VRC_THEME_XMAS2008BLUE); return 0;
        case IDM_THEME_PUMPKIN: selectMainTheme(hwnd, VRC_THEME_PUMPKIN); return 0;
        case IDM_THEME_SUMMER2008: selectMainTheme(hwnd, VRC_THEME_SUMMER2008); return 0;
        case IDM_THEME_SPRINGTIME: selectMainTheme(hwnd, VRC_THEME_SPRINGTIME); return 0;
        case IDM_THEME_MONEYTWINS: selectMainTheme(hwnd, VRC_THEME_MONEYTWINS); return 0;
        case IDM_THEME_DARKSIDE: selectMainTheme(hwnd, VRC_THEME_DARKSIDE); return 0;
        case IDM_THEME_OFFICE2007PINK: selectMainTheme(hwnd, VRC_THEME_OFFICE2007PINK); return 0;
        case IDM_THEME_CARAMEL: selectMainTheme(hwnd, VRC_THEME_CARAMEL); return 0;
        case IDM_APPICON_CURRENT: selectAppIconStyle(1); return 0;
        case IDM_APPICON_0556: selectAppIconStyle(0); return 0;
        case IDC_LOGIN: doLogin(); return 0;
        case IDC_USERNAME:
            if (HIWORD(wp) == CBN_SELCHANGE) loadSelectedAccountPassword();
            else if (HIWORD(wp) == CBN_EDITCHANGE && !gChangingAccountUi &&
                     getText(gUser) != gLoadedCredentialAccount) {
                SetWindowTextW(gPass, L"");
                CheckDlgButton(hwnd, IDC_REMEMBER_PASSWORD, BST_UNCHECKED);
                gLoadedCredentialAccount.clear();
            }
            return 0;
        case IDC_OTP_VERIFY: submitTwoFactor(); return 0;
        case IDC_OTP_CANCEL: cancelTwoFactor(); return 0;
        case IDC_SEARCH:
            if (HIWORD(wp) == EN_CHANGE && !gBusy.load()) {
                if (gView == ViewKind::Activity) {
                    gCurrentPage = 0;
                    renderActivityFeed();
                } else if (gView == ViewKind::Friends || gView == ViewKind::OnlineFriends ||
                           gView == ViewKind::WebOnlineFriends) {
                    renderFriends(getText(gSearch));
                }
            }
            return 0;
        case IDC_SEARCH_BUTTON:
            gCurrentPage = 0;
            if (gView == ViewKind::Friends || gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends) renderFriends(getText(gSearch));
            else if (gView == ViewKind::Activity) renderActivityFeed();
            else if (gView == ViewKind::Users || gView == ViewKind::Worlds || gView == ViewKind::UploadedAvatars || gView == ViewKind::UploadedWorlds || gView == ViewKind::PrintsStickers || gView == ViewKind::FriendLocations) loadView(getText(gSearch));
            else MessageBoxW(hwnd, uiText(L"搜尋可用於好友、使用者、世界、資訊與動態，以及資源管理頁面。").c_str(), kAppName, MB_OK | MB_ICONINFORMATION);
            return 0;
        case IDC_SEARCH_CLEAR:
            SetWindowTextW(gSearch, L"");
            SetFocus(gSearch);
            gCurrentPage = 0;
            if (gView == ViewKind::Activity) renderActivityFeed();
            else if (gView == ViewKind::Friends || gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends) renderFriends(L"");
            else if (gView == ViewKind::Users || gView == ViewKind::Worlds || gView == ViewKind::UploadedAvatars || gView == ViewKind::UploadedWorlds || gView == ViewKind::PrintsStickers || gView == ViewKind::FriendLocations) loadView(L"");
            return 0;
        case IDC_SORT:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                const int mode = static_cast<int>(SendMessageW(gSort, CB_GETCURSEL, 0, 0));
                if (gView == ViewKind::Activity && mode >= 0 && mode <= 5) {
                    gActivityFilterMode = mode; gCurrentPage = 0; renderActivityFeed();
                } else if (gView == ViewKind::PrintsStickers && mode >= 0 && mode <= 2) {
                    gPrintStickerFilterMode.store(mode);
                    WritePrivateProfileStringW(L"ResourceViews", L"PrintStickerFilter", std::to_wstring(mode).c_str(), settingsIniPath().c_str());
                    gCurrentPage = 0; loadView(getText(gSearch));
                } else if (gView == ViewKind::FriendLocations && mode >= 5 && mode <= 7) {
                    gFriendLocationSortMode = mode - 5;
                    const std::wstring ini = settingsIniPath();
                    WritePrivateProfileStringW(L"FriendLocations", L"SortMode", std::to_wstring(gFriendLocationSortMode).c_str(), ini.c_str());
                    if (!gRows.empty()) { Json packed; packed.value = Json::Object{{"self", gCurrentUser}, {"friends", Json{gRows}}}; renderFriendLocations(packed); }
                } else if ((gView == ViewKind::Friends || gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends) && mode >= 0 && mode <= 4) {
                    gFriendSortMode = mode; saveFriendSettings(); renderFriends(getText(gSearch));
                }
            }
            return 0;
        case IDC_RESOURCE_UPLOAD:
            MessageBoxW(hwnd, uiText(L"VRChat 的 Creator Guidelines 不允許第三方軟體代替使用者上傳世界、Avatar 或其他內容。VRC Classic 會開啟官方 VRChat Home，請你在官方網站手動完成上傳。").c_str(), uiText(L"前往官方上傳頁面").c_str(), MB_OK | MB_ICONINFORMATION);
            ShellExecuteW(hwnd, L"open", L"https://vrchat.com/home", nullptr, nullptr, SW_SHOWNORMAL);
            return 0;
        case IDC_MOVE_UP: moveSelectedFriend(-1); return 0;
        case IDC_MOVE_DOWN: moveSelectedFriend(1); return 0;
        case IDC_PAGE_SIZE:
            if (isPagedView(gView) && !gBusy.load()) {
                if (HIWORD(wp) == CBN_SELCHANGE) {
                    const int index = static_cast<int>(SendMessageW(gPageSizeCombo, CB_GETCURSEL, 0, 0));
                    if (index == 6) {
                        SetWindowTextW(gPageSizeCombo, L""); SetFocus(gPageSizeCombo);
                        setStatus(L"請輸入自訂每頁筆數（1 至 1000），然後按 Tab 或移開焦點。 ");
                    } else if (index >= 0) {
                        gPageSize = selectedPageSize(); gCurrentPage = 0; gPageHasNext = false; savePagingSettings(); loadView();
                    }
                } else if (HIWORD(wp) == CBN_KILLFOCUS) {
                    const std::wstring raw = getText(gPageSizeCombo);
                    wchar_t* end = nullptr; const long custom = wcstol(raw.c_str(), &end, 10);
                    if (!raw.empty() && end && *end == L'\0' && custom >= 1 && custom <= 1000 && custom != gPageSize) {
                        gPageSize = static_cast<int>(custom); gCurrentPage = 0; gPageHasNext = false; savePagingSettings(); loadView();
                    } else if (raw.empty() || custom < 1 || custom > 1000) loadPagingSettings();
                }
            }
            return 0;
        case IDC_PAGE_PREVIOUS_FIRST:
            if (!gBusy.load() && gCurrentPage > 0) { gCurrentPage = 0; gPageHasNext = false; loadView(); }
            return 0;
        case IDC_PAGE_NEXT_LAST:
            if (!gBusy.load() && gPageTotalPages > 0 && gCurrentPage + 1 < gPageTotalPages) { gCurrentPage = gPageTotalPages - 1; gPageHasNext = false; loadView(); }
            return 0;
        case IDC_PAGE_JUMP_BACK_BUTTON:
            if (!gBusy.load() && gJumpReturnPage >= 0) {
                const int target = gJumpReturnPage; gJumpReturnPage = -1; gPendingPageJump = false; gPendingJumpReturnPage = -1;
                gCurrentPage = target; gPageHasNext = false; updatePagingControls(); loadView();
            }
            return 0;
        case IDC_PAGE_PREVIOUS:
            if (gCurrentPage > 0 && !gBusy.load()) { --gCurrentPage; gPageHasNext = false; loadView(); }
            return 0;
        case IDC_PAGE_NEXT:
            if ((gPageTotalPages > 0 ? gCurrentPage + 1 < gPageTotalPages : gPageHasNext) && !gBusy.load()) { ++gCurrentPage; gPageHasNext = false; loadView(); }
            return 0;
        case IDC_PAGE_JUMP_BUTTON:
            if (!gBusy.load()) {
                const int targetPage = _wtoi(getText(gPageJumpEdit).c_str());
                if (targetPage < 1 || (gPageTotalPages >= 0 && targetPage > gPageTotalPages)) {
                    MessageBoxW(hwnd, gPageTotalPages >= 0
                        ? (L"請輸入 1 至 " + std::to_wstring(std::max(1, gPageTotalPages)) + L" 之間的頁碼。").c_str()
                        : L"請輸入有效的頁碼。", kAppName, MB_OK | MB_ICONINFORMATION);
                    SetFocus(gPageJumpEdit); SendMessageW(gPageJumpEdit, EM_SETSEL, 0, -1);
                } else {
                    const int target = targetPage - 1;
                    if (target != gCurrentPage) {
                        gPendingJumpReturnPage = gCurrentPage; gPendingPageJump = true;
                        gJumpReturnPage = -1; updatePagingControls();
                        gCurrentPage = target; gPageHasNext = false; loadView();
                    }
                }
            }
            return 0;
        case IDC_REFRESH:
            if (!gCurrentUser.str("id").empty()) loadView();
            else MessageBoxW(hwnd, uiText(L"請先登入。").c_str(), kAppName, MB_ICONINFORMATION);
            return 0;
        case IDM_OPEN_SETTINGS:
            openSettingsWindow(); return 0;
        case IDM_CLEAR_ACTIVITY:
            if (gActivityDeleteArmed) {
                if (!gActivityDeleteReady) { MessageBeep(MB_ICONWARNING); return 0; }
                resetActivityDeleteArm();
                clearActivityHistoryFiles();
                return 0;
            }
            clearActivityHistoryWithTripleWarning(hwnd); return 0;
        case IDM_NOTIFICATION_SOUND_SETTINGS:
            showNotificationSoundSettings(); return 0;
        case IDM_PROXY_SETTINGS:
            showProxySettings(); return 0;
        case IDM_AUTO_REFRESH:
            gAutoRefreshEnabled = !gAutoRefreshEnabled; saveProgramSetting(L"AutoRefresh", gAutoRefreshEnabled);
            CheckMenuItem(gSettingsMenu, IDM_AUTO_REFRESH, MF_BYCOMMAND | (gAutoRefreshEnabled ? MF_CHECKED : MF_UNCHECKED));
            gNextAutoRefreshAt = 0; gNextOnlineFriendRefreshAt = 0;
            setStatus(gAutoRefreshEnabled ? L"背景自動更新已啟用。" : L"背景自動更新已停用。"); return 0;
        case IDM_MINIMIZE_TASKBAR:
        case IDM_MINIMIZE_TRAY:
            gMinimizeToTray = (LOWORD(wp) == IDM_MINIMIZE_TRAY);
            saveWindowSettings();
            CheckMenuItem(gSettingsMenu, IDM_MINIMIZE_TASKBAR, MF_BYCOMMAND | (gMinimizeToTray ? MF_UNCHECKED : MF_CHECKED));
            CheckMenuItem(gSettingsMenu, IDM_MINIMIZE_TRAY, MF_BYCOMMAND | (gMinimizeToTray ? MF_CHECKED : MF_UNCHECKED));
            setStatus(gMinimizeToTray ? L"最小化時將隱藏至通知區域。" : L"最小化時將顯示於工作列。"); return 0;
        case IDM_CLOSE_EXIT:
        case IDM_CLOSE_TRAY:
            gCloseToTray = (LOWORD(wp) == IDM_CLOSE_TRAY);
            saveWindowSettings();
            CheckMenuItem(gSettingsMenu, IDM_CLOSE_EXIT, MF_BYCOMMAND | (gCloseToTray ? MF_UNCHECKED : MF_CHECKED));
            CheckMenuItem(gSettingsMenu, IDM_CLOSE_TRAY, MF_BYCOMMAND | (gCloseToTray ? MF_CHECKED : MF_UNCHECKED));
            setStatus(gCloseToTray ? L"按下關閉按鈕時將隱藏至通知區域。" : L"按下關閉按鈕時將退出程式。"); return 0;
        case IDM_RUN_AT_STARTUP: {
            const bool requested = !gRunAtStartup;
            if (!setWindowsAutoStart(requested)) {
                MessageBoxW(hwnd, uiText(L"無法修改目前使用者的 Windows 自動啟動登錄值。").c_str(), kAppName, MB_OK | MB_ICONERROR);
                return 0;
            }
            gRunAtStartup = requested; saveWindowSettings();
            CheckMenuItem(gSettingsMenu, IDM_RUN_AT_STARTUP, MF_BYCOMMAND | (gRunAtStartup ? MF_CHECKED : MF_UNCHECKED));
            setStatus(gRunAtStartup ? L"已加入 Windows 登入時自動啟動。" : L"已移除 Windows 自動啟動項目。"); return 0;
        }
        case IDM_TRAY_RESTORE: ShowWindow(hwnd, SW_RESTORE); SetForegroundWindow(hwnd); return 0;
        case IDM_TRAY_EXIT: DestroyWindow(hwnd); return 0;
        case IDM_SHOW_UNFRIEND:
            gShowUnfriendAction = !gShowUnfriendAction; saveProgramSetting(L"ShowUnfriend", gShowUnfriendAction);
            CheckMenuItem(gSettingsMenu, IDM_SHOW_UNFRIEND, MF_BYCOMMAND | (gShowUnfriendAction ? MF_CHECKED : MF_UNCHECKED)); return 0;
        case IDM_SHOW_BLOCK:
            gShowBlockAction = !gShowBlockAction; saveProgramSetting(L"ShowBlock", gShowBlockAction);
            CheckMenuItem(gSettingsMenu, IDM_SHOW_BLOCK, MF_BYCOMMAND | (gShowBlockAction ? MF_CHECKED : MF_UNCHECKED)); return 0;
        case IDM_IMAGE_CACHE_ENABLE:
            gImageCacheEnabled.store(!gImageCacheEnabled.load());
            WritePrivateProfileStringW(L"ImageCache", L"Enabled", gImageCacheEnabled.load() ? L"1" : L"0", settingsIniPath().c_str());
            updateImageCacheMenuChecks();
            setStatus(gImageCacheEnabled.load() ? L"圖片快取已啟用；不影響 JSON／資料快取。" : L"圖片快取已停用；既有圖片檔案保留，不影響 JSON／資料快取。");
            return 0;
        case IDM_IMAGE_CACHE_500M:
        case IDM_IMAGE_CACHE_1G:
        case IDM_IMAGE_CACHE_2G:
        case IDM_IMAGE_CACHE_5G:
        case IDM_IMAGE_CACHE_10G:
        case IDM_IMAGE_CACHE_UNLIMITED: {
            if (LOWORD(wp) == IDM_IMAGE_CACHE_UNLIMITED) {
                const int answer = MessageBoxW(hwnd,
                    L"你正在啟用無限制圖片快取。\n\n圖片資源可能持續累積，經過一段時間後產生巨量快取檔案並占用大量磁碟空間。\n\n確定要使用無限制容量嗎？",
                    L"無限制圖片快取警告", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
                if (answer != IDYES) { updateImageCacheMenuChecks(); return 0; }
            }
            const unsigned long long limit = imageCacheLimitFromCommand(LOWORD(wp));
            gImageCacheMaxBytes.store(limit);
            const unsigned long long mb = limit == 0 ? 0 : limit / (1024ull * 1024ull);
            WritePrivateProfileStringW(L"ImageCache", L"MaxMB", std::to_wstring(mb).c_str(), settingsIniPath().c_str());
            trimImageCache(); updateImageCacheMenuChecks();
            setStatus(limit == 0 ? L"圖片快取容量已設為無限制。" : L"圖片快取容量限制已更新，並已按最近使用時間清理舊圖片。");
            return 0;
        }
        case IDM_SHOW_WORLD_IMAGES:
            gShowWorldImages = !gShowWorldImages;
            WritePrivateProfileStringW(L"ProfileImages", L"World", gShowWorldImages ? L"1" : L"0", settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_SHOW_WORLD_IMAGES, MF_BYCOMMAND | (gShowWorldImages ? MF_CHECKED : MF_UNCHECKED));
            notifyOpenProfileWindows();
            setStatus(gShowWorldImages ? L"資料卡世界封面已啟用。" : L"資料卡世界封面已停用，圖片佔位將同步收起。"); return 0;
        if (LOWORD(wp) >= IDM_ROOM_INVITE_FRIEND_BASE && LOWORD(wp) < IDM_ROOM_INVITE_FRIEND_BASE + 180) {
            auto inviteIt = gRoomInviteCommands.find(LOWORD(wp));
            if (inviteIt != gRoomInviteCommands.end() && !gContextRoomLocation.empty()) {
                const std::string friendId = inviteIt->second, location = gContextRoomLocation;
                runAsync([friendId, location]() {
                    gApi.command(L"POST", L"invite/" + utf8ToWide(friendId), "{\"instanceId\":" + jsonEscape(location) + "}");
                    setStatus(L"已向指定好友發送房間邀請。");
                }, false, true);
            }
            return 0;
        }
        case IDM_ROOM_OPEN:
            if (!gContextRoomLocation.empty()) openInstanceInfoCard(gContextRoomLocation);
            return 0;
        case IDM_ROOM_COPY:
            if (!gContextRoomLocation.empty()) copyTextToClipboard(hwnd, utf8ToWide(gContextRoomLocation));
            return 0;
        case IDM_ROOM_COPY_WORLD_ID: {
            const size_t colon = gContextRoomLocation.find(':');
            if (gContextRoomLocation.rfind("wrld_", 0) == 0) {
                const std::string worldId = colon == std::string::npos ? gContextRoomLocation : gContextRoomLocation.substr(0, colon);
                copyTextToClipboard(hwnd, utf8ToWide(worldId));
            }
            return 0;
        }
        case IDM_ROOM_COPY_ROOM_ID: {
            const size_t colon = gContextRoomLocation.find(':');
            if (colon != std::string::npos && colon + 1 < gContextRoomLocation.size())
                copyTextToClipboard(hwnd, utf8ToWide(gContextRoomLocation.substr(colon + 1)));
            return 0;
        }
        case IDM_ROOM_WORLD: {
            const size_t colon = gContextRoomLocation.find(':');
            if (gContextRoomLocation.rfind("wrld_", 0) == 0) {
                const std::string worldId = colon == std::string::npos ? gContextRoomLocation : gContextRoomLocation.substr(0, colon);
                runAsync([worldId]() {
                    Json world = gApi.get(L"worlds/" + utf8ToWide(worldId));
                    auto* result = new UiResult{ResultKind::Detail}; result->json = std::move(world); result->message = L"WORLD"; postResult(result);
                });
            }
            return 0;
        }
        case IDM_ROOM_FAVORITE: {
            const size_t colon = gContextRoomLocation.find(':');
            if (colon != std::string::npos && gContextRoomLocation.rfind("wrld_", 0) == 0) {
                auto state = std::make_shared<ProfileWindowState>();
                state->currentWorldId = gContextRoomLocation.substr(0, colon); state->entityId = state->currentWorldId;
                POINT point{}; GetCursorPos(&point); showWorldFavoriteContextMenu(hwnd, state, point);
            }
            return 0;
        }
        case IDM_ROOM_INVITE_SELF: {
            const std::string location = gContextRoomLocation;
            if (location.rfind("wrld_", 0) != 0 || location.find(':') == std::string::npos) { setStatus(L"房間 ID 不完整，無法邀請自己。"); return 0; }
            runAsync([location]() { gApi.command(L"POST", L"invite/myself/to/" + utf8ToWide(location), "{}"); setStatus(L"已送出邀請自己進入房間的請求。"); }, false, true);
            return 0;
        }
        case IDM_ROOM_LAUNCH: {
            const std::string location = gContextRoomLocation;
            if (location.rfind("wrld_", 0) == 0 && location.find(':') != std::string::npos) {
                const std::wstring uri = L"vrchat://launch/" + utf8ToWide(location);
                ShellExecuteW(hwnd, L"open", uri.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            return 0;
        }
        case IDM_SHOW_GROUP_IMAGES:
            gShowGroupImages = !gShowGroupImages;
            WritePrivateProfileStringW(L"ProfileImages", L"Group", gShowGroupImages ? L"1" : L"0", settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_SHOW_GROUP_IMAGES, MF_BYCOMMAND | (gShowGroupImages ? MF_CHECKED : MF_UNCHECKED));
            notifyOpenProfileWindows();
            setStatus(gShowGroupImages ? L"資料卡群組封面已啟用。" : L"資料卡群組封面已停用，欄位高度已同步調整。"); return 0;
        case IDM_SHOW_PRINT_PREVIEWS:
            gShowPrintStickerPreviews = !gShowPrintStickerPreviews;
            WritePrivateProfileStringW(L"ResourceViews", L"PrintStickerPreviews", gShowPrintStickerPreviews ? L"1" : L"0", settingsIniPath().c_str());
            if (gView == ViewKind::PrintsStickers) { setupColumnsForView(gView); rebuildCurrentRows(); }
            refreshSettingsWindowState();
            setStatus(gShowPrintStickerPreviews ? L"拍立得與貼圖預覽已啟用。" : L"拍立得與貼圖預覽已停用。"); return 0;
        case IDM_SHOW_RESOURCE_PREVIEWS:
            gShowResourcePreviews = !gShowResourcePreviews;
            WritePrivateProfileStringW(L"ResourceViews", L"ResourcePreviews", gShowResourcePreviews ? L"1" : L"0", settingsIniPath().c_str());
            if (gView == ViewKind::FavoriteWorlds || gView == ViewKind::FavoriteAvatars || gView == ViewKind::UploadedWorlds || gView == ViewKind::UploadedAvatars) { setupColumnsForView(gView); rebuildCurrentRows(); }
            refreshSettingsWindowState();
            setStatus(gShowResourcePreviews ? L"收藏與上傳資源縮圖已啟用。" : L"收藏與上傳資源縮圖已停用。"); return 0;
        case IDM_SHOW_FRIEND_IMAGES:
            gShowFriendImages = !gShowFriendImages;
            WritePrivateProfileStringW(L"FriendLists", L"ShowFriendImages", gShowFriendImages ? L"1" : L"0", settingsIniPath().c_str());
            if (gView == ViewKind::FriendLocations) {
                loadView(); // Rebuild room groups as well as the per-friend image column.
            } else if (gView == ViewKind::Friends || gView == ViewKind::OnlineFriends ||
                gView == ViewKind::WebOnlineFriends || gView == ViewKind::FavoriteFriends) {
                setupColumnsForView(gView); rebuildCurrentRows();
            }
            refreshSettingsWindowState();
            setStatus(gShowFriendImages ? L"好友列表縮圖已啟用。" : L"好友列表縮圖已停用，名稱已恢復左側對齊與一般列高。"); return 0;
        case IDM_SHOW_ROOM_IMAGES:
            gShowRoomImages = !gShowRoomImages;
            WritePrivateProfileStringW(L"FriendLocations", L"ShowRoomImages", gShowRoomImages ? L"1" : L"0", settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_SHOW_ROOM_IMAGES, MF_BYCOMMAND | (gShowRoomImages ? MF_CHECKED : MF_UNCHECKED));
            { std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex); gFriendLocationImageFailed.clear(); }
            if (gView == ViewKind::FriendLocations) loadView();
            setStatus(gShowRoomImages ? L"好友位置房間封面已啟用。" : L"好友位置房間封面已停用。資料快取與圖片快取不受影響。"); return 0;
        case IDM_COLUMN_FRIEND_ADDED: gColumnFriendAdded=!gColumnFriendAdded; saveProgramSetting(L"Columns_FriendAdded",gColumnFriendAdded); WritePrivateProfileStringW(L"Columns",L"FriendAdded",gColumnFriendAdded?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_FRIEND_ADDED, MF_BYCOMMAND | (gColumnFriendAdded?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_COLUMN_DATE_JOINED: gColumnDateJoined=!gColumnDateJoined; saveProgramSetting(L"Columns_DateJoined",gColumnDateJoined); WritePrivateProfileStringW(L"Columns",L"DateJoined",gColumnDateJoined?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_DATE_JOINED, MF_BYCOMMAND | (gColumnDateJoined?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_COLUMN_VRCPLUS: gColumnVrcPlus=!gColumnVrcPlus; saveProgramSetting(L"Columns_VrcPlus",gColumnVrcPlus); WritePrivateProfileStringW(L"Columns",L"VrcPlus",gColumnVrcPlus?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_VRCPLUS, MF_BYCOMMAND | (gColumnVrcPlus?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_COLUMN_FAVORITE: gColumnFavorite=!gColumnFavorite; saveProgramSetting(L"Columns_Favorite",gColumnFavorite); WritePrivateProfileStringW(L"Columns",L"Favorite",gColumnFavorite?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_FAVORITE, MF_BYCOMMAND | (gColumnFavorite?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_COLUMN_FAVORITE_FOLDERS: gColumnFavoriteFolders=!gColumnFavoriteFolders; saveProgramSetting(L"Columns_FavoriteFolders",gColumnFavoriteFolders); WritePrivateProfileStringW(L"Columns",L"FavoriteFolders",gColumnFavoriteFolders?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_FAVORITE_FOLDERS, MF_BYCOMMAND | (gColumnFavoriteFolders?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_COLUMN_LAST_LOGIN: gColumnLastLogin=!gColumnLastLogin; saveProgramSetting(L"Columns_LastLogin",gColumnLastLogin); WritePrivateProfileStringW(L"Columns",L"LastLogin",gColumnLastLogin?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_LAST_LOGIN, MF_BYCOMMAND | (gColumnLastLogin?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_COLUMN_DISCORD: gColumnDiscord=!gColumnDiscord; saveProgramSetting(L"Columns_Discord",gColumnDiscord); WritePrivateProfileStringW(L"Columns",L"Discord",gColumnDiscord?L"1":L"0",settingsIniPath().c_str());
            CheckMenuItem(gSettingsMenu, IDM_COLUMN_DISCORD, MF_BYCOMMAND | (gColumnDiscord?MF_CHECKED:MF_UNCHECKED));
            setupColumnsForView(gView); rebuildCurrentRows(); return 0;
        case IDM_RESOURCE_COPY_URL: {
            const std::string url = resourceImageUrl(ViewKind::PrintsStickers, gContextResource);
            if (!url.empty()) copyTextToClipboard(hwnd, utf8ToWide(url));
            return 0;
        }
        case IDM_RESOURCE_SAVE_IMAGE: {
            const std::string url = resourceImageUrl(ViewKind::PrintsStickers, gContextResource);
            if (!url.empty()) {
                std::wstring base = jsonText(gContextResource, "resourceDisplayName", L"拍立得");
                for (wchar_t& ch : base) if (wcschr(L"\\/:*?\"<>|", ch)) ch = L'_';
                if (base.empty()) base = L"拍立得";
                saveImageUrlAs(hwnd, url, base + L".png");
            }
            return 0;
        }
        case IDM_RESOURCE_OPEN_IMAGE: {
            openPrintStickerPreview(hwnd, gContextResource);
            return 0;
        }
        case IDM_USER_PROFILE:
            if (!gContextUser.str("id").empty()) showDetail(gContextUser, gContextView); return 0;
        case IDM_USER_FAVORITES: {
            POINT point{}; GetCursorPos(&point); showUserFavoriteContextMenu(hwnd, gContextUser, point); return 0;
        }
        case IDM_USER_COPY_ID:
            if (!gContextUser.str("id").empty()) copyTextToClipboard(hwnd, utf8ToWide(gContextUser.str("id")));
            return 0;
        case IDM_USER_FRIEND_REQUEST:
        case IDM_USER_REQUEST_INVITE:
        case IDM_USER_SEND_INVITE:
        case IDM_USER_BOOP:
        case IDM_USER_UNFRIEND:
        case IDM_USER_BLOCK:
            startUserAction(LOWORD(wp)); return 0;
        case 1: SetFocus(gUser); return 0;
        case 2: {
            if (gBusy.load()) { MessageBeep(MB_ICONWARNING); return 0; }
            {
                std::lock_guard<std::mutex> backgroundGuard(gBackgroundMutex);
                if (!gBackgroundInFlight.empty()) {
                    setStatus(L"背景資料更新尚未完成，請稍候片刻再登出或切換帳戶。");
                    MessageBeep(MB_ICONWARNING); return 0;
                }
            }
            const std::string oldAccountId = gCurrentUser.str("id");
            gCalendarPageActive = false; if (gCalendarPage) ShowWindow(gCalendarPage, SW_HIDE);
            gBirthdayFriendContacts.clear(); gFriendBirthdays.clear(); gBirthdayAccountId.clear();
            gBirthdayContactsLoaded = false; gBirthdayFriendLoadInFlight.store(false);
            if (gTcPage) { VRCClassicTC_DestroyPage(gTcPage); gTcPage = nullptr; gTcPageActive = false; gTcPageAccountId.clear(); }
            deleteStoredSessionCookie(getText(gUser));
            gApi.clearCookies(); invalidateAccountMemoryCache();
            { std::lock_guard<std::mutex> cacheGuard(gCacheCatalogMutex); gCacheCatalog.clear(); gCacheSweepCursor = 0; gCacheCatalogAccountId.clear(); }
            gCurrentCacheKey.clear(); ++gCurrentGeneration;
            invalidateFriendFeedCounts(oldAccountId);
            gCurrentUser = Json{}; gAllFriends.clear(); gRows.clear(); gFriendOrder.clear(); gFriendSettingsAccount.clear();
            gOverviewBannerUrl.clear(); gOverviewBannerBitmap.reset(); gOverviewBannerError.clear(); gOverviewBannerPending = false;
            gAwaitingTwoFactor = false; gEmailOtp = false; gView = ViewKind::Overview; gCurrentPage = 0; gPageHasNext = false;
            gPageTotalPages = -1; gPageTotalRecords = -1;
            clearFavoriteFolders(); gCurrentFavoriteGroupName.clear(); gCurrentFavoriteGroupDisplayName.clear(); gCurrentFavoriteGroupCount = -1;
            updateLoggedInUi(); updatePagingControls(); clearRows();
            if (gOverviewBannerControl) InvalidateRect(gOverviewBannerControl, nullptr, FALSE);
            if (gMain && IsWindow(gMain)) layout(gMain);
            loadSavedAccounts(); ShowWindow(gSortLabel, SW_HIDE); ShowWindow(gSort, SW_HIDE); ShowWindow(gMoveUp, SW_HIDE); ShowWindow(gMoveDown, SW_HIDE);
            SetFocus(gUser); setStatus(L"已登出。可從帳號下拉清單選擇另一個帳號。"); return 0;
        }
        case 3: DestroyWindow(hwnd); return 0;
        case 4: if (!gCurrentUser.str("id").empty()) loadView(); return 0;
        case 5: {
            const std::wstring aboutText =
                uiText(L"VRC Classic 0.6.4\n原生 Win32 VRChat Companion\n\n") +
                uiText(L"Copyright © KAGAMINEENA 2026\nTASOFT 1997–2026\n\n本程式為開源、免費軟體。\n本程式不是 VRChat 官方軟體，也不是 VRChat／VRCX 官方分支。\n親密值計算系統僅限本機運作，並非 VRChat 官方資料。\n\n本程式依現況提供，使用者應自行承擔使用本程式所產生的風險與後果；KAGAMINEENA 不對因使用本程式而產生的任何損失或後果負責。" );
            MessageBoxW(hwnd, aboutText.c_str(), kAppName, MB_OK | MB_ICONINFORMATION); return 0;
        }
        case 6: ShellExecuteW(hwnd, L"open", L"https://vrchat.community/", nullptr, nullptr, SW_SHOWNORMAL); return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (usesSkinnedMainChrome(gUiTheme)) {
            if (GET_Y_LPARAM(lp) < 0) {
                POINT screenPoint{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                ClientToScreen(hwnd, &screenPoint);
                const int hot = valentineMenuIndexAt(hwnd, screenPoint);
                if (hot != gValentineHotMenuItem) {
                    gValentineHotMenuItem = hot;
                    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
                }
                TRACKMOUSEEVENT track{}; track.cbSize = sizeof(track);
                track.dwFlags = TME_LEAVE; track.hwndTrack = hwnd;
                TrackMouseEvent(&track);
                return 0;
            } else if (gValentineHotMenuItem != -1) {
                gValentineHotMenuItem = -1;
                RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_FRAME);
            }
        }
        if (gFriendDragActive && gFriendDragImage) {
            POINT screenPoint{static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
            ClientToScreen(hwnd, &screenPoint);
            POINT listPoint = screenPoint;
            ScreenToClient(gList, &listPoint);
            ImageList_DragMove(listPoint.x, listPoint.y);
            LVHITTESTINFO hit{}; hit.pt = listPoint;
            gFriendDragTarget = ListView_HitTest(gList, &hit);
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (usesSkinnedMainChrome(gUiTheme) && GET_Y_LPARAM(lp) < 0) {
            POINT screenPoint{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ClientToScreen(hwnd, &screenPoint);
            openValentineMenuAt(hwnd, screenPoint);
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if (gFriendDragActive) { finishFriendDrag(true); return 0; }
        break;
    case WM_CAPTURECHANGED:
        if (gFriendDragActive && reinterpret_cast<HWND>(lp) != hwnd) finishFriendDrag(false);
        break;
    case WM_NOTIFY:
        if (VrcClassicIsCustomTheme(gUiTheme) &&
            reinterpret_cast<NMHDR*>(lp)->hwndFrom == gTree &&
            reinterpret_cast<NMHDR*>(lp)->code == NM_CUSTOMDRAW) {
            auto* draw = reinterpret_cast<NMTVCUSTOMDRAW*>(lp);
            const VrcThemePalette treePalette = VrcClassicGetThemePalette(gUiTheme);
            if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
            if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                const bool selected = (draw->nmcd.uItemState & CDIS_SELECTED) != 0;
                draw->clrText = selected ? treePalette.selectionText : treePalette.text;
                draw->clrTextBk = selected ? treePalette.selection : treePalette.surface;
                return CDRF_NEWFONT;
            }
            return CDRF_DODEFAULT;
        }
        if ((VrcClassicIsCustomTheme(gUiTheme) || gView == ViewKind::FriendLocations) &&
            reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList &&
            reinterpret_cast<NMHDR*>(lp)->code == NM_CUSTOMDRAW) {
            auto* draw = reinterpret_cast<NMLVCUSTOMDRAW*>(lp);
            const VrcThemePalette listPalette = VrcClassicGetThemePalette(gUiTheme);
            const bool friendLocationsView = gView == ViewKind::FriendLocations;
            const bool listThemed = VrcClassicIsCustomTheme(gUiTheme);
            if (draw->nmcd.dwDrawStage == CDDS_PREPAINT)
                return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;

            // Group headers in LVS_GROUPVIEW are not list items. Handle them
            // explicitly instead of interpreting the group ID as a row index;
            // that prevents the black default group blocks on account sections.
            if (draw->dwItemType == LVCDI_GROUP &&
                draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                const bool themed = VrcClassicIsCustomTheme(gUiTheme);
                const COLORREF groupBack = themed ? listPalette.surfaceAlt : GetSysColor(COLOR_BTNFACE);
                const COLORREF groupText = themed ? listPalette.text : GetSysColor(COLOR_BTNTEXT);
                const COLORREF groupEdge = themed ? listPalette.border : GetSysColor(COLOR_3DSHADOW);
                wchar_t headerText[512]{};
                LVGROUP group{};
                group.cbSize = sizeof(group);
                group.mask = LVGF_HEADER | LVGF_STATE | LVGF_GROUPID;
                group.stateMask = LVGS_COLLAPSED;
                group.pszHeader = headerText;
                group.cchHeader = static_cast<int>(std::size(headerText));
                const int reportedGroup = static_cast<int>(draw->nmcd.dwItemSpec);
                int groupId = reportedGroup;
                int gotGroup = ListView_GetGroupInfo(gList, reportedGroup, &group);
                if (gotGroup < 0 || !headerText[0]) {
                    // Some older comctl32 variants report the group ordinal in
                    // dwItemSpec rather than the application's group ID.
                    LVGROUP byIndex{};
                    byIndex.cbSize = sizeof(byIndex);
                    byIndex.mask = LVGF_HEADER | LVGF_STATE | LVGF_GROUPID;
                    byIndex.stateMask = LVGS_COLLAPSED;
                    byIndex.pszHeader = headerText;
                    byIndex.cchHeader = static_cast<int>(std::size(headerText));
                    const int byIndexResult = ListView_GetGroupInfoByIndex(gList, reportedGroup, &byIndex);
                    if (byIndexResult >= 0 && headerText[0]) {
                        group = byIndex;
                        groupId = byIndex.iGroupId;
                        gotGroup = byIndexResult;
                    }
                }
                if (gotGroup < 0 || !headerText[0]) {
                    const int fallbackId = (groupId >= 1 && groupId <= 5) ? groupId : reportedGroup + 1;
                    const wchar_t* fallback = fallbackId == 1 ? L"帳戶基本資料" :
                        (fallbackId == 2 ? L"目前狀態與位置" : (fallbackId == 3 ? L"個人資料" :
                        (fallbackId == 4 ? L"目前代表的群組（雙擊開啟）" :
                        (fallbackId == 5 ? L"已加入的公開群組" : L""))));
                    if (*fallback) lstrcpynW(headerText, uiText(fallback).c_str(), static_cast<int>(std::size(headerText)));
                }
                if (headerText[0]) {
                    RECT groupRect = draw->nmcd.rc;
                    HBRUSH background = CreateSolidBrush(groupBack);
                    if (background) { FillRect(draw->nmcd.hdc, &groupRect, background); DeleteObject(background); }
                    HPEN border = CreatePen(PS_SOLID, 1, groupEdge);
                    if (border) {
                        HGDIOBJ oldPen = SelectObject(draw->nmcd.hdc, border);
                        MoveToEx(draw->nmcd.hdc, groupRect.left, groupRect.bottom - 1, nullptr);
                        LineTo(draw->nmcd.hdc, groupRect.right, groupRect.bottom - 1);
                        SelectObject(draw->nmcd.hdc, oldPen); DeleteObject(border);
                    }
                    const bool collapsed = (group.state & LVGS_COLLAPSED) != 0;
                    const int cy = (groupRect.top + groupRect.bottom) / 2;
                    POINT arrow[3]{};
                    if (collapsed) {
                        arrow[0] = POINT{groupRect.left + 9, cy - 4};
                        arrow[1] = POINT{groupRect.left + 9, cy + 4};
                        arrow[2] = POINT{groupRect.left + 14, cy};
                    } else {
                        arrow[0] = POINT{groupRect.left + 7, cy - 2};
                        arrow[1] = POINT{groupRect.left + 15, cy - 2};
                        arrow[2] = POINT{groupRect.left + 11, cy + 3};
                    }
                    HBRUSH arrowBrush = CreateSolidBrush(groupText);
                    if (arrowBrush) {
                        HGDIOBJ oldBrush = SelectObject(draw->nmcd.hdc, arrowBrush);
                        HGDIOBJ oldPen = SelectObject(draw->nmcd.hdc, GetStockObject(NULL_PEN));
                        Polygon(draw->nmcd.hdc, arrow, 3);
                        SelectObject(draw->nmcd.hdc, oldPen); SelectObject(draw->nmcd.hdc, oldBrush);
                        DeleteObject(arrowBrush);
                    }
                    RECT textRect = groupRect;
                    textRect.left += 22; textRect.right -= 8;
                    SetBkMode(draw->nmcd.hdc, TRANSPARENT);
                    SetTextColor(draw->nmcd.hdc, groupText);
                    HFONT groupFont = gFont ? gFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
                    HGDIOBJ oldFont = SelectObject(draw->nmcd.hdc, groupFont);
                    DrawTextW(draw->nmcd.hdc, headerText, -1, &textRect,
                        DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
                    SelectObject(draw->nmcd.hdc, oldFont);
                    return CDRF_SKIPDEFAULT;
                }
                // If the group metadata is unavailable, keep the native painter
                // rather than replacing the header with an empty rectangle.
                return CDRF_DODEFAULT;
            }

            if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                const int row = static_cast<int>(draw->nmcd.dwItemSpec);
                const bool selected = row >= 0 &&
                    (ListView_GetItemState(gList, row, LVIS_SELECTED) & LVIS_SELECTED) != 0;
                const COLORREF rowColor = selected
                    ? (listThemed ? listPalette.selection : GetSysColor(COLOR_HIGHLIGHT))
                    : (listThemed
                        ? ((row & 1) ? listPalette.surfaceAlt : listPalette.surface)
                        : GetSysColor(COLOR_WINDOW));
                draw->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
                HBRUSH rowBrush = CreateSolidBrush(rowColor);
                if (rowBrush) { FillRect(draw->nmcd.hdc, &draw->nmcd.rc, rowBrush); DeleteObject(rowBrush); }
                draw->clrTextBk = rowColor;
                draw->clrText = selected
                    ? (listThemed ? listPalette.selectionText : GetSysColor(COLOR_HIGHLIGHTTEXT))
                    : (listThemed ? listPalette.text : GetSysColor(COLOR_WINDOWTEXT));
                return CDRF_NOTIFYSUBITEMDRAW | CDRF_NOTIFYPOSTPAINT | CDRF_NEWFONT;
            }
            if (draw->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) {
                const int row = static_cast<int>(draw->nmcd.dwItemSpec);
                const bool selected = row >= 0 &&
                    (ListView_GetItemState(gList, row, LVIS_SELECTED) & LVIS_SELECTED) != 0;
                const COLORREF cellBack = selected
                    ? (listThemed ? listPalette.selection : GetSysColor(COLOR_HIGHLIGHT))
                    : (listThemed
                        ? ((row & 1) ? listPalette.surfaceAlt : listPalette.surface)
                        : GetSysColor(COLOR_WINDOW));
                const COLORREF cellText = selected
                    ? (listThemed ? listPalette.selectionText : GetSysColor(COLOR_HIGHLIGHTTEXT))
                    : (listThemed ? listPalette.text : GetSysColor(COLOR_WINDOWTEXT));
                draw->clrTextBk = cellBack;
                draw->clrText = cellText;
                SetBkMode(draw->nmcd.hdc, OPAQUE);
                SetBkColor(draw->nmcd.hdc, cellBack);

                if (friendLocationsView) {
                    int nameSubItem = -1;
                    for (size_t column = 0; column < gColumnDefs.size(); ++column)
                        if (gColumnDefs[column].key == COL_NAME) { nameSubItem = static_cast<int>(column); break; }
                    if (draw->iSubItem == nameSubItem && row >= 0 && row < static_cast<int>(gRows.size())) {
                        RECT cell{};
                        if (ListView_GetSubItemRect(gList, row, nameSubItem, LVIR_BOUNDS, &cell)) {
                            HBRUSH backBrush = CreateSolidBrush(cellBack);
                            if (backBrush) { FillRect(draw->nmcd.hdc, &cell, backBrush); DeleteObject(backBrush); }
                            // Preserve the optional 48x36 friend preview. Because
                            // this name subitem is owner-drawn, its image must be
                            // painted explicitly before the LED and text.
                            bool hasFriendThumbnail = false;
                            int thumbnailWidth = 0;
                            if (gShowFriendImages && gResourceImageList &&
                                ListView_GetImageList(gList, LVSIL_SMALL) == gResourceImageList) {
                                LVITEMW imageItem{};
                                imageItem.mask = LVIF_IMAGE;
                                imageItem.iItem = row;
                                imageItem.iSubItem = nameSubItem;
                                if (ListView_GetItem(gList, &imageItem) && imageItem.iImage >= 0) {
                                    const int imageY = cell.top + (std::max)(0,
                                        (static_cast<int>(cell.bottom - cell.top) - 36) / 2);
                                    ImageList_DrawEx(gResourceImageList, imageItem.iImage, draw->nmcd.hdc,
                                        cell.left + 4, imageY, 48, 36, CLR_NONE, CLR_NONE, ILD_TRANSPARENT);
                                    hasFriendThumbnail = true;
                                    thumbnailWidth = 48;
                                }
                            }
                            const COLORREF led = profileStatusColor(gRows[static_cast<size_t>(row)]);
                            const COLORREF edge = RGB(GetRValue(led) * 2 / 3,
                                GetGValue(led) * 2 / 3, GetBValue(led) * 2 / 3);
                            const int diameter = (std::min)(11, (std::max)(6, static_cast<int>(cell.bottom - cell.top) - 10));
                            // When thumbnails are enabled, put the lamp after the
                            // thumbnail; otherwise keep it at the leading edge.
                            const int lampX = cell.left + (hasFriendThumbnail ? thumbnailWidth + 8 : 8);
                            const int lampY = (cell.top + cell.bottom - diameter) / 2;
                            RECT lampRect{lampX, lampY, lampX + diameter, lampY + diameter};
                            HBRUSH lampBrush = CreateSolidBrush(led);
                            HPEN lampPen = CreatePen(PS_SOLID, 1, edge);
                            if (lampBrush && lampPen) {
                                HGDIOBJ oldBrush = SelectObject(draw->nmcd.hdc, lampBrush);
                                HGDIOBJ oldPen = SelectObject(draw->nmcd.hdc, lampPen);
                                Ellipse(draw->nmcd.hdc, lampRect.left, lampRect.top, lampRect.right, lampRect.bottom);
                                SelectObject(draw->nmcd.hdc, oldPen); SelectObject(draw->nmcd.hdc, oldBrush);
                            }
                            if (lampPen) DeleteObject(lampPen);
                            if (lampBrush) DeleteObject(lampBrush);
                            RECT shine{lampX + 2, lampY + 2, lampX + 5, lampY + 5};
                            HBRUSH shineBrush = CreateSolidBrush(RGB(255, 255, 255));
                            if (shineBrush) { Ellipse(draw->nmcd.hdc, shine.left, shine.top, shine.right, shine.bottom); DeleteObject(shineBrush); }

                            const std::wstring friendName = columnValue(gRows[static_cast<size_t>(row)], gView, COL_NAME);
                            RECT textRect = cell;
                            textRect.left = lampX + diameter + 7;
                            textRect.right -= 4;
                            SetBkMode(draw->nmcd.hdc, TRANSPARENT);
                            SetTextColor(draw->nmcd.hdc, cellText);
                            HFONT listFont = gFont ? gFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
                            HGDIOBJ oldFont = SelectObject(draw->nmcd.hdc, listFont);
                            DrawTextW(draw->nmcd.hdc, friendName.c_str(), static_cast<int>(friendName.size()),
                                &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                            if (oldFont) SelectObject(draw->nmcd.hdc, oldFont);
                            return CDRF_SKIPDEFAULT;
                        }
                    }
                }
                return CDRF_NEWFONT;
            }
            return CDRF_DODEFAULT;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && gView == ViewKind::FriendLocations &&
            reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK) {
            auto* click = reinterpret_cast<NMLISTVIEW*>(lp);
            POINT clientPoint = click->ptAction;
            bool handledRoomHeader = false;
            for (const auto& header : gFriendLocationHeaders) {
                if (!isRoomHeaderActionPoint(gList, header, clientPoint)) continue;
                handledRoomHeader = true;
                if (reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK) {
                    gContextRoomLocation = header.location;
                    HMENU roomMenu = CreatePopupMenu();
                    if (roomMenu) {
                        AppendMenuW(roomMenu, MF_STRING, IDM_ROOM_OPEN, uiText(L"查看房間資訊").c_str());
                        AppendMenuW(roomMenu, MF_STRING, IDM_ROOM_WORLD, uiText(L"查看世界資訊").c_str());
                        AppendMenuW(roomMenu, MF_STRING, IDM_ROOM_COPY, uiText(L"複製完整房間 ID").c_str());
                        AppendMenuW(roomMenu, MF_STRING, IDM_ROOM_FAVORITE, uiText(L"收藏／管理此世界收藏夾…").c_str());
                        AppendMenuW(roomMenu, MF_SEPARATOR, 0, nullptr);
                        AppendMenuW(roomMenu, MF_STRING, IDM_ROOM_INVITE_SELF, uiText(L"邀請自己到此房間").c_str());
                        HMENU inviteMenu = CreatePopupMenu();
                        gRoomInviteCommands.clear();
                        if (inviteMenu) {
                            UINT nextId = IDM_ROOM_INVITE_FRIEND_BASE;
                            for (const Json& friendRow : gAllFriends) {
                                const std::string friendId = friendRow.str("id");
                                if (friendId.empty() || friendId == gCurrentUser.str("id") || nextId >= IDM_ROOM_INVITE_FRIEND_BASE + 180) continue;
                                const std::wstring friendName = jsonText(friendRow, "displayName", utf8ToWide(friendId));
                                AppendMenuW(inviteMenu, MF_STRING, nextId, friendName.c_str());
                                gRoomInviteCommands[nextId++] = friendId;
                            }
                            AppendMenuW(roomMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(inviteMenu), uiText(L"邀請好友到此房間").c_str());
                        }
                        AppendMenuW(roomMenu, MF_STRING, IDM_ROOM_LAUNCH, uiText(L"在 VRChat 中開啟此房間").c_str());
                        POINT screenPoint = clientPoint; ClientToScreen(gList, &screenPoint);
                        applyPopupMenuTheme(roomMenu);
                        TrackPopupMenu(roomMenu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screenPoint.x, screenPoint.y, 0, hwnd, nullptr);
                        DestroyMenu(roomMenu);
                    }
                }
                break;
            }
            if (handledRoomHeader) return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK && gView == ViewKind::Activity) {
            POINT screen{}; GetCursorPos(&screen); POINT client = screen; ScreenToClient(gList, &client);
            LVHITTESTINFO hit{}; hit.pt = client; const int rowIndex = ListView_SubItemHitTest(gList, &hit);
            if (rowIndex < 0 || rowIndex >= static_cast<int>(gRows.size())) return 0;
            ListView_SetItemState(gList, -1, 0, LVIS_SELECTED);
            ListView_SetItemState(gList, rowIndex, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            const Json item = gRows[static_cast<size_t>(rowIndex)];
            gContextRoomLocation = item.str("roomLocation");
            if (gContextRoomLocation.empty() && item.str("location").rfind("wrld_", 0) == 0)
                gContextRoomLocation = item.str("location");
            const std::string worldId = item.str("worldId").empty() && gContextRoomLocation.rfind("wrld_", 0) == 0
                ? gContextRoomLocation.substr(0, gContextRoomLocation.find(':')) : item.str("worldId");
            const std::string instanceId = item.str("instanceId").empty() && gContextRoomLocation.find(':') != std::string::npos
                ? gContextRoomLocation.substr(gContextRoomLocation.find(':') + 1) : item.str("instanceId");
            // Older history rows may keep worldId and instanceId separately,
            // while roomLocation only contains the world ID. Reconstruct the
            // full location so room actions work for both old and new records.
            if (worldId.rfind("wrld_", 0) == 0 && !instanceId.empty() &&
                (gContextRoomLocation.empty() || gContextRoomLocation.find(':') == std::string::npos)) {
                gContextRoomLocation = worldId + ":" + instanceId;
            } else if (gContextRoomLocation.empty() && !worldId.empty()) {
                gContextRoomLocation = worldId;
            }
            HMENU menu = CreatePopupMenu();
            if (!menu) return 0;
            const bool hasRoom = gContextRoomLocation.rfind("wrld_", 0) == 0 && gContextRoomLocation.find(':') != std::string::npos;
            const bool hasWorld = worldId.rfind("wrld_", 0) == 0;
            AppendMenuW(menu, MF_STRING | (hasRoom ? MF_ENABLED : MF_GRAYED), IDM_ROOM_OPEN, uiText(L"查看房間資訊").c_str());
            AppendMenuW(menu, MF_STRING | (hasWorld ? MF_ENABLED : MF_GRAYED), IDM_ROOM_WORLD, uiText(L"查看世界資料").c_str());
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(menu, MF_STRING | (hasWorld ? MF_ENABLED : MF_GRAYED), IDM_ROOM_COPY_WORLD_ID, uiText(L"複製世界 ID").c_str());
            AppendMenuW(menu, MF_STRING | (!instanceId.empty() ? MF_ENABLED : MF_GRAYED), IDM_ROOM_COPY_ROOM_ID, uiText(L"複製房間 ID（Instance）").c_str());
            AppendMenuW(menu, MF_STRING | (hasRoom ? MF_ENABLED : MF_GRAYED), IDM_ROOM_COPY, uiText(L"複製完整房間 ID").c_str());
            applyPopupMenuTheme(menu);
                        TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, screen.x, screen.y, 0, hwnd, nullptr);
            DestroyMenu(menu);
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK && gView == ViewKind::Overview) {
            POINT screen{}; GetCursorPos(&screen); POINT clientPoint = screen; ScreenToClient(gList, &clientPoint);
            LVHITTESTINFO hit{}; hit.pt = clientPoint; const int rowIndex = ListView_SubItemHitTest(gList, &hit);
            if (rowIndex < 0 || rowIndex >= static_cast<int>(gRows.size())) return 0;
            ListView_SetItemState(gList, -1, 0, LVIS_SELECTED);
            ListView_SetItemState(gList, rowIndex, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            const Json row = gRows[static_cast<size_t>(rowIndex)];
            HMENU menu = CreatePopupMenu();
            if (!menu) return 0;
            AppendMenuW(menu, MF_STRING, 1, uiText(L"複製此欄位內容").c_str());
            const std::wstring label = jsonText(row, "displayName");
            const bool editable = label == L"顯示名稱" || label == L"稱謂" || label == L"個人簡介" || label == L"狀態訊息" || label == L"社交狀態";
            if (editable && !gCurrentUser.str("id").empty()) AppendMenuW(menu, MF_STRING, 2, uiText(L"在 VRChat 網站修改此欄位…").c_str());
            applyPopupMenuTheme(menu);
    const UINT command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON, screen.x, screen.y, 0, hwnd, nullptr);
            DestroyMenu(menu);
            if (command == 1) copyTextToClipboard(hwnd, jsonText(row, "value"));
            else if (command == 2) {
                const std::wstring url = L"https://vrchat.com/home/user/" + utf8ToWide(gCurrentUser.str("id"));
                ShellExecuteW(hwnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gTree && reinterpret_cast<NMHDR*>(lp)->code == TVN_SELCHANGEDW) {
            auto* n = reinterpret_cast<NMTREEVIEWW*>(lp); LPARAM data = n->itemNew.lParam;
            if (gSuppressTreeSelection) return 0;
            if (data == kCalendarNavigationItemData) {
                const std::string accountId = gCurrentUser.str("id");
                if (accountId.empty()) {
                    MessageBoxW(hwnd, uiText(L"請先登入 VRChat，再使用好友生日行事曆。").c_str(),
                        L"VRC Classic — 行事曆", MB_OK | MB_ICONINFORMATION);
                    gSuppressTreeSelection = true;
                    TreeView_SelectItem(gTree, n->itemOld.hItem ? n->itemOld.hItem : gOverviewTreeItem);
                    gSuppressTreeSelection = false;
                    return 0;
                }
                if (gTcPageActive) { gTcPageActive = false; if (gTcPage) VRCClassicTC_ShowPage(gTcPage, FALSE); }
                if (gBirthdayAccountId != accountId) {
                    loadFriendBirthdaysForAccount(accountId);
                    gBirthdayFriendContacts.clear(); gBirthdayContactsLoaded = false;
                    gBirthdayFriendLoadInFlight.store(false);
                }
                calendarEnsureDate();
                gCalendarPageActive = true;
                if (!gBirthdayContactsLoaded) beginBirthdayFriendLoad();
                if (gCalendarPage) InvalidateRect(gCalendarPage, nullptr, TRUE);
                layout(hwnd);
                return 0;
            }
            if (data == kTcNavigationItemData) {
                const std::string accountId = gCurrentUser.str("id");
                if (accountId.empty()) {
                    MessageBoxW(hwnd, uiText(L"請先登入 VRChat，再使用 TC。TC 身分會依 VRChat 帳戶分開保存。").c_str(),
                        L"VRC Classic — TC", MB_OK | MB_ICONINFORMATION);
                    gSuppressTreeSelection = true;
                    TreeView_SelectItem(gTree, n->itemOld.hItem ? n->itemOld.hItem : gOverviewTreeItem);
                    gSuppressTreeSelection = false;
                    return 0;
                }
                // Destroy and recreate only the TC page when the active VRChat
                // account changes, so the embedded module never reuses another
                // account's encrypted identity.
                if (gTcPage && gTcPageAccountId != accountId) {
                    VRCClassicTC_DestroyPage(gTcPage);
                    gTcPage = nullptr;
                    gTcPageAccountId.clear();
                }
                if (!gTcPage) {
                    const std::string apiUsername = gCurrentUser.str("username");
                    const std::wstring username = apiUsername.empty() ? getText(gUser) : utf8ToWide(apiUsername);
                    gTcPage = VRCClassicTC_CreatePage(hwnd, GetModuleHandleW(nullptr), gFont,
                        utf8ToWide(accountId).c_str(), username.c_str());
                    if (!gTcPage) {
                        // Consent declined, storage unavailable, or TC page
                        // could not initialise: restore the previous selection.
                        gSuppressTreeSelection = true;
                        TreeView_SelectItem(gTree, n->itemOld.hItem ? n->itemOld.hItem : gOverviewTreeItem);
                        gSuppressTreeSelection = false;
                        setStatus(uiText(L"TC 未啟用；VRC Classic 其他功能不受影響。"));
                        return 0;
                    }
                    gTcPageAccountId = accountId;
                    VRCClassicTC_SetTheme(gUiTheme);
                }
                gCalendarPageActive = false;
                if (gCalendarPage) ShowWindow(gCalendarPage, SW_HIDE);
                gTcPageActive = true;
                layout(hwnd);
                return 0;
            }
            const bool wasTcPageActive = gTcPageActive;
            const bool wasCalendarPageActive = gCalendarPageActive;
            if (gCalendarPageActive) { gCalendarPageActive = false; if (gCalendarPage) ShowWindow(gCalendarPage, SW_HIDE); }
            if (gTcPageActive) {
                gTcPageActive = false;
                if (gTcPage) VRCClassicTC_ShowPage(gTcPage, FALSE);
            }
            if (data >= kFavoriteFolderDataBase) {
                const size_t index = static_cast<size_t>(data - kFavoriteFolderDataBase);
                if (index < gFavoriteFolders.size()) selectFavoriteFolder(index);
                return 0;
            }
            if (data >= static_cast<LPARAM>(ViewKind::Overview) && data <= static_cast<LPARAM>(ViewKind::PrintsStickers)) {
                if (gCurrentUser.str("id").empty() && static_cast<ViewKind>(data) != ViewKind::Overview) { MessageBoxW(hwnd, uiText(L"請先登入 VRChat。").c_str(), kAppName, MB_ICONINFORMATION); return 0; }
                setView(static_cast<ViewKind>(data));
            } else if (wasTcPageActive || wasCalendarPageActive) {
                // Category headers have no page command. Leaving an embedded
                // page restores the last ordinary page and its controls.
                setView(gView);
            }
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == LVN_BEGINDRAG) {
            if (gView != ViewKind::Friends || gFriendSortMode != 0) return 0;
            auto* drag = reinterpret_cast<NMLISTVIEW*>(lp);
            if (drag->iItem < 0 || drag->iItem >= static_cast<int>(gRows.size())) return 0;
            finishFriendDrag(false);
            gFriendDragSource = drag->iItem; gFriendDragTarget = drag->iItem;
            gFriendDragSourceId = gRows[drag->iItem].str("id");
            gFriendDragImage = ListView_CreateDragImage(gList, drag->iItem, nullptr);
            if (!gFriendDragImage || gFriendDragSourceId.empty()) { if (gFriendDragImage) ImageList_Destroy(gFriendDragImage); gFriendDragImage = nullptr; return 0; }
            gFriendDragActive = true;
            ImageList_BeginDrag(gFriendDragImage, 0, 0, 0);
            ImageList_DragEnter(gList, drag->ptAction.x, drag->ptAction.y);
            SetCapture(hwnd);
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == LVN_COLUMNCLICK) {
            auto* click = reinterpret_cast<NMLISTVIEW*>(lp);
            if (gView == ViewKind::Activity) {
                // Do not permit user header sorting to override chronological order.
                const int ix = std::min(15, std::max(0, static_cast<int>(gView)));
                gHeaderSortKey[ix] = COL_DATE;
                gHeaderSortAscending[ix] = false;
                saveColumnSort(gView);
                updateSortHeaderIndicator();
                if (ListView_GetItemCount(gList) > 0) ListView_EnsureVisible(gList, 0, FALSE);
                return 0;
            }
            if (click->iSubItem >= 0 && click->iSubItem < static_cast<int>(gColumnDefs.size())) {
                const int ix = std::min(15, std::max(0, static_cast<int>(gView)));
                const int key = gColumnDefs[click->iSubItem].key;
                if (gHeaderSortKey[ix] == key) gHeaderSortAscending[ix] = !gHeaderSortAscending[ix];
                else { gHeaderSortKey[ix] = key; gHeaderSortAscending[ix] = true; }
                saveColumnSort(gView); updateSortHeaderIndicator();
                if (gView == ViewKind::Friends || gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends) {
                    std::vector<Json> rows = gRows; sortJsonRows(rows, gView); gRows.swap(rows); rebuildCurrentRows();
                } else {
                    std::vector<Json> rows = gRows; sortJsonRows(rows, gView); gRows.swap(rows); rebuildCurrentRows();
                }
            }
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == ListView_GetHeader(gList) && reinterpret_cast<NMHDR*>(lp)->code == HDN_ENDDRAG) {
            PostMessageW(hwnd, WM_APP_SAVE_COLUMNS, 0, 0); return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK &&
            (gView == ViewKind::FavoriteWorlds || gView == ViewKind::FavoriteAvatars || gView == ViewKind::UploadedAvatars)) {
            POINT point{}; GetCursorPos(&point); POINT client = point; ScreenToClient(gList, &client);
            LVHITTESTINFO hit{}; hit.pt = client; const int row = ListView_SubItemHitTest(gList, &hit);
            if (row < 0 || row >= static_cast<int>(gRows.size())) return 0;
            ListView_SetItemState(gList, -1, 0, LVIS_SELECTED);
            ListView_SetItemState(gList, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            const Json item = gRows[static_cast<size_t>(row)];
            if (gView == ViewKind::FavoriteWorlds) showFavoriteAssetContextMenu(hwnd, item, false, point);
            else if (gView == ViewKind::FavoriteAvatars) showFavoriteAssetContextMenu(hwnd, item, true, point);
            else showUploadedAvatarContextMenu(hwnd, item, point);
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK && gView == ViewKind::Notifications) {
            POINT point{}; GetCursorPos(&point); POINT client = point; ScreenToClient(gList, &client);
            LVHITTESTINFO hit{}; hit.pt = client; int row = ListView_SubItemHitTest(gList, &hit);
            if (row < 0 || row >= static_cast<int>(gRows.size())) return 0;
            ListView_SetItemState(gList, -1, 0, LVIS_SELECTED);
            ListView_SetItemState(gList, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            const Json item = gRows[row]; gContextNotification = item;
            const bool v2 = item.str("apiVersion") == "2" || item.has("createdAt") || item.has("version");
            const std::string type = lowerAscii(item.str("type"));
            const Json details = notificationDetails(item);
            HMENU popup = CreatePopupMenu();
            AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_DETAILS, uiText(L"查看通知詳細資訊…").c_str());
            const std::string senderId = item.str("senderUserId");
            const std::string noticeWorldId = details.str("worldId");
            if (!senderId.empty()) AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_SENDER_PROFILE, uiText(L"查看傳送人個人資料").c_str());
            if (!noticeWorldId.empty() && noticeWorldId.rfind("wrld_",0)==0) AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_WORLD_DETAILS, uiText(L"查看被邀請世界資料").c_str());
            if (!v2 && (type == "friendrequest" || type == "friend-request")) {
                AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_ACCEPT, uiText(L"接受好友請求").c_str());
                AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_REJECT, uiText(L"拒絕好友請求…").c_str());
            }
            if (!v2 && type == "invite") {
                std::string worldId = details.str("worldId"), instanceId = details.str("instanceId");
                if (instanceId.empty()) {
                    const size_t colon = worldId.find(':');
                    if (colon != std::string::npos) { instanceId = worldId.substr(colon + 1); worldId.resize(colon); }
                }
                if (worldId.empty()) {
                    const std::string location = details.str("location");
                    const size_t colon = location.find(':');
                    if (colon != std::string::npos) { worldId = location.substr(0,colon); instanceId = location.substr(colon+1); }
                }
                if (!worldId.empty() && !instanceId.empty()) AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_JOIN, uiText(L"加入邀請的世界").c_str());
            }
            if (!v2 && (type == "requestinvite" || type == "request-invite") && gCurrentUser.str("location").rfind("wrld_",0)==0)
                AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_SEND_INVITE, uiText(L"向寄件者發送目前世界邀請").c_str());
            const Json* responsesValue = item.get("responses");
            if (!responsesValue) responsesValue = details.get("responses");
            const Json::Array* responses = responsesValue ? responsesValue->array() : nullptr;
            std::vector<std::pair<std::string,std::string>> responseOptions;
            if (v2 && responses && !responses->empty()) {
                AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(popup, MF_STRING | MF_GRAYED, IDM_NOTIFICATION_RESPONSE_BASE - 1, uiText(L"伺服器提供的回應選項：").c_str());
                for (const auto& response : *responses) {
                    const std::string rt = response.str("type");
                    const Json* responseDataValue = response.get("data");
                    const std::string rd = responseDataValue ? serializeJson(*responseDataValue) : "null";
                    std::wstring label = jsonText(response,"text",utf8ToWide(rt));
                    if (responseOptions.size() < 90) {
                        responseOptions.emplace_back(rt,rd);
                        AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_RESPONSE_BASE + static_cast<UINT>(responseOptions.size()-1), const_cast<LPWSTR>(label.c_str()));
                    }
                }
            } else if (!v2 && (type == "invite" || type == "requestinvite" || type == "request-invite")) {
                AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
                HMENU replies = CreatePopupMenu();
                for (int k=0;k<12;++k) {
                    const std::wstring label = uiText(L"回覆選項") + L" " + std::to_wstring(k);
                    AppendMenuW(replies,MF_STRING,IDM_NOTIFICATION_LEGACY_RESPONSE_BASE+k,label.c_str());
                }
                const std::wstring caption = type == "invite" ? uiText(L"回覆世界邀請") : uiText(L"回覆邀請請求");
                AppendMenuW(popup,MF_POPUP,reinterpret_cast<UINT_PTR>(replies),const_cast<LPWSTR>(caption.c_str()));
            }
            AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
            if (item.str("seen") != "true") AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_SEE, uiText(L"標記為已讀").c_str());
            const bool legacyFriendRequest = !v2 && (type == "friendrequest" || type == "friend-request");
            if (v2) {
                if (item.str("canDelete") == "true" || !item.has("canDelete")) AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_HIDE, uiText(L"刪除通知").c_str());
            } else if (!legacyFriendRequest) AppendMenuW(popup, MF_STRING, IDM_NOTIFICATION_HIDE, uiText(L"隱藏通知").c_str());
            applyPopupMenuTheme(popup);
    UINT cmd = TrackPopupMenu(popup, TPM_LEFTALIGN | TPM_RIGHTBUTTON | TPM_RETURNCMD, point.x, point.y, 0, hwnd, nullptr);
            DestroyMenu(popup);
            if (cmd == IDM_NOTIFICATION_DETAILS) showDetail(item, ViewKind::Notifications);
            else if (cmd == IDM_NOTIFICATION_SENDER_PROFILE) { Json synthetic; synthetic.value = Json::Object{{"id", Json{senderId}}}; showDetail(synthetic, ViewKind::Friends); }
            else if (cmd == IDM_NOTIFICATION_WORLD_DETAILS) { Json synthetic; synthetic.value = Json::Object{{"id", Json{noticeWorldId}}}; showDetail(synthetic, ViewKind::Worlds); }
            else if (cmd == IDM_NOTIFICATION_ACCEPT || cmd == IDM_NOTIFICATION_REJECT || cmd == IDM_NOTIFICATION_HIDE || cmd == IDM_NOTIFICATION_SEE ||
                     cmd == IDM_NOTIFICATION_JOIN || cmd == IDM_NOTIFICATION_SEND_INVITE)
                startNotificationAction(static_cast<int>(cmd), item);
            else if (cmd >= IDM_NOTIFICATION_RESPONSE_BASE && cmd < IDM_NOTIFICATION_RESPONSE_BASE + responseOptions.size()) {
                const auto& choice = responseOptions[cmd-IDM_NOTIFICATION_RESPONSE_BASE];
                startNotificationAction(IDM_NOTIFICATION_RESPONSE, item, choice.first, choice.second);
            } else if (cmd >= IDM_NOTIFICATION_LEGACY_RESPONSE_BASE && cmd < IDM_NOTIFICATION_LEGACY_RESPONSE_BASE + 12)
                startNotificationAction(IDM_NOTIFICATION_LEGACY_RESPONSE, item, "", "", static_cast<int>(cmd-IDM_NOTIFICATION_LEGACY_RESPONSE_BASE));
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK && gView == ViewKind::PrintsStickers) {
            POINT point{}; GetCursorPos(&point); POINT client = point; ScreenToClient(gList, &client);
            LVHITTESTINFO hit{}; hit.pt = client;
            const int row = ListView_SubItemHitTest(gList, &hit);
            if (row < 0 || row >= static_cast<int>(gRows.size())) return 0;
            gContextResource = gRows[static_cast<size_t>(row)];
            const std::string imageUrl = resourceImageUrl(gView, gContextResource);
            HMENU menu = CreatePopupMenu();
            if (!menu) return 0;
            AppendMenuW(menu, MF_STRING, IDM_RESOURCE_OPEN_IMAGE, uiText(L"開啟圖片預覽").c_str());
            AppendMenuW(menu, MF_STRING, IDM_RESOURCE_COPY_URL, uiText(L"複製圖片 URL").c_str());
            AppendMenuW(menu, MF_STRING, IDM_RESOURCE_SAVE_IMAGE, uiText(L"另存圖片…").c_str());
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            AppendMenuW(menu, MF_STRING, IDC_RESOURCE_UPLOAD, uiText(L"前往 VRChat 官方上傳頁面…").c_str());
            applyPopupMenuTheme(menu);
    const UINT selected = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0, hwnd, nullptr);
            DestroyMenu(menu);
            if (selected) PostMessageW(hwnd, WM_COMMAND, selected, 0);
            return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_RCLICK) {
            if (gView != ViewKind::Friends && gView != ViewKind::OnlineFriends && gView != ViewKind::WebOnlineFriends &&
                gView != ViewKind::FavoriteFriends && gView != ViewKind::Users && gView != ViewKind::FriendLocations &&
                gView != ViewKind::Activity) return 0;
            POINT point{}; GetCursorPos(&point); POINT client = point; ScreenToClient(gList, &client);
            LVHITTESTINFO hit{}; hit.pt = client;
            int row = ListView_SubItemHitTest(gList, &hit);
            if (row < 0 || row >= static_cast<int>(gRows.size())) return 0;
            if (gView != ViewKind::FriendLocations) {
                ListView_SetItemState(gList, -1, 0, LVIS_SELECTED);
                ListView_SetItemState(gList, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
            }
            gContextUser = gRows[row];
            gContextView = gView == ViewKind::Activity ? ViewKind::Friends : gView;
            const std::string contextUserId = gContextUser.str("id");
            bool knownInFriendCache = false;
            for (const auto& friendRow : gAllFriends) {
                if (!contextUserId.empty() && friendRow.str("id") == contextUserId) { knownInFriendCache = true; break; }
            }
            gContextUserIsFriend = ((gView == ViewKind::Activity) ? knownInFriendCache :
                (gView == ViewKind::Friends || gView == ViewKind::OnlineFriends || gView == ViewKind::WebOnlineFriends ||
                 gView == ViewKind::FavoriteFriends || gView == ViewKind::FriendLocations || knownInFriendCache)) ||
                gContextUser.str("isFriend") == "true" || (gContextUser.get("friendStatus") && gContextUser.get("friendStatus")->str("isFriend") == "true");
            HMENU popup = CreatePopupMenu();
            AppendMenuW(popup, MF_STRING, IDM_USER_PROFILE, uiText(L"查看個人資料").c_str());
            AppendMenuW(popup, MF_STRING, IDM_USER_FAVORITES, uiText(L"收藏／管理收藏夾…").c_str());
            AppendMenuW(popup, MF_STRING, IDM_USER_COPY_ID, uiText(L"複製使用者 ID").c_str());
            AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
            if (gContextUserIsFriend) {
                AppendMenuW(popup, MF_STRING, IDM_USER_REQUEST_INVITE, uiText(L"請求邀請加入對方世界").c_str());
                if (gCurrentUser.str("location").rfind("wrld_", 0) == 0)
                    AppendMenuW(popup, MF_STRING, IDM_USER_SEND_INVITE, uiText(L"邀請對方加入我的世界").c_str());
                AppendMenuW(popup, MF_STRING, IDM_USER_BOOP, uiText(L"Boop").c_str());
                if (gShowUnfriendAction) AppendMenuW(popup, MF_STRING, IDM_USER_UNFRIEND, uiText(L"解除好友…").c_str());
            } else {
                AppendMenuW(popup, MF_STRING, IDM_USER_FRIEND_REQUEST, uiText(L"加入好友").c_str());
                AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(popup, MF_STRING | MF_GRAYED, IDM_USER_REQUEST_INVITE, uiText(L"請求邀請（需好友關係）").c_str());
                if (gCurrentUser.str("location").rfind("wrld_", 0) == 0)
                    AppendMenuW(popup, MF_STRING | MF_GRAYED, IDM_USER_SEND_INVITE, uiText(L"發送世界邀請（需好友關係）").c_str());
                AppendMenuW(popup, MF_STRING | MF_GRAYED, IDM_USER_BOOP, uiText(L"Boop（需好友關係）").c_str());
            }
            if (gShowBlockAction) {
                if (gContextUserIsFriend) AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(popup, MF_STRING, IDM_USER_BLOCK, uiText(L"加入黑名單…").c_str());
            }
            applyPopupMenuTheme(popup);
                        TrackPopupMenu(popup, TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0, hwnd, nullptr);
            DestroyMenu(popup); return 0;
        }
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == gList && reinterpret_cast<NMHDR*>(lp)->code == NM_DBLCLK) {
            int i = ListView_GetNextItem(gList, -1, LVNI_SELECTED);
            if (i >= 0 && i < static_cast<int>(gRows.size())) {
                const Json& row = gRows[i];
                if (gView == ViewKind::Overview && row.str("entityType") == "group") openGroupInfoCard(row.str("id"));
                else if (gView == ViewKind::Overview && row.str("entityType") == "world") {
                    const Json* world = gCurrentUser.get("currentWorld"); if (world) openWorldInfoCard(*world);
                } else if (gView == ViewKind::Overview && row.str("entityType") == "instance") openInstanceInfoCard(row.str("id"));
                else if (gView == ViewKind::Overview && row.str("entityType") == "avatar") showDetail(Json{Json::Object{{"id", jsonString(row.str("id"))}}}, ViewKind::FavoriteAvatars);
                else if (gView == ViewKind::Overview && row.str("entityType") == "user") showDetail(Json{Json::Object{{"id", jsonString(row.str("id"))}}}, ViewKind::Friends);
                else if (gView == ViewKind::PrintsStickers) {
                    gContextResource = row;
                    openPrintStickerPreview(hwnd, row);
                } else showDetail(row, gView == ViewKind::Activity ? ViewKind::Friends : gView);
            }
            return 0;
        }
        break;
    case WM_APP_SAVE_COLUMNS:
        saveCurrentColumnOrder(); return 0;
    case WM_APP_ACTIVITY_WORLD_NAMES_READY:
        if (gView == ViewKind::Activity) renderActivityFeed();
        return 0;
    case WM_APP_TRAY_CALLBACK:
        if (LOWORD(lp) == NIN_BALLOONUSERCLICK || LOWORD(lp) == WM_LBUTTONUP || LOWORD(lp) == NIN_SELECT) {
            ShowWindow(hwnd, SW_RESTORE); SetForegroundWindow(hwnd);
            return 0;
        }
        if (LOWORD(lp) == WM_RBUTTONUP || LOWORD(lp) == WM_CONTEXTMENU) {
            POINT point{}; GetCursorPos(&point);
            HMENU trayMenu = CreatePopupMenu();
            if (trayMenu) {
                AppendMenuW(trayMenu, MF_STRING, IDM_TRAY_RESTORE, uiText(L"開啟 VRC Classic").c_str());
                AppendMenuW(trayMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(trayMenu, MF_STRING, IDM_TRAY_EXIT, uiText(L"結束 VRC Classic").c_str());
                SetForegroundWindow(hwnd);
                applyPopupMenuTheme(trayMenu);
    const UINT selected = TrackPopupMenu(trayMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON,
                    point.x, point.y, 0, hwnd, nullptr);
                if (selected) PostMessageW(hwnd, WM_COMMAND, selected, 0);
                DestroyMenu(trayMenu);
                PostMessageW(hwnd, WM_NULL, 0, 0);
            }
            return 0;
        }
        break;
    case WM_TIMER:
        if (wp == IDT_BIRTHDAY_CHECK) { checkFriendBirthdayReminders(); return 0; }
        if (wp == IDT_THEME_DISCOVERY) {
            if (VrcClassicIsCustomTheme(gUiTheme)) applyAllSecondaryWindowsTheme(true);
            return 0;
        }
        if (wp == IDT_AUTO_REFRESH) {
            if (gSignalIndicator) InvalidateRect(gSignalIndicator, nullptr, FALSE);
            refreshVisibleViewInBackground();
            refreshOneCachedPageInBackground();
            return 0;
        }
        if (wp == IDT_NOTIFICATION_POPUP) {
            if (gNotificationPopupQueue.empty()) KillTimer(hwnd, IDT_NOTIFICATION_POPUP);
            else { NotificationPopup popup = gNotificationPopupQueue.front(); gNotificationPopupQueue.pop_front(); showNativeNotification(popup); }
            return 0;
        }
        if (wp == IDT_TRANSFER_FLOW) {
            const DWORD now = GetTickCount();
            const DWORD elapsed = now - gTransferPhaseTick;
            if (gTransferPhase == TransferPhase::Preparing && elapsed >= 220) {
                gTransferPhase = TransferPhase::Sending; gTransferPhaseTick = now;
            } else if (gTransferPhase == TransferPhase::Sending && elapsed >= 420) {
                gTransferPhase = TransferPhase::Waiting; gTransferPhaseTick = now;
            } else if (gTransferPhase == TransferPhase::Waiting && gTransferResultReady && elapsed >= 650) {
                // Invite/requestInvite are fire-and-forget API operations: show
                // the local result phase directly, never a server-to-PC packet.
                gTransferPhase = gTransferOneWayRequest ? TransferPhase::Applying : TransferPhase::Receiving;
                gTransferPhaseTick = now;
            } else if (gTransferPhase == TransferPhase::Receiving && elapsed >= 520) {
                gTransferPhase = TransferPhase::Applying; gTransferPhaseTick = now;
            } else if (gTransferPhase == TransferPhase::Applying && elapsed >= (gTransferLongLocalWait ? 2900u : 220u)) {
                KillTimer(hwnd, IDT_TRANSFER_FLOW);
                gTransferPhase = TransferPhase::Idle;
                gTransferOneWayRequest = false;
                setTransferPanelVisible(false);
                UiResult* ready = gPendingUiResult; gPendingUiResult = nullptr; gTransferResultReady = false;
                if (ready) PostMessageW(hwnd, WM_APP_RESULT_APPLY, 0, reinterpret_cast<LPARAM>(ready));
            }
            if (gTransferPanel) InvalidateRect(gTransferPanel, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_APP_OVERVIEW_BANNER_READY: {
        std::unique_ptr<OverviewBannerReady> ready(reinterpret_cast<OverviewBannerReady*>(lp));
        if (!ready) return 0;
        if (ready->url != gOverviewBannerUrl) return 0;
        gOverviewBannerPending = false;
        gOverviewBannerError = ready->error;
        gOverviewBannerBitmap = decodeProfileImage(ready->bytes);
        if (!gOverviewBannerBitmap && gOverviewBannerError.empty()) gOverviewBannerError = L"圖片格式不受支援";
        if (gView == ViewKind::Overview && gMain && IsWindow(gMain)) layout(gMain);
        if (gOverviewBannerControl) InvalidateRect(gOverviewBannerControl, nullptr, FALSE);
        if (gMain && IsWindow(gMain)) layout(gMain);
        return 0;
    }
    case WM_APP_PROFILE_IMAGE_READY: {
        std::unique_ptr<ProfileImageReady> ready(reinterpret_cast<ProfileImageReady*>(lp));
        if (!ready) return 0;
        std::shared_ptr<ProfileWindowState> state = ready->target.lock();
        if (!state) return 0;
        std::unique_ptr<Gdiplus::Bitmap> bitmap = decodeProfileImage(ready->bytes);
        std::wstring status = ready->error;
        if (!bitmap && status.empty()) status = L"圖片格式不受 Windows 圖片解碼器支援";
        switch (ready->kind) {
        case ProfileImageKind::ProfilePicture:
            state->profilePicture = std::move(bitmap);
            state->profileStatus = state->profilePicture ? L"" : status;
            break;
        case ProfileImageKind::Banner:
            state->banner = std::move(bitmap);
            state->bannerStatus = state->banner ? L"" : status;
            break;
        case ProfileImageKind::CurrentAvatar:
            state->currentAvatar = std::move(bitmap);
            state->currentAvatarStatus = state->currentAvatar ? L"" : status;
            break;
        case ProfileImageKind::WorldThumbnail:
            state->worldImagePending = false;
            state->worldThumbnail = std::move(bitmap);
            state->worldImageFailed = !state->worldThumbnail;
            state->worldThumbnailStatus = state->worldThumbnail ? L"" : status;
            break;
        case ProfileImageKind::GroupThumbnail:
            if (!ready->entityId.empty()) {
                state->groupImagePending.erase(ready->entityId);
                if (bitmap) state->groupThumbnails[ready->entityId] = std::move(bitmap);
                else state->groupImageFailed.insert(ready->entityId);
            }
            break;
        }
        if (state->openPreviewWhenLoaded && ready->kind == ProfileImageKind::Banner) {
            state->openPreviewWhenLoaded = false;
            if (state->banner) openProfileImagePreview(state, ProfileImageKind::Banner);
            else MessageBoxW(gMain, (uiText(L"無法載入圖片預覽：") + state->bannerStatus).c_str(), uiText(L"圖片預覽").c_str(), MB_OK | MB_ICONWARNING);
            gPendingResourcePreviews.erase(std::remove_if(gPendingResourcePreviews.begin(), gPendingResourcePreviews.end(),
                [&](const std::shared_ptr<ProfileWindowState>& pending) { return pending.get() == state.get(); }), gPendingResourcePreviews.end());
        }
        if (state->window && IsWindow(state->window)) {
            if (ready->kind == ProfileImageKind::GroupThumbnail) {
                if (state->layoutDirty) {
                    HDC dc = GetDC(state->window);
                    RECT client{}; GetClientRect(state->window, &client);
                    rebuildProfileFieldHeights(dc, *state, client.right);
                    ReleaseDC(state->window, dc);
                    updateProfileScrollBar(state->window, *state, client.bottom);
                }
                int y = kProfileContentTop - state->scrollY;
                RECT client{}; GetClientRect(state->window, &client);
                for (size_t i = 0; i < state->fields.size(); ++i) {
                    const int height = i < state->fieldHeights.size() ? state->fieldHeights[i] : 24;
                    if (state->fields[i].linkType == 3 && state->fields[i].linkId == ready->entityId) {
                        RECT row{0, y, client.right, y + height};
                        if (row.bottom > kProfileContentTop && row.top < client.bottom) {
                            state->pendingImageRedrawRects.push_back(row);
                            SetTimer(state->window, IDT_PROFILE_IMAGE_BATCH, 120, nullptr);
                        }
                        break;
                    }
                    y += height;
                }
            } else InvalidateRect(state->window, nullptr, FALSE);
        }
        return 0;
    }
    case WM_APP_FRIEND_BANNER_READY: {
        std::unique_ptr<FriendBannerReady> ready(reinterpret_cast<FriendBannerReady*>(lp));
        if (!ready) return 0;
        {
            std::lock_guard<std::mutex> guard(gFriendBannerQueueMutex);
            gFriendBannerPending.erase(ready->userId);
            if (ready->requestSucceeded) gFriendBannerUrlCache[ready->userId] = ready->url;
        }
        if (friendPreviewEnabled(gView) && !ready->url.empty() && gList && IsWindow(gList)) {
            for (size_t i = 0; i < gRows.size(); ++i) {
                if (gRows[i].str("id") != ready->userId) continue;
                beginResourceImageDownload(ready->url, false);
                auto found = gResourceImageIndices.find(ready->url);
                if (found != gResourceImageIndices.end()) {
                    LVITEMW item{}; item.mask = LVIF_IMAGE; item.iItem = static_cast<int>(i); item.iImage = found->second;
                    for (size_t column = 0; column < gColumnDefs.size(); ++column)
                        if (gColumnDefs[column].key == COL_NAME) { item.iSubItem = static_cast<int>(column); break; }
                    ListView_SetItem(gList, &item);
                }
                break;
            }
        }
        return 0;
    }
    case WM_APP_RESOURCE_IMAGE_READY: {
        std::unique_ptr<ResourceImageReady> ready(reinterpret_cast<ResourceImageReady*>(lp));
        if (!ready) return 0;
        { std::lock_guard<std::mutex> guard(gResourceImageQueueMutex); gResourceImagePending.erase(ready->url); }
        if (ready->bytes.empty()) return 0;
        auto found = gResourceImageIndices.find(ready->url);
        if (found == gResourceImageIndices.end()) {
            ensureResourceImageList();
            auto decoded = decodeProfileImage(ready->bytes);
            if (!decoded || !gResourceImageList) return 0;
            HBITMAP bitmap = nullptr;
            Gdiplus::Bitmap thumb(48, 36, PixelFormat32bppARGB);
            if (thumb.GetLastStatus() != Gdiplus::Ok) return 0;
            Gdiplus::Graphics graphics(&thumb);
            graphics.Clear(Gdiplus::Color(255, 238, 240, 242));
            graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            const double sw = static_cast<double>(decoded->GetWidth());
            const double sh = static_cast<double>(decoded->GetHeight());
            const bool square = ready->square;
            const double maxW = square ? 30.0 : 44.0;
            const double maxH = square ? 30.0 : 30.0;
            const double scale = (std::min)(maxW / (sw > 0 ? sw : 1.0), maxH / (sh > 0 ? sh : 1.0));
            const int drawW = (std::max)(1, static_cast<int>(sw * scale));
            const int drawH = (std::max)(1, static_cast<int>(sh * scale));
            const int x = (48 - drawW) / 2, y = (36 - drawH) / 2;
            graphics.DrawImage(decoded.get(), x, y, drawW, drawH);
            if (thumb.GetHBITMAP(Gdiplus::Color(255, 238, 240, 242), &bitmap) == Gdiplus::Ok && bitmap) {
                const int index = ImageList_Add(gResourceImageList, bitmap, nullptr);
                DeleteObject(bitmap);
                if (index >= 0) gResourceImageIndices[ready->url] = index;
            }
            found = gResourceImageIndices.find(ready->url);
        }
        if (found != gResourceImageIndices.end() && gView != ViewKind::Overview) {
            bool changed = false;
            for (size_t i = 0; i < gRows.size(); ++i) {
                const std::string rowUrl = friendPreviewEnabled(gView) ? friendImageUrl(gView, gRows[i]) : resourceImageUrl(gView, gRows[i]);
                if (rowUrl != ready->url) continue;
                LVITEMW item{}; item.mask = LVIF_IMAGE; item.iItem = static_cast<int>(i); item.iImage = found->second;
                if (friendPreviewEnabled(gView)) {
                    for (size_t column = 0; column < gColumnDefs.size(); ++column)
                        if (gColumnDefs[column].key == COL_NAME) { item.iSubItem = static_cast<int>(column); break; }
                }
                ListView_SetItem(gList, &item); changed = true;
            }
            if (changed && gList) RedrawWindow(gList, nullptr, nullptr, RDW_INVALIDATE | RDW_NOERASE);
        }
        return 0;
    }
    case WM_APP_ROOM_IMAGE_READY: {
        std::unique_ptr<FriendRoomImageReady> ready(reinterpret_cast<FriendRoomImageReady*>(lp));
        if (!ready) return 0;
        {
            std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex);
            gFriendLocationImagePending.erase(ready->location);
            if (ready->bytes.empty()) gFriendLocationImageFailed.insert(ready->location);
        }
        if (!ready->bytes.empty() && gFriendLocationGroupImages) {
            auto decoded = decodeProfileImage(ready->bytes);
            auto found = gFriendLocationImageIndices.find(ready->location);
            if (decoded && found != gFriendLocationImageIndices.end()) {
                HBITMAP bitmap = makeRoomHeaderBitmap(*decoded);
                if (bitmap) {
                    ImageList_Replace(gFriendLocationGroupImages, found->second, bitmap, nullptr);
                    DeleteObject(bitmap);
                    {
                        std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex);
                        gFriendLocationImageLoaded.insert(ready->location);
                    }
                    if (gView == ViewKind::FriendLocations && gList && IsWindow(gList)) {
                        for (const auto& header : gFriendLocationHeaders) if (header.location == ready->location) {
                            RECT headerRect{};
                            if (ListView_GetGroupRect(gList, header.groupId, LVGGR_HEADER, &headerRect)) InvalidateRect(gList, &headerRect, FALSE);
                            break;
                        }
                    }
                } else { std::lock_guard<std::mutex> guard(gFriendRoomImageQueueMutex); gFriendLocationImageFailed.insert(ready->location); }
            }
        }
        return 0;
    }
    case WM_APP_TC_BIO_UPDATED: {
        std::unique_ptr<TcBioUpdatedNotice> notice(reinterpret_cast<TcBioUpdatedNotice*>(lp));
        if (!notice || notice->accountId != gCurrentUser.str("id")) return 0;
        if (auto* object = std::get_if<Json::Object>(&gCurrentUser.value)) {
            (*object)["bio"] = jsonString(notice->bioUtf8);
            auto full = object->find("fullUser");
            if (full != object->end()) {
                if (auto* fullObject = std::get_if<Json::Object>(&full->second.value))
                    (*fullObject)["bio"] = jsonString(notice->bioUtf8);
            }
            auto profile = object->find("profile");
            if (profile != object->end()) {
                if (auto* profileObject = std::get_if<Json::Object>(&profile->second.value))
                    (*profileObject)["bio"] = jsonString(notice->bioUtf8);
            }
        }
        if (gView == ViewKind::Overview) renderOverview(gCurrentUser);
        return 0;
    }
    case WM_APP_RESULT: {
        if (gPendingUiResult) delete gPendingUiResult;
        gPendingUiResult = reinterpret_cast<UiResult*>(lp);
        gTransferResultReady = true;
        return 0;
    }
    case WM_APP_BACKGROUND_RESULT: {
        std::unique_ptr<UiResult> r(reinterpret_cast<UiResult*>(lp));
        if (!r->newNotifications.empty()) {
            const std::string accountId = gCurrentUser.str("id");
            const std::string notificationPrefix = accountId + "|" + std::to_string(static_cast<int>(ViewKind::Notifications)) + "|";
            // Background notifications can finish after an account switch; do not
            // attribute their Boop events to the newly selected account.
            if (!accountId.empty() && r->cacheKey.rfind(notificationPrefix, 0) == 0)
                recordIncomingBoops(r->newNotifications);
            queueNotificationPopups(r->newNotifications);
        }
        if (r->kind == ResultKind::Rows && _wtoi(r->message.c_str()) == static_cast<int>(ViewKind::FriendLocations)) {
            const std::string accountId = gCurrentUser.str("id");
            const std::string keyPrefix = accountId + "|" + std::to_string(static_cast<int>(ViewKind::FriendLocations)) + "|";
            const Json* sampleSelf = r->json.get("self");
            const Json* sampleFriends = r->json.get("friends");
            const Json* allFriends = r->json.get("allFriends");
            const Json::Array* sampleRows = sampleFriends ? sampleFriends->array() : nullptr;
            const Json::Array* activityRows = allFriends ? allFriends->array() : sampleRows;
            if (!accountId.empty() && r->cacheKey.rfind(keyPrefix, 0) == 0 && sampleSelf && sampleRows) {
                std::vector<Json> snapshot(sampleRows->begin(), sampleRows->end());
                updateFriendAffinitySnapshot(*sampleSelf, snapshot);
                decayAllFriendAffinityRecords(static_cast<long long>(std::time(nullptr)));
                if (activityRows) recordFriendActivitySnapshot(accountId, *activityRows);
            }
        }
        if (r->kind == ResultKind::Error) {
            if (r->cacheKey == gCurrentCacheKey) setStatus(L"背景更新暫時失敗，仍保留快取資料：" + r->message);
            return 0;
        }
        if (r->cacheKey == gCurrentCacheKey) {
            if (r->kind == ResultKind::Rows) {
                int viewValue = _wtoi(r->message.c_str());
                if (static_cast<ViewKind>(viewValue) == gView) {
                    applyCachedViewResult(*r, true);
                    setStatus(L"背景更新完成。" );
                }
            } else if (r->kind == ResultKind::FavoriteGroups) {
                const ViewKind viewValue = static_cast<ViewKind>(_wtoi(r->message.c_str()));
                if (viewValue == gView && gCurrentFavoriteGroupName.empty()) handleFavoriteGroups(viewValue, r->json, true);
            } else if (r->kind == ResultKind::Overview && gView == ViewKind::Overview) {
                SmoothListUpdate smooth(true);
                gCurrentUser = r->json; renderOverview(gCurrentUser);
            }
        }
        return 0;
    }
    case WM_APP_BIRTHDAY_FRIENDS_READY: {
        std::unique_ptr<BirthdayFriendLoadResult> result(reinterpret_cast<BirthdayFriendLoadResult*>(lp));
        gBirthdayFriendLoadInFlight.store(false);
        if (!result) return 0;
        if (result->accountId == gCurrentUser.str("id") && result->accountId == gBirthdayAccountId) {
            gBirthdayFriendContacts = std::move(result->contacts);
            gBirthdayContactsLoaded = result->error.empty();
            gCalendarFriendLoadStatus = result->error.empty()
                ? (L"已載入 " + std::to_wstring(gBirthdayFriendContacts.size()) + L" 位 VRChat 好友。")
                : result->error;
            if (gCalendarPage) InvalidateRect(gCalendarPage, nullptr, TRUE);
        } else if (gCalendarPageActive && !gCurrentUser.str("id").empty()) {
            beginBirthdayFriendLoad();
        }
        return 0;
    }
    case WM_APP_RESULT_APPLY: {
        std::unique_ptr<UiResult> r(reinterpret_cast<UiResult*>(lp));
        gBusy.store(false);
        EnableWindow(gLogin, TRUE); EnableWindow(gUser, TRUE); EnableWindow(gPass, TRUE); EnableWindow(gRememberAccount, TRUE); EnableWindow(gRememberPassword, TRUE);
        EnableWindow(gSearch, TRUE); EnableWindow(gSearchButton, TRUE); EnableWindow(gRefresh, TRUE);
        EnableWindow(gTree, TRUE); EnableWindow(gList, TRUE);
        EnableWindow(gSort, TRUE); EnableWindow(gMoveUp, gView == ViewKind::Friends && gFriendSortMode == 0);
        EnableWindow(gMoveDown, gView == ViewKind::Friends && gFriendSortMode == 0);
        EnableWindow(gPageSizeCombo, isPagedView(gView));
        EnableWindow(gPagePrevious, isPagedView(gView) && gCurrentPage > 0);
        EnableWindow(gPageNext, isPagedView(gView) && (gPageTotalPages > 0 ? gCurrentPage + 1 < gPageTotalPages : gPageHasNext));
        EnableWindow(gPageJumpEdit, isPagedView(gView)); EnableWindow(gPageJumpButton, isPagedView(gView));
        updatePagingControls();
        if (r->kind == ResultKind::Error) {
            if (!gAwaitingTwoFactor) {
                wipeSecret(gPendingLoginPassword);
                gPendingLoginUser.clear();
            }
            setStatus(L"錯誤：" + r->message);
            if (gAwaitingTwoFactor) {
                EnableWindow(gOtpCode, TRUE); EnableWindow(gOtpVerify, TRUE); EnableWindow(gOtpCancel, TRUE);
                SetFocus(gOtpCode); SendMessageW(gOtpCode, EM_SETSEL, 0, -1);
            }
            MessageBoxW(hwnd, r->message.c_str(), uiText(L"VRChat API 錯誤").c_str(), MB_OK | MB_ICONERROR);
        }
        else if (r->kind == ResultKind::NeedTwoFactor) {
            setTwoFactorUi(true, r->emailOtp);
        }
        else if (r->kind == ResultKind::SessionExpired) {
            gApi.clearCookies();
            setStatus(L"保存的 VRChat 工作階段已失效，請重新登入並完成必要的 2FA。" +
                (r->message.empty() ? L"" : L"（" + r->message + L"）"));
        }
        else if (r->kind == ResultKind::Login) {
            gAwaitingTwoFactor = false; gEmailOtp = false;
            const std::string nextAccountId = r->json.str("id");
            if (gTcPage && !gTcPageAccountId.empty() && gTcPageAccountId != nextAccountId) {
                VRCClassicTC_DestroyPage(gTcPage); gTcPage = nullptr; gTcPageActive = false; gTcPageAccountId.clear();
            }
            gCurrentUser = r->json;
            loadFriendBirthdaysForAccount(nextAccountId);
            gBirthdayFriendContacts.clear(); gBirthdayContactsLoaded = false;
            gBirthdayFriendLoadInFlight.store(false);
            checkFriendBirthdayReminders();
            invalidateAccountMemoryCache();
            gNextAutoRefreshAt = 0; gNextOnlineFriendRefreshAt = 0; gNextFavoriteGroupsRefreshAt = 0; gNextNotificationRefreshAt = 0;
            invalidateFriendFeedCounts(gCurrentUser.str("id"));
            clearFavoriteFolders(); gCurrentFavoriteGroupName.clear(); gCurrentFavoriteGroupDisplayName.clear(); gCurrentFavoriteGroupCount = -1;
            const bool remembered = r->restoredSession
                ? writeStoredSessionCookie(getText(gUser), gApi.cookieString())
                : rememberSuccessfulLogin();
            loadCacheCatalog(gCurrentUser.str("id"));
            seedDefaultCacheTasks(gCurrentUser.str("id"));
            gNextCacheSweepAt = 0;
            UiResult overviewCache{ResultKind::Overview}; overviewCache.json = gCurrentUser;
            overviewCache.cacheKey = makeViewCacheKey(ViewKind::Overview, "", 0, 50, "");
            saveCachedResult(gCurrentUser.str("id"), overviewCache);
            updateLoggedInUi();
            SetWindowTextW(gPass, L"");
            setStatus(r->restoredSession
                ? L"已恢復保存的 VRChat 工作階段。歡迎，" + jsonText(gCurrentUser, "displayName") + L"。"
                : (remembered
                    ? L"登入成功。歡迎，" + jsonText(gCurrentUser, "displayName") + L"。"
                    : L"登入成功，但 Windows 認證管理員未能保存密碼或登入工作階段；下次啟動可能需要重新驗證。"));
            gView = ViewKind::Overview; loadFriendSettings(); renderOverview(gCurrentUser);
        }
        else if (r->kind == ResultKind::Overview) {
            gCurrentUser = r->json;
            renderOverview(gCurrentUser);
        }
        else if (r->kind == ResultKind::Rows) {
            int v = _wtoi(r->message.c_str()); renderArray(r->json, static_cast<ViewKind>(v), r->hasNextPage, r->pageIndex, r->pageSize, r->totalPages, r->totalRecords);
        }
        else if (r->kind == ResultKind::FavoriteGroups) {
            const int v = _wtoi(r->message.c_str());
            handleFavoriteGroups(static_cast<ViewKind>(v), r->json);
        }
        else if (r->kind == ResultKind::NotificationAction) {
            setStatus(r->message);
            if (r->closeWindowOnSuccess && IsWindow(r->closeWindowOnSuccess)) DestroyWindow(r->closeWindowOnSuccess);
            if (gView == ViewKind::Notifications) { gNextNotificationRefreshAt = 0; loadView(); }
        }
        else if (r->kind == ResultKind::UserAction) {
            if (r->actionCode == IDM_USER_BOOP && !r->actionTargetId.empty()) addFriendAffinity(r->actionTargetId, 0.001, 0.01);
            setStatus(r->message);
            MessageBoxW(hwnd, r->message.c_str(), kAppName, MB_OK | MB_ICONINFORMATION);
            const bool membershipChanged = r->actionCode == IDM_USER_FRIEND_REQUEST ||
                r->actionCode == IDM_USER_UNFRIEND || r->actionCode == IDM_USER_BLOCK;
            if (membershipChanged) {
                // Only mutations that alter list membership trigger a reload. Boop/invite
                // actions keep the current ListView rows, selection and scroll position.
                invalidateFriendFeedCounts(gCurrentUser.str("id"));
                gNextOnlineFriendRefreshAt = 0; gNextAutoRefreshAt = 0;
                if (!gCurrentUser.str("id").empty()) {
                    const std::wstring search = (gView == ViewKind::Users || gView == ViewKind::Worlds) ? getText(gSearch) : L"";
                    loadView(search);
                }
            }
        }
        else if (r->kind == ResultKind::Detail) {
            const Json& j = r->json;
            std::wstring info;
            if (r->message == L"USER") {
                openUserProfileWindow(j);
            } else if (r->message == L"WORLD") {
                openWorldInfoCard(j);
            } else {
                if (r->message == L"AVATAR") {
                    info = uiText(L"Avatar：") + jsonText(j,"name") + L"\n" + uiText(L"作者：") + jsonText(j,"authorName") + L"\nID：" + utf8ToWide(j.str("id")) + L"\n" + uiText(L"狀態：") + uiText(jsonText(j,"releaseStatus")) + L"\n" + uiText(L"縮圖：") + utf8ToWide(j.str("thumbnailImageUrl")) + L"\n\n" + jsonText(j,"description");
                } else {
                    info = uiText(L"世界：") + jsonText(j,"name") + L"\n" + uiText(L"作者：") + jsonText(j,"authorName") + L"\nID：" + utf8ToWide(j.str("id")) + L"\n" + uiText(L"容量：") + utf8ToWide(j.str("capacity")) + L"\n" + uiText(L"縮圖：") + utf8ToWide(j.str("thumbnailImageUrl")) + L"\n\n" + jsonText(j,"description");
                }
                MessageBoxW(hwnd, info.c_str(), r->message == L"AVATAR" ? uiText(L"Avatar 詳細資訊").c_str() : uiText(L"世界詳細資訊").c_str(), MB_OK | MB_ICONINFORMATION);
            }
        }
        return 0;
    }
    case WM_DESTROY:
        uninstallThemeCbtHook();
        if (gTcPage) { VRCClassicTC_DestroyPage(gTcPage); gTcPage = nullptr; gTcPageActive = false; gTcPageAccountId.clear(); }
        KillTimer(hwnd, IDT_TRANSFER_FLOW);
        KillTimer(hwnd, IDT_AUTO_REFRESH);
        KillTimer(hwnd, IDT_THEME_DISCOVERY);
        KillTimer(hwnd, IDT_BIRTHDAY_CHECK);
        KillTimer(hwnd, IDT_NOTIFICATION_POPUP);
        if (gFriendLocationGroupImages) { ImageList_Destroy(gFriendLocationGroupImages); gFriendLocationGroupImages = nullptr; }
        if (gResourceImageList) { ImageList_Destroy(gResourceImageList); gResourceImageList = nullptr; }
        if (gCompactListImageList) { ImageList_Destroy(gCompactListImageList); gCompactListImageList = nullptr; }
        if (gTrayIconAdded) { NOTIFYICONDATAW nid{}; nid.cbSize = sizeof(nid); nid.hWnd = hwnd; nid.uID = 1; Shell_NotifyIconW(NIM_DELETE, &nid); gTrayIconAdded = false; }
        if (gTransferPanel) KillTimer(gTransferPanel, 1);
        if (gPendingUiResult) { delete gPendingUiResult; gPendingUiResult = nullptr; }
        wipeSecret(gPendingLoginPassword); gBusy.store(false);
        if (gComputerIcon) DestroyIcon(gComputerIcon);
        if (gServerIcon) DestroyIcon(gServerIcon);
        if (gBirthdayCakeIcon) { DestroyIcon(gBirthdayCakeIcon); gBirthdayCakeIcon = nullptr; }
        if (gFont) DeleteObject(gFont);
        if (gThemeWindowBrush) { DeleteObject(gThemeWindowBrush); gThemeWindowBrush = nullptr; }
        if (gThemeSurfaceBrush) { DeleteObject(gThemeSurfaceBrush); gThemeSurfaceBrush = nullptr; }
        if (gThemeMenuBrush) { DeleteObject(gThemeMenuBrush); gThemeMenuBrush = nullptr; }
        gValentineHeaderBitmap.reset();
        if (gValentineHeaderStream) { gValentineHeaderStream->Release(); gValentineHeaderStream = nullptr; }
        gValentineWatermarkBitmap.reset();
        gValentineButtonBitmap.reset(); gValentineMenuBitmap.reset();
        gValentineTransferComputerBitmap.reset(); gValentineTransferServerBitmap.reset();
        if (gValentineWatermarkStream) { gValentineWatermarkStream->Release(); gValentineWatermarkStream = nullptr; }
        if (gValentineButtonStream) { gValentineButtonStream->Release(); gValentineButtonStream = nullptr; }
        if (gValentineMenuStream) { gValentineMenuStream->Release(); gValentineMenuStream = nullptr; }
        if (gValentineTransferComputerStream) { gValentineTransferComputerStream->Release(); gValentineTransferComputerStream = nullptr; }
        if (gValentineTransferServerStream) { gValentineTransferServerStream->Release(); gValentineTransferServerStream = nullptr; }
        for (size_t i = 0; i < kImportedSkinCount; ++i) {
            gImportedSkinArtwork[i].reset();
            gImportedSkinButtons[i].reset();
            gImportedSkinChromeHeader[i].reset();
            gImportedSkinChromeMenu[i].reset();
            if (gImportedSkinArtworkStreams[i]) { gImportedSkinArtworkStreams[i]->Release(); gImportedSkinArtworkStreams[i] = nullptr; }
            if (gImportedSkinButtonStreams[i]) { gImportedSkinButtonStreams[i]->Release(); gImportedSkinButtonStreams[i] = nullptr; }
            if (gImportedSkinChromeHeaderStreams[i]) { gImportedSkinChromeHeaderStreams[i]->Release(); gImportedSkinChromeHeaderStreams[i] = nullptr; }
            if (gImportedSkinChromeMenuStreams[i]) { gImportedSkinChromeMenuStreams[i]->Release(); gImportedSkinChromeMenuStreams[i] = nullptr; }
        }
        if (gMainMenu) { SetMenu(hwnd, nullptr); DestroyMenu(gMainMenu); gMainMenu = nullptr; }
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace

extern "C" void VRCClassicApplyThemeToControls(HWND root, int themeId) {
    applyThemeToControlsInternal(root, themeId);
}

extern "C" void VRCClassicPaintThemeBackground(HDC dc, const RECT* rc, int themeId) {
    if (!dc || !rc) return;
    const int previous = gUiTheme;
    gUiTheme = VrcClassicIsThemeIdValid(themeId) ? themeId : VRC_THEME_CLASSIC;
    paintValentineClientBackground(dc, *rc);
    gUiTheme = previous;
}

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show) {
    Gdiplus::GdiplusStartupInput gdiplusInput;
    ULONG_PTR gdiplusToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr) != Gdiplus::Ok) return 3;
    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES | ICC_TAB_CLASSES};
    InitCommonControlsEx(&icc);
    WNDCLASSEXW wc{sizeof(wc)}; wc.lpfnWndProc = WndProc; wc.hInstance = instance; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    const std::wstring appearanceIni = appearanceSettingsIniPath();
    gAppIconStyle = GetPrivateProfileIntW(L"Appearance", L"AppIcon", 1, appearanceIni.c_str()) == 0 ? 0 : 1;
    gAppIconValentineLarge = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP_VALENTINE),
        IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR));
    gAppIconValentineSmall = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP_VALENTINE),
        IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    gAppIconLegacyLarge = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP_LEGACY_0556),
        IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR));
    gAppIconLegacySmall = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP_LEGACY_0556),
        IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
    gAppIconLarge = gAppIconStyle ? gAppIconValentineLarge : gAppIconLegacyLarge;
    gAppIconSmall = gAppIconStyle ? gAppIconValentineSmall : gAppIconLegacySmall;
    if (!gAppIconLarge) gAppIconLarge = gAppIconValentineLarge ? gAppIconValentineLarge : LoadIconW(nullptr, IDI_APPLICATION);
    if (!gAppIconSmall) gAppIconSmall = gAppIconLarge;
    wc.hIcon = gAppIconLarge;
    wc.hIconSm = gAppIconSmall;
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"VRCClassicMainWindow"; wc.style = 0;
    if (!RegisterClassExW(&wc)) return 1;
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"VRC Classic", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1040, 680, nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 2;
    ShowWindow(hwnd, show); UpdateWindow(hwnd);
    MSG msg; while (GetMessageW(&msg, nullptr, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    const int exitCode = static_cast<int>(msg.wParam);
    HICON ownedIcons[] = {gAppIconValentineLarge, gAppIconValentineSmall,
        gAppIconLegacyLarge, gAppIconLegacySmall};
    for (size_t i = 0; i < std::size(ownedIcons); ++i) {
        HICON icon = ownedIcons[i];
        if (!icon) continue;
        bool duplicate = false;
        for (size_t j = 0; j < i; ++j) if (ownedIcons[j] == icon) { duplicate = true; break; }
        if (!duplicate) DestroyIcon(icon);
    }
    gAppIconSmall = gAppIconLarge = nullptr;
    gAppIconValentineLarge = gAppIconValentineSmall = nullptr;
    gAppIconLegacyLarge = gAppIconLegacySmall = nullptr;
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return exitCode;
}
