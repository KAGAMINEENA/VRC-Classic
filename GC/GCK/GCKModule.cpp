#define WIN32_LEAN_AND_MEAN
#include "GCKModule.h"
#include "GCKBridgeProtocol.h"
#include "GCKLayout.h"
#include "../GCModule.h"

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#ifdef GC_GCK_WEBVIEW2
#include <wrl.h>
#include <WebView2.h>
#endif

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <iterator>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <sstream>
#include <vector>

namespace {
#ifdef GC_GCK_WEBVIEW2
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;
#endif

constexpr wchar_t kGckWindowClass[] = L"VRCClassicGCKOfficialWebApp";
constexpr wchar_t kKookOfficialWebUrl[] = L"https://www.kookapp.cn/app/login";
constexpr wchar_t kWebView2OfficialDownloadUrl[] =
    L"https://developer.microsoft.com/microsoft-edge/webview2/#download-section";
constexpr UINT kGckToolbarHeight = 42;
constexpr UINT_PTR kGckBridgeReadinessTimer = 0x4B4F;
constexpr wchar_t kGckNativePanelClass[] = L"VRCClassicGCKNativeProjection";

enum : int {
    IDC_GCK_BACK = 5101,
    IDC_GCK_FORWARD = 5102,
    IDC_GCK_RELOAD = 5103,
    IDC_GCK_STATUS = 5104,
    IDC_GCK_GET_WEBVIEW2 = 5105,
    IDC_GCK_RETRY_WEBVIEW2 = 5106,
    IDC_GCK_PRESENTATION_MODE = 5107,
    IDC_GCK_NAV_LIST = 5110,
    IDC_GCK_NAV_OPEN = 5111,
    IDC_GCK_MESSAGES = 5114,
    IDC_GCK_COMPOSER = 5115,
    IDC_GCK_SEND = 5116,
    IDC_GCK_ACTION_BUTTON_BASE = 5120,
    IDC_GCK_ACTION_MORE = 5130,
    IDC_GCK_COMPOSER_ACTION_BASE = 5140,
    IDC_GCK_COMPOSER_ACTION_MORE = 5150,
    IDC_GCK_SERVER_LIST = 5160,
    IDC_GCK_MEMBER_LIST = 5161,
    IDC_GCK_NATIVE_LOADING = 5162,
    IDC_GCK_NATIVE_EMOJI = 5163,
    IDC_GCK_SPLITTER_BASE = 5170
};

struct GCKState {
    HWND hwnd = nullptr;
    HWND backButton = nullptr;
    HWND forwardButton = nullptr;
    HWND reloadButton = nullptr;
    HWND getWebView2Button = nullptr;
    HWND retryWebView2Button = nullptr;
    HWND statusLabel = nullptr;
    HWND presentationModeButton = nullptr;
    bool getWebView2Visible = false;
    bool retryWebView2Visible = false;

    HWND nativePanel = nullptr;
    HWND nativeServerLabel = nullptr;
    HWND nativeServerList = nullptr;
    HWND nativeGuildLabel = nullptr;
    HWND nativeNavList = nullptr;
    HWND nativeNavOpenButton = nullptr;
    HWND nativeChannelTitle = nullptr;
    HWND nativeActionLabel = nullptr;
    HWND nativeActionMoreButton = nullptr;
    std::vector<HWND> nativeActionButtons;
    std::vector<std::uint32_t> nativeActionButtonElementIds;
    HWND nativeMemberLabel = nullptr;
    HWND nativeMemberList = nullptr;
    HWND nativeLoadingLabel = nullptr;
    HWND nativeMessagesLabel = nullptr;
    HWND nativeMessageList = nullptr;
    std::vector<HWND> nativeComposerActionButtons;
    std::vector<std::uint32_t> nativeComposerActionButtonElementIds;
    HWND nativeComposerActionMoreButton = nullptr;
    HWND nativeComposerEdit = nullptr;
    HWND nativeSendButton = nullptr;
    HWND nativeEmojiButton = nullptr;
    std::vector<HWND> nativeSplitters;
    int serverColumnWidth = 164;
    int channelColumnWidth = 246;
    int memberColumnWidth = 216;
    int activeSplitter = -1;
    bool bridgeReady = false;
    bool nativeReadyTimedOut = false;
    std::wstring lastBridgePayload;

    HFONT font = nullptr; // borrowed from the parent window
    bool nativeProjectionMode = true;
    bool nativeProjectionReady = false;
    bool nativeProjectionControlsAvailable = false;
    std::vector<VRCClassicGCKBridge::Item> nativeServerItems;
    std::vector<VRCClassicGCKBridge::Item> nativeChannelItems;
    std::vector<VRCClassicGCKBridge::Item> nativeMemberItems;
    std::vector<VRCClassicGCKBridge::Item> nativeActionItems;
    std::vector<VRCClassicGCKBridge::Item> nativeComposerActionItems;
    std::vector<VRCClassicGCKBridge::Message> nativeMessages;
    std::uint32_t composerElementId = 0;
    std::wstring composerHint;
    std::wstring nativeComposerSnapshot;
    std::wstring pendingSendText;
    bool nativeComposerUpdateInProgress = false;
    std::size_t nativeActionVisibleCount = 5;
    std::size_t nativeComposerActionVisibleCount = 5;

    bool closing = false;
#ifdef GC_GCK_WEBVIEW2
    bool legacyFixedRuntimeMode = false;
    std::wstring fixedRuntimeFolder;
    bool comInitialized = false;
    bool initializationInProgress = false;
    bool navigationCompletedHandlerAdded = false;
    bool navigationStartingHandlerAdded = false;
    bool permissionRequestedHandlerAdded = false;
    bool webMessageHandlerAdded = false;
    EventRegistrationToken navigationCompletedToken{};
    EventRegistrationToken navigationStartingToken{};
    EventRegistrationToken permissionRequestedToken{};
    EventRegistrationToken webMessageToken{};

    ComPtr<ICoreWebView2Environment> environment;
    ComPtr<ICoreWebView2Controller> controller;
    ComPtr<ICoreWebView2> webView;

    ~GCKState() {
        // Outstanding callbacks retain this state until asynchronous WebView2
        // initialization has finished on the creating STA.
        if (comInitialized) {
            CoUninitialize();
            comInitialized = false;
        }
    }
#endif
};

struct GCKCreateParams {
    std::shared_ptr<GCKState> state;
};

void saveNativeColumnWidths(const std::shared_ptr<GCKState>& state);

std::shared_ptr<GCKState> stateFromWindow(HWND hwnd) {
    auto* holder = reinterpret_cast<std::shared_ptr<GCKState>*>(
        GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    return holder ? *holder : std::shared_ptr<GCKState>{};
}

LRESULT CALLBACK gckSplitterSubclass(HWND hwnd, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR subclassId, DWORD_PTR) {
    auto state = stateFromWindow(GetParent(GetParent(hwnd)));
    if (!state || state->closing) return DefSubclassProc(hwnd, message, wParam, lParam);
    const int splitterIndex = static_cast<int>(subclassId) - 1;
    switch (message) {
    case WM_SETCURSOR:
        SetCursor(LoadCursorW(nullptr, IDC_SIZEWE));
        return TRUE;
    case WM_LBUTTONDOWN:
        state->activeSplitter = splitterIndex;
        SetCapture(hwnd);
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == hwnd && state->activeSplitter == splitterIndex && state->nativePanel) {
            POINT point{ static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
            ClientToScreen(hwnd, &point);
            ScreenToClient(state->nativePanel, &point);
            RECT panel{};
            GetClientRect(state->nativePanel, &panel);
            const int panelWidth = panel.right - panel.left;
            if (splitterIndex == 0) {
                state->serverColumnWidth = VRCClassicGCKLayout::clampColumnWidth(
                    point.x - 6, 112, (std::min)(300, (std::max)(112, panelWidth / 3)));
            } else if (splitterIndex == 1) {
                const int channelStart = 6 + state->serverColumnWidth + 8;
                state->channelColumnWidth = VRCClassicGCKLayout::clampColumnWidth(
                    point.x - channelStart, 150, (std::min)(420, (std::max)(150, panelWidth / 2)));
            } else if (splitterIndex == 2) {
                state->memberColumnWidth = VRCClassicGCKLayout::clampColumnWidth(
                    panelWidth - point.x - 6, 144, (std::min)(340, (std::max)(144, panelWidth / 3)));
            }
            RECT host{};
            GetClientRect(state->hwnd, &host);
            SendMessageW(state->hwnd, WM_SIZE, SIZE_RESTORED,
                MAKELPARAM(host.right - host.left, host.bottom - host.top));
        }
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == hwnd) ReleaseCapture();
        state->activeSplitter = -1;
        saveNativeColumnWidths(state);
        return 0;
    case WM_NCDESTROY:
        RemoveWindowSubclass(hwnd, gckSplitterSubclass, subclassId);
        break;
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

LRESULT CALLBACK gckMemberListSubclass(HWND hwnd, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR subclassId, DWORD_PTR) {
    if (message == WM_CONTEXTMENU) {
        const HWND host = GetParent(GetParent(hwnd));
        if (host && IsWindow(host)) {
            SendMessageW(host, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(hwnd), lParam);
            return 0;
        }
    }
    if (message == WM_NCDESTROY) RemoveWindowSubclass(hwnd, gckMemberListSubclass, subclassId);
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

LRESULT CALLBACK gckMessageListSubclass(HWND hwnd, UINT message, WPARAM wParam,
    LPARAM lParam, UINT_PTR subclassId, DWORD_PTR) {
    if (message == WM_CONTEXTMENU) {
        const HWND host = GetParent(GetParent(hwnd));
        if (host && IsWindow(host)) {
            SendMessageW(host, WM_CONTEXTMENU, reinterpret_cast<WPARAM>(hwnd), lParam);
            return 0;
        }
    }
    if (message == WM_NCDESTROY) RemoveWindowSubclass(hwnd, gckMessageListSubclass, subclassId);
    return DefSubclassProc(hwnd, message, wParam, lParam);
}

bool copyGckTextToClipboard(HWND owner, const std::wstring& text) {
    if (!OpenClipboard(owner)) return false;
    EmptyClipboard();
    const SIZE_T bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    bool copied = false;
    if (memory) {
        void* data = GlobalLock(memory);
        if (data) {
            memcpy(data, text.c_str(), bytes);
            GlobalUnlock(memory);
            copied = SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
            if (!copied) GlobalFree(memory);
        } else GlobalFree(memory);
    }
    CloseClipboard();
    return copied;
}

void setStatus(const std::shared_ptr<GCKState>& state, const std::wstring& message) {
    if (!state || state->closing || !state->hwnd || !IsWindow(state->hwnd)) return;
    if (state->statusLabel && IsWindow(state->statusLabel))
        SetWindowTextW(state->statusLabel, message.c_str());
}

void armGckBridgeReadinessWatchdog(const std::shared_ptr<GCKState>& state) {
    if (!state || state->closing || !state->hwnd || !state->nativeProjectionMode) return;
    KillTimer(state->hwnd, kGckBridgeReadinessTimer);
    state->nativeReadyTimedOut = false;
    SetTimer(state->hwnd, kGckBridgeReadinessTimer, 15000, nullptr);
}

std::wstring getGckGcConfigPath() {
    wchar_t root[MAX_PATH * 4]{};
    DWORD length = GetEnvironmentVariableW(L"APPDATA", root,
        static_cast<DWORD>(std::size(root)));
    if (length == 0 || length >= std::size(root)) {
        length = GetEnvironmentVariableW(L"LOCALAPPDATA", root,
            static_cast<DWORD>(std::size(root)));
    }
    if (length == 0 || length >= std::size(root)) return L"";
    std::wstring directory(root, length);
    directory += L"\\VRCClassic";
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return L"";
    directory += L"\\GC";
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return L"";
    return directory + L"\\gc.ini";
}

bool loadNativeProjectionMode() {
    const std::wstring path = getGckGcConfigPath();
    if (path.empty()) return true;
    return GetPrivateProfileIntW(L"KOK", L"NativeProjectionMode", 1, path.c_str()) != 0;
}

void saveNativeProjectionMode(bool enabled) {
    const std::wstring path = getGckGcConfigPath();
    if (path.empty()) return;
    WritePrivateProfileStringW(L"KOK", L"NativeProjectionMode",
        enabled ? L"1" : L"0", path.c_str());
}

void loadNativeColumnWidths(const std::shared_ptr<GCKState>& state) {
    if (!state) return;
    const std::wstring path = getGckGcConfigPath();
    if (path.empty()) return;
    state->serverColumnWidth = (std::max)(112, (std::min)(300,
        static_cast<int>(GetPrivateProfileIntW(L"KOK", L"ServerColumnWidth", 164, path.c_str()))));
    state->channelColumnWidth = (std::max)(150, (std::min)(420,
        static_cast<int>(GetPrivateProfileIntW(L"KOK", L"ChannelColumnWidth", 246, path.c_str()))));
    state->memberColumnWidth = (std::max)(144, (std::min)(340,
        static_cast<int>(GetPrivateProfileIntW(L"KOK", L"MemberColumnWidth", 216, path.c_str()))));
}

void saveNativeColumnWidths(const std::shared_ptr<GCKState>& state) {
    if (!state) return;
    const std::wstring path = getGckGcConfigPath();
    if (path.empty()) return;
    const auto write = [&](const wchar_t* key, int value) {
        const std::wstring text = std::to_wstring(value);
        WritePrivateProfileStringW(L"KOK", key, text.c_str(), path.c_str());
    };
    write(L"ServerColumnWidth", state->serverColumnWidth);
    write(L"ChannelColumnWidth", state->channelColumnWidth);
    write(L"MemberColumnWidth", state->memberColumnWidth);
}

constexpr COLORREF kGckNativePanelColor = RGB(246, 248, 250);
constexpr COLORREF kGckNativeControlColor = RGB(255, 255, 255);
constexpr COLORREF kGckNativeTextColor = RGB(35, 42, 50);
constexpr COLORREF kGckNativeMutedColor = RGB(105, 114, 124);
constexpr COLORREF kGckNativeAccentColor = RGB(35, 111, 171);
constexpr COLORREF kGckNativeSelectionColor = RGB(225, 239, 252);
constexpr COLORREF kGckNativeSelectionTextColor = RGB(25, 55, 82);
constexpr COLORREF kGckNativeDividerColor = RGB(218, 224, 230);

HBRUSH gckNativePanelBrush() {
    static HBRUSH brush = CreateSolidBrush(kGckNativePanelColor);
    return brush ? brush : GetSysColorBrush(COLOR_BTNFACE);
}

HBRUSH gckNativeControlBrush() {
    static HBRUSH brush = CreateSolidBrush(kGckNativeControlColor);
    return brush ? brush : GetSysColorBrush(COLOR_WINDOW);
}

LRESULT CALLBACK gckNativePanelProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, gckNativePanelBrush());
        return 1;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        HWND control = reinterpret_cast<HWND>(lParam);
        const int controlId = control ? GetDlgCtrlID(control) : 0;
        const bool splitter = message == WM_CTLCOLORSTATIC &&
            controlId >= IDC_GCK_SPLITTER_BASE && controlId < IDC_GCK_SPLITTER_BASE + 3;
        const bool staticControl = message == WM_CTLCOLORSTATIC;
        SetTextColor(dc, kGckNativeTextColor);
        SetBkColor(dc, splitter ? kGckNativeDividerColor :
            (staticControl ? kGckNativePanelColor : kGckNativeControlColor));
        SetBkMode(dc, OPAQUE);
        if (splitter) {
            static HBRUSH dividerBrush = CreateSolidBrush(kGckNativeDividerColor);
            return reinterpret_cast<LRESULT>(dividerBrush ? dividerBrush : gckNativePanelBrush());
        }
        return reinterpret_cast<LRESULT>(staticControl ? gckNativePanelBrush() : gckNativeControlBrush());
    }
    case WM_MEASUREITEM: {
        auto state = stateFromWindow(GetParent(hwnd));
        auto* measure = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
        if (state && measure && measure->CtlID == IDC_GCK_MESSAGES &&
            measure->itemID < state->nativeMessages.size()) {
            const auto& item = state->nativeMessages[measure->itemID];
            if (item.kind == L'D') {
                measure->itemHeight = 30;
                return TRUE;
            }
            RECT client{};
            if (state->nativeMessageList) GetClientRect(state->nativeMessageList, &client);
            const int textWidth = (std::max)(96, static_cast<int>(client.right) - 78);
            HDC dc = GetDC(state->nativeMessageList ? state->nativeMessageList : hwnd);
            RECT textRect{0, 0, textWidth, 0};
            const std::wstring body = item.body.empty() ? L" " : item.body;
            if (dc) {
                HGDIOBJ oldFont = state->font ? SelectObject(dc, state->font) : nullptr;
                DrawTextW(dc, body.c_str(), static_cast<int>(body.size()), &textRect,
                    DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
                if (oldFont) SelectObject(dc, oldFont);
                ReleaseDC(state->nativeMessageList ? state->nativeMessageList : hwnd, dc);
            } else {
                const int approximateLines = (std::max)(1,
                    static_cast<int>((body.size() * 8 + textWidth - 1) / textWidth));
                textRect.bottom = approximateLines * 18;
            }
            // RECT members are Win32 LONG. Keep the entire clamp expression in
            // LONG so MSVC does not have to deduce std::min/max from mixed int/LONG.
            const LONG verticalChrome = item.kind == L'G' ? 20L : 42L;
            const LONG minimumHeight = item.kind == L'G' ? 34L : 58L;
            const LONG measuredHeight = (std::max)(minimumHeight,
                (std::min)(static_cast<LONG>(190), textRect.bottom + verticalChrome));
            measure->itemHeight = static_cast<UINT>(measuredHeight);
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM: {
        auto state = stateFromWindow(GetParent(hwnd));
        auto* draw = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
        if (state && draw && draw->CtlID == IDC_GCK_MESSAGES &&
            draw->itemID < state->nativeMessages.size()) {
            const auto& item = state->nativeMessages[draw->itemID];
            HDC dc = draw->hDC;
            const bool selected = (draw->itemState & ODS_SELECTED) != 0;
            const COLORREF background = selected ? kGckNativeSelectionColor : kGckNativeControlColor;
            const COLORREF foreground = selected ? kGckNativeSelectionTextColor : kGckNativeTextColor;
            HBRUSH brush = CreateSolidBrush(background);
            FillRect(dc, &draw->rcItem, brush);
            DeleteObject(brush);
            SetBkMode(dc, TRANSPARENT);
            HFONT font = state->font;
            HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;
            RECT rc = draw->rcItem;
            if (item.kind == L'D') {
                const int mid = (rc.top + rc.bottom) / 2;
                HPEN pen = CreatePen(PS_SOLID, 1, kGckNativeDividerColor);
                HGDIOBJ oldPen = SelectObject(dc, pen);
                MoveToEx(dc, rc.left + 12, mid, nullptr);
                LineTo(dc, rc.right - 12, mid);
                if (oldPen) SelectObject(dc, oldPen);
                DeleteObject(pen);
                RECT dateRect{rc.left + 12, rc.top + 3, rc.right - 12, rc.bottom - 3};
                SetTextColor(dc, kGckNativeMutedColor);
                DrawTextW(dc, item.author.c_str(), static_cast<int>(item.author.size()),
                    &dateRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            } else if (item.kind == L'G') {
                RECT body{rc.left + 51, rc.top + 8, rc.right - 12, rc.bottom - 5};
                SetTextColor(dc, foreground);
                DrawTextW(dc, item.body.c_str(), static_cast<int>(item.body.size()), &body,
                    DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
            } else {
                const int avatarLeft = rc.left + 11;
                const int avatarTop = rc.top + 8;
                const int avatarSize = 30;
                unsigned int hash = 2166136261u;
                for (wchar_t ch : item.author) hash = (hash ^ static_cast<unsigned int>(ch)) * 16777619u;
                const COLORREF avatarColor = RGB(70 + (hash & 0x3Fu),
                    84 + ((hash >> 6) & 0x3Fu), 105 + ((hash >> 12) & 0x3Fu));
                HBRUSH avatarBrush = CreateSolidBrush(avatarColor);
                HPEN avatarPen = CreatePen(PS_SOLID, 1, avatarColor);
                HGDIOBJ oldBrush = SelectObject(dc, avatarBrush);
                HGDIOBJ oldPen = SelectObject(dc, avatarPen);
                Ellipse(dc, avatarLeft, avatarTop, avatarLeft + avatarSize, avatarTop + avatarSize);
                if (oldBrush) SelectObject(dc, oldBrush);
                if (oldPen) SelectObject(dc, oldPen);
                DeleteObject(avatarBrush);
                DeleteObject(avatarPen);
                const std::wstring initial = item.author.empty() ? L"系" : item.author.substr(0, 1);
                SetTextColor(dc, RGB(255, 255, 255));
                RECT avatarText{avatarLeft, avatarTop + 1, avatarLeft + avatarSize, avatarTop + avatarSize};
                DrawTextW(dc, initial.c_str(), static_cast<int>(initial.size()), &avatarText,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

                const std::wstring headerText = item.kind == L'S' || item.author.empty()
                    ? L"系統／互動訊息" : item.author;
                RECT header{rc.left + 51, rc.top + 6, rc.right - 10, rc.top + 25};
                SetTextColor(dc, item.author.empty() ? kGckNativeMutedColor : kGckNativeAccentColor);
                DrawTextW(dc, headerText.c_str(), static_cast<int>(headerText.size()), &header,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                if (!item.time.empty()) {
                    RECT timeRect{rc.left + 55, rc.top + 25, rc.right - 10, rc.top + 43};
                    SetTextColor(dc, kGckNativeMutedColor);
                    DrawTextW(dc, item.time.c_str(), static_cast<int>(item.time.size()), &timeRect,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
                }
                RECT body{rc.left + 51, rc.top + 43, rc.right - 12, rc.bottom - 5};
                SetTextColor(dc, foreground);
                DrawTextW(dc, item.body.c_str(), static_cast<int>(item.body.size()), &body,
                    DT_LEFT | DT_TOP | DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL);
            }
            if (oldFont) SelectObject(dc, oldFont);
            return TRUE;
        }
        break;
    }
    case WM_COMMAND:
        return SendMessageW(GetParent(hwnd), WM_COMMAND, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

bool registerGckNativePanelClass(HINSTANCE instance) {
    static bool registered = false;
    if (registered) return true;
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = gckNativePanelProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = gckNativePanelBrush();
    wc.lpszClassName = kGckNativePanelClass;
    if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
        registered = true;
        return true;
    }
    return false;
}

void applyFontToControls(const std::shared_ptr<GCKState>& state,
    const HWND* controls, std::size_t count) {
    if (!state || !state->font) return;
    for (std::size_t i = 0; i < count; ++i) {
        if (controls[i] && IsWindow(controls[i]))
            SendMessageW(controls[i], WM_SETFONT, reinterpret_cast<WPARAM>(state->font), TRUE);
    }
}

bool sameNativeItems(const std::vector<VRCClassicGCKBridge::Item>& left,
    const std::vector<VRCClassicGCKBridge::Item>& right) {
    if (left.size() != right.size()) return false;
    for (std::size_t i = 0; i < left.size(); ++i) {
        if (left[i].id != right[i].id || left[i].kind != right[i].kind ||
            left[i].label != right[i].label) return false;
    }
    return true;
}

void refreshNativeList(HWND list,
    const std::vector<VRCClassicGCKBridge::Item>& previous,
    const std::vector<VRCClassicGCKBridge::Item>& current) {
    if (!list || !IsWindow(list) || sameNativeItems(previous, current)) return;
    std::uint32_t selectedId = 0;
    const LRESULT selected = SendMessageW(list, LB_GETCURSEL, 0, 0);
    if (selected != LB_ERR && selected >= 0 && static_cast<std::size_t>(selected) < previous.size())
        selectedId = previous[static_cast<std::size_t>(selected)].id;
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    // Long server/channel names remain reachable through horizontal scrolling.
    if (list == GetDlgItem(GetParent(list), IDC_GCK_SERVER_LIST))
        SendMessageW(list, LB_SETHORIZONTALEXTENT, 420, 0);
    else
        SendMessageW(list, LB_SETHORIZONTALEXTENT, 520, 0);
    int restoreIndex = -1;
    for (std::size_t i = 0; i < current.size(); ++i) {
        const LRESULT index = SendMessageW(list, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(current[i].label.c_str()));
        if (index == LB_ERR || index == LB_ERRSPACE) continue;
        SendMessageW(list, LB_SETITEMDATA, static_cast<WPARAM>(index), static_cast<LPARAM>(current[i].id));
        if (current[i].id != 0 && current[i].id == selectedId) restoreIndex = static_cast<int>(index);
    }
    if (restoreIndex >= 0) SendMessageW(list, LB_SETCURSEL, restoreIndex, 0);
}

bool sameNativeMessages(const std::vector<VRCClassicGCKBridge::Message>& left,
    const std::vector<VRCClassicGCKBridge::Message>& right) {
    if (left.size() != right.size()) return false;
    for (std::size_t i = 0; i < left.size(); ++i) {
        if (left[i].id != right[i].id || left[i].kind != right[i].kind ||
            left[i].author != right[i].author || left[i].time != right[i].time ||
            left[i].body != right[i].body) return false;
    }
    return true;
}

void refreshNativeMessages(const std::shared_ptr<GCKState>& state,
    const std::vector<VRCClassicGCKBridge::Message>& messages) {
    if (!state || !state->nativeMessageList || !IsWindow(state->nativeMessageList) ||
        sameNativeMessages(state->nativeMessages, messages)) return;
    const LRESULT oldCount = SendMessageW(state->nativeMessageList, LB_GETCOUNT, 0, 0);
    const LRESULT oldTop = SendMessageW(state->nativeMessageList, LB_GETTOPINDEX, 0, 0);
    bool wasAtBottom = oldCount <= 0;
    if (oldCount > 0) {
        RECT lastRect{};
        RECT client{};
        GetClientRect(state->nativeMessageList, &client);
        const LRESULT lastIndex = oldCount - 1;
        wasAtBottom = SendMessageW(state->nativeMessageList, LB_GETITEMRECT,
            static_cast<WPARAM>(lastIndex), reinterpret_cast<LPARAM>(&lastRect)) != LB_ERR &&
            lastRect.bottom <= client.bottom;
    }
    state->nativeMessages = messages;
    SendMessageW(state->nativeMessageList, LB_RESETCONTENT, 0, 0);
    for (std::size_t i = 0; i < state->nativeMessages.size(); ++i) {
        const LRESULT index = SendMessageW(state->nativeMessageList, LB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(L""));
        if (index == LB_ERR || index == LB_ERRSPACE) continue;
        SendMessageW(state->nativeMessageList, LB_SETITEMDATA, static_cast<WPARAM>(index),
            static_cast<LPARAM>(i));
    }
    const LRESULT newCount = SendMessageW(state->nativeMessageList, LB_GETCOUNT, 0, 0);
    if (newCount > 0) {
        if (wasAtBottom) {
            RECT client{};
            GetClientRect(state->nativeMessageList, &client);
            int accumulatedHeight = 0;
            int targetTop = static_cast<int>(newCount - 1);
            for (int index = static_cast<int>(newCount - 1); index >= 0; --index) {
                const LRESULT itemHeight = SendMessageW(state->nativeMessageList,
                    LB_GETITEMHEIGHT, static_cast<WPARAM>(index), 0);
                if (itemHeight == LB_ERR || itemHeight <= 0) break;
                accumulatedHeight += static_cast<int>(itemHeight);
                targetTop = index;
                if (accumulatedHeight >= client.bottom - client.top) break;
            }
            SendMessageW(state->nativeMessageList, LB_SETTOPINDEX,
                static_cast<WPARAM>(targetTop), 0);
        } else if (oldTop >= 0) {
            SendMessageW(state->nativeMessageList, LB_SETTOPINDEX,
                static_cast<WPARAM>((std::min)(oldTop, newCount - 1)), 0);
        }
    }
    InvalidateRect(state->nativeMessageList, nullptr, TRUE);
}

void updateNativeActionRow(const std::vector<VRCClassicGCKBridge::Item>& items,
    std::vector<HWND>& buttons, std::vector<std::uint32_t>& ids,
    HWND moreButton, std::size_t visibleCount) {
    ids.clear();
    visibleCount = (std::min)(visibleCount, buttons.size());
    visibleCount = (std::min)(visibleCount, items.size());
    for (std::size_t i = 0; i < buttons.size(); ++i) {
        HWND button = buttons[i];
        if (!button || !IsWindow(button)) continue;
        if (i < visibleCount) {
            SetWindowTextW(button, items[i].label.c_str());
            EnableWindow(button, TRUE);
            ShowWindow(button, SW_SHOW);
            ids.push_back(items[i].id);
        } else {
            SetWindowTextW(button, L"");
            EnableWindow(button, FALSE);
            ShowWindow(button, SW_HIDE);
        }
    }
    if (moreButton) {
        const bool hasMore = items.size() > visibleCount;
        EnableWindow(moreButton, hasMore ? TRUE : FALSE);
        ShowWindow(moreButton, hasMore ? SW_SHOW : SW_HIDE);
    }
}

bool createNativeProjectionControls(const std::shared_ptr<GCKState>& state,
    HINSTANCE instance) {
    if (!state || !state->hwnd || !registerGckNativePanelClass(instance)) return false;
    state->nativePanel = CreateWindowExW(WS_EX_CLIENTEDGE, kGckNativePanelClass, L"",
        WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        0, static_cast<int>(kGckToolbarHeight), 1, 1,
        state->hwnd, nullptr, instance, nullptr);
    if (!state->nativePanel) return false;

    const DWORD labelStyle = WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE;
    const DWORD listStyle = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS;
    state->nativeServerLabel = CreateWindowW(L"STATIC", L"伺服器",
        labelStyle, 4, 8, 60, 22, state->nativePanel, nullptr, instance, nullptr);
    state->nativeServerList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        listStyle, 4, 34, 60, 300, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_SERVER_LIST)), instance, nullptr);

    state->nativeGuildLabel = CreateWindowW(L"STATIC", L"頻道／私訊",
        labelStyle, 72, 8, 250, 22, state->nativePanel, nullptr, instance, nullptr);
    state->nativeNavList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        listStyle, 72, 34, 250, 300, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_NAV_LIST)), instance, nullptr);
    state->nativeNavOpenButton = CreateWindowW(L"BUTTON", L"開啟選取頻道",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        72, 338, 250, 28, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_NAV_OPEN)), instance, nullptr);

    state->nativeChannelTitle = CreateWindowW(L"STATIC", L"KOOK 聊天",
        labelStyle, 334, 8, 320, 22, state->nativePanel, nullptr, instance, nullptr);
    state->nativeActionLabel = CreateWindowW(L"STATIC", L"頻道與全域操作",
        labelStyle, 334, 34, 180, 18, state->nativePanel, nullptr, instance, nullptr);
    state->nativeActionButtons.reserve(5);
    for (int i = 0; i < 5; ++i) {
        HWND button = CreateWindowW(L"BUTTON", L"",
            WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            334, 56, 90, 26, state->nativePanel,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_ACTION_BUTTON_BASE + i)),
            instance, nullptr);
        if (button) state->nativeActionButtons.push_back(button);
    }
    state->nativeActionMoreButton = CreateWindowW(L"BUTTON", L"更多…",
        WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 64, 26, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_ACTION_MORE)), instance, nullptr);

    state->nativeMessagesLabel = CreateWindowW(L"STATIC", L"訊息",
        labelStyle, 334, 86, 320, 18, state->nativePanel, nullptr, instance, nullptr);
    state->nativeMessageList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY |
        LBS_NOINTEGRALHEIGHT | LBS_HASSTRINGS | LBS_OWNERDRAWVARIABLE,
        334, 108, 520, 300, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_MESSAGES)), instance, nullptr);

    if (state->nativeMessageList && !SetWindowSubclass(state->nativeMessageList,
        gckMessageListSubclass, 1, 0)) return false;

    state->nativeComposerActionButtons.reserve(5);
    for (int i = 0; i < 5; ++i) {
        HWND button = CreateWindowW(L"BUTTON", L"",
            WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            334, 0, 76, 26, state->nativePanel,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_COMPOSER_ACTION_BASE + i)),
            instance, nullptr);
        if (button) state->nativeComposerActionButtons.push_back(button);
    }
    state->nativeComposerActionMoreButton = CreateWindowW(L"BUTTON", L"更多輸入工具…",
        WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 112, 26, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_COMPOSER_ACTION_MORE)), instance, nullptr);
    state->nativeComposerEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_MULTILINE | ES_AUTOVSCROLL |
        ES_WANTRETURN | WS_VSCROLL,
        334, 0, 420, 52, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_COMPOSER)), instance, nullptr);
    state->nativeSendButton = CreateWindowW(L"BUTTON", L"傳送",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 76, 52, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_SEND)), instance, nullptr);
    state->nativeEmojiButton = CreateWindowW(L"BUTTON", L"表情",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 42, 52, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_NATIVE_EMOJI)), instance, nullptr);

    state->nativeSplitters.reserve(3);
    for (int i = 0; i < 3; ++i) {
        HWND splitter = CreateWindowW(L"STATIC", L"",
            WS_CHILD | SS_NOTIFY,
            0, 0, 5, 1, state->nativePanel,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_SPLITTER_BASE + i)), instance, nullptr);
        if (!splitter || !SetWindowSubclass(splitter, gckSplitterSubclass,
            static_cast<UINT_PTR>(i + 1), 0)) return false;
        state->nativeSplitters.push_back(splitter);
    }

    state->nativeMemberLabel = CreateWindowW(L"STATIC", L"成員",
        labelStyle, 0, 8, 210, 22, state->nativePanel, nullptr, instance, nullptr);
    state->nativeMemberList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
        listStyle, 0, 34, 210, 300, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_MEMBER_LIST)), instance, nullptr);
    if (state->nativeMemberList)
        SetWindowSubclass(state->nativeMemberList, gckMemberListSubclass, 1, 0);
    state->nativeLoadingLabel = CreateWindowW(L"STATIC",
        L"載入中…",
        WS_CHILD | SS_CENTER | SS_CENTERIMAGE | SS_NOPREFIX,
        0, 0, 1, 1, state->nativePanel,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_NATIVE_LOADING)), instance, nullptr);

    std::vector<HWND> controls = {
        state->nativeServerLabel, state->nativeServerList,
        state->nativeGuildLabel, state->nativeNavList, state->nativeNavOpenButton,
        state->nativeChannelTitle, state->nativeActionLabel, state->nativeActionMoreButton,
        state->nativeMessagesLabel, state->nativeMessageList,
        state->nativeComposerActionMoreButton, state->nativeComposerEdit, state->nativeSendButton,
        state->nativeEmojiButton, state->nativeMemberLabel, state->nativeMemberList, state->nativeLoadingLabel
    };
    for (HWND control : controls) if (!control) return false;
    if (state->nativeActionButtons.size() != 5 || state->nativeComposerActionButtons.size() != 5 ||
        state->nativeSplitters.size() != 3) return false;
    applyFontToControls(state, controls.data(), controls.size());
    applyFontToControls(state, state->nativeActionButtons.data(), state->nativeActionButtons.size());
    applyFontToControls(state, state->nativeComposerActionButtons.data(), state->nativeComposerActionButtons.size());
    EnableWindow(state->nativeNavOpenButton, FALSE);
    EnableWindow(state->nativeComposerEdit, FALSE);
    EnableWindow(state->nativeSendButton, FALSE);
    ShowWindow(state->nativeActionMoreButton, SW_HIDE);
    ShowWindow(state->nativeComposerActionMoreButton, SW_HIDE);
    for (HWND splitter : state->nativeSplitters) ShowWindow(splitter, SW_HIDE);
    for (HWND button : state->nativeActionButtons) ShowWindow(button, SW_HIDE);
    for (HWND button : state->nativeComposerActionButtons) ShowWindow(button, SW_HIDE);
    for (HWND control : controls) {
        if (control && control != state->nativeLoadingLabel) ShowWindow(control, SW_HIDE);
    }
    ShowWindow(state->nativeLoadingLabel, SW_SHOW);
    ShowWindow(state->nativePanel, SW_HIDE);
    return true;
}

void layoutNativeProjectionControls(const std::shared_ptr<GCKState>& state,
    int width, int height) {
    if (!state || !state->nativePanel) return;
    const int w = (std::max)(0, width);
    const int h = (std::max)(0, height - static_cast<int>(kGckToolbarHeight));
    MoveWindow(state->nativePanel, 0, static_cast<int>(kGckToolbarHeight), w, h, TRUE);
    if (w <= 0 || h <= 0) return;

    // Under this minimum, show a clear instruction instead of overlapping controls.
    if (w < 180 || h < 154) {
        for (HWND child = GetWindow(state->nativePanel, GW_CHILD); child;
            child = GetWindow(child, GW_HWNDNEXT)) {
            if (child != state->nativeLoadingLabel) ShowWindow(child, SW_HIDE);
        }
        for (HWND splitter : state->nativeSplitters) ShowWindow(splitter, SW_HIDE);
        if (state->nativeEmojiButton) ShowWindow(state->nativeEmojiButton, SW_HIDE);
        if (state->nativeLoadingLabel) {
            SetWindowTextW(state->nativeLoadingLabel,
                L"視窗太窄");
            MoveWindow(state->nativeLoadingLabel, 0, 0, w, h, TRUE);
            ShowWindow(state->nativeLoadingLabel, SW_SHOW);
        }
        return;
    }
    if (state->nativeLoadingLabel) ShowWindow(state->nativeLoadingLabel, SW_HIDE);

    const bool showServers = w >= 640;
    const int serverWidth = showServers
        ? VRCClassicGCKLayout::clampColumnWidth(state->serverColumnWidth, 112,
            (std::min)(300, (std::max)(112, w / 3))) : 0;
    const int leftX = showServers ? 6 + serverWidth + 8 : 6;
    const bool showMembers = w >= 760;
    const int memberWidth = showMembers
        ? VRCClassicGCKLayout::clampColumnWidth(state->memberColumnWidth, 144,
            (std::min)(340, (std::max)(144, w / 3))) : 0;
    const int chatRight = (std::max)(leftX + 150, w - (showMembers ? memberWidth + 12 : 6));
    const int available = (std::max)(0, chatRight - leftX);
    const bool showChannels = available >= 310;
    int channelWidth = 0;
    if (showChannels) {
        const int maximumChannelWidth = (std::max)(150, (std::min)(420, available - 160));
        channelWidth = VRCClassicGCKLayout::clampColumnWidth(state->channelColumnWidth, 150,
            maximumChannelWidth);
    }
    const int channelX = leftX;
    const int chatX = showChannels ? channelX + channelWidth + 8 : leftX;
    const int chatWidth = (std::max)(0, chatRight - chatX);
    const int memberX = chatRight + 4;
    const bool showOpen = showChannels && h >= 116;

    if (state->nativeSplitters.size() == 3) {
        const int splitY = 2;
        const int splitH = (std::max)(1, h - 4);
        const bool showServerSplitter = showServers && showChannels;
        const bool showChannelSplitter = showChannels && chatWidth >= 140;
        const bool showMemberSplitter = showMembers && chatWidth >= 140;
        const int positions[3] = {
            6 + serverWidth + 1,
            channelX + channelWidth + 1,
            chatRight + 1
        };
        const bool visibleSplitters[3] = { showServerSplitter, showChannelSplitter, showMemberSplitter };
        for (std::size_t i = 0; i < state->nativeSplitters.size(); ++i) {
            MoveWindow(state->nativeSplitters[i], positions[i], splitY, 5, splitH, TRUE);
            ShowWindow(state->nativeSplitters[i], visibleSplitters[i] ? SW_SHOW : SW_HIDE);
        }
    }

    if (showServers) {
        ShowWindow(state->nativeServerLabel, SW_SHOW);
        ShowWindow(state->nativeServerList, SW_SHOW);
        MoveWindow(state->nativeServerLabel, 6, 7, serverWidth, 22, TRUE);
        MoveWindow(state->nativeServerList, 6, 33, serverWidth, (std::max)(1, h - 40), TRUE);
    } else {
        ShowWindow(state->nativeServerLabel, SW_HIDE);
        ShowWindow(state->nativeServerList, SW_HIDE);
    }

    if (showChannels) {
        ShowWindow(state->nativeGuildLabel, SW_SHOW);
        ShowWindow(state->nativeNavList, SW_SHOW);
        MoveWindow(state->nativeGuildLabel, channelX + 2, 7,
            (std::max)(1, channelWidth - 4), 22, TRUE);
        const int listBottom = showOpen ? h - 41 : h - 7;
        MoveWindow(state->nativeNavList, channelX, 33, channelWidth,
            (std::max)(1, listBottom - 33), TRUE);
        if (showOpen) {
            ShowWindow(state->nativeNavOpenButton, SW_SHOW);
            MoveWindow(state->nativeNavOpenButton, channelX, h - 34, channelWidth, 27, TRUE);
            SetWindowTextW(state->nativeNavOpenButton, channelWidth < 145 ? L"開啟" : L"開啟選取頻道");
        } else ShowWindow(state->nativeNavOpenButton, SW_HIDE);
    } else {
        ShowWindow(state->nativeGuildLabel, SW_HIDE);
        ShowWindow(state->nativeNavList, SW_HIDE);
        ShowWindow(state->nativeNavOpenButton, SW_HIDE);
    }

    const bool tallEnoughForActionRow = h >= 260;
    const bool showActionRow = tallEnoughForActionRow && chatWidth >= 220;
    const std::size_t actionVisible = !showActionRow ? 0u :
        (chatWidth >= 650 && h >= 360 ? 5u :
        (chatWidth >= 470 && h >= 320 ? 3u :
        (chatWidth >= 330 ? 1u : 0u)));
    const bool showCompactActionMenu = !showActionRow &&
        !state->nativeActionItems.empty() && chatWidth >= 160;
    const bool showComposerTools = h >= 300 && chatWidth >= 260;
    const std::size_t composerVisible = !showComposerTools ? 0u :
        (chatWidth >= 650 ? 5u : (chatWidth >= 420 ? 3u : (chatWidth >= 300 ? 1u : 0u)));
    const bool showCompactComposerMenu = !showComposerTools &&
        !state->nativeComposerActionItems.empty() && chatWidth >= 150;

    const bool actionsChanged = state->nativeActionVisibleCount != actionVisible ||
        state->nativeComposerActionVisibleCount != composerVisible;
    state->nativeActionVisibleCount = actionVisible;
    state->nativeComposerActionVisibleCount = composerVisible;
    const std::size_t expectedActionIds = (std::min)(actionVisible, state->nativeActionItems.size());
    const std::size_t expectedComposerIds = (std::min)(composerVisible, state->nativeComposerActionItems.size());
    if (actionsChanged || state->nativeActionButtonElementIds.size() != expectedActionIds ||
        state->nativeComposerActionButtonElementIds.size() != expectedComposerIds) {
        updateNativeActionRow(state->nativeActionItems, state->nativeActionButtons,
            state->nativeActionButtonElementIds, state->nativeActionMoreButton, actionVisible);
        updateNativeActionRow(state->nativeComposerActionItems, state->nativeComposerActionButtons,
            state->nativeComposerActionButtonElementIds, state->nativeComposerActionMoreButton, composerVisible);
    }

    const int compactMenuWidth = showCompactActionMenu ? (std::min)(82, chatWidth / 2) : 0;
    const int titleWidth = (std::max)(1, chatWidth - compactMenuWidth - (compactMenuWidth ? 6 : 0));
    ShowWindow(state->nativeChannelTitle, SW_SHOW);
    MoveWindow(state->nativeChannelTitle, chatX, 7, titleWidth, 24, TRUE);
    if (showCompactActionMenu) {
        SetWindowTextW(state->nativeActionMoreButton, L"操作…");
        ShowWindow(state->nativeActionMoreButton, SW_SHOW);
        MoveWindow(state->nativeActionMoreButton, chatRight - compactMenuWidth, 6,
            compactMenuWidth, 26, TRUE);
    } else if (showActionRow) {
        ShowWindow(state->nativeActionLabel, SW_SHOW);
        MoveWindow(state->nativeActionLabel, chatX, 32, chatWidth, 18, TRUE);
        const int rowY = 54;
        const int rowH = 25;
        const int moreW = state->nativeActionItems.size() > actionVisible
            ? (std::min)(88, chatWidth) : 0;
        const int gaps = actionVisible > 0 ? static_cast<int>(actionVisible) * 4 : 0;
        const int usable = (std::max)(0, chatWidth - moreW - (moreW ? 4 : 0) - gaps);
        const int buttonW = actionVisible > 0
            ? (std::max)(1, usable / static_cast<int>(actionVisible)) : 0;
        for (std::size_t i = 0; i < state->nativeActionButtons.size(); ++i) {
            HWND button = state->nativeActionButtons[i];
            if (i < actionVisible && buttonW >= 1) {
                MoveWindow(button, chatX + static_cast<int>(i) * (buttonW + 4), rowY, buttonW, rowH, TRUE);
                ShowWindow(button, SW_SHOW);
            } else ShowWindow(button, SW_HIDE);
        }
        if (moreW > 0) {
            SetWindowTextW(state->nativeActionMoreButton, L"更多…");
            ShowWindow(state->nativeActionMoreButton, SW_SHOW);
            MoveWindow(state->nativeActionMoreButton, chatRight - moreW, rowY, moreW, rowH, TRUE);
        } else ShowWindow(state->nativeActionMoreButton, SW_HIDE);
    } else {
        ShowWindow(state->nativeActionLabel, SW_HIDE);
        for (HWND button : state->nativeActionButtons) ShowWindow(button, SW_HIDE);
        if (!showCompactActionMenu) ShowWindow(state->nativeActionMoreButton, SW_HIDE);
    }
    if (!showActionRow) ShowWindow(state->nativeActionLabel, SW_HIDE);

    const int messageTop = showActionRow ? 88 : 38;
    const int composerHeight = h < 220 ? 36 : (h < 320 ? 42 : 48);
    const int composerY = (std::max)(messageTop + 40, h - composerHeight - 7);
    const int toolY = composerY - (showComposerTools ? 29 : 0);
    const int messageBottom = (std::max)(messageTop + 1, toolY - 6);
    ShowWindow(state->nativeMessagesLabel, h >= 220 ? SW_SHOW : SW_HIDE);
    if (h >= 220) MoveWindow(state->nativeMessagesLabel, chatX, messageTop, chatWidth, 18, TRUE);
    ShowWindow(state->nativeMessageList, SW_SHOW);
    MoveWindow(state->nativeMessageList, chatX, messageTop + (h >= 220 ? 20 : 0),
        chatWidth, (std::max)(1, messageBottom - messageTop - (h >= 220 ? 20 : 0)), TRUE);

    if (showComposerTools) {
        const int toolGap = 4;
        const int moreW = state->nativeComposerActionItems.size() > composerVisible
            ? (std::min)(118, chatWidth) : 0;
        const int usable = (std::max)(0, chatWidth - moreW - (moreW ? toolGap : 0) -
            static_cast<int>(composerVisible) * toolGap);
        const int buttonW = composerVisible > 0
            ? (std::max)(1, usable / static_cast<int>(composerVisible)) : 0;
        for (std::size_t i = 0; i < state->nativeComposerActionButtons.size(); ++i) {
            HWND button = state->nativeComposerActionButtons[i];
            if (i < composerVisible && buttonW >= 1) {
                MoveWindow(button, chatX + static_cast<int>(i) * (buttonW + toolGap), toolY,
                    buttonW, 24, TRUE);
                ShowWindow(button, SW_SHOW);
            } else ShowWindow(button, SW_HIDE);
        }
        if (moreW > 0) {
            SetWindowTextW(state->nativeComposerActionMoreButton, L"更多輸入工具…");
            ShowWindow(state->nativeComposerActionMoreButton, SW_SHOW);
            MoveWindow(state->nativeComposerActionMoreButton, chatRight - moreW, toolY,
                moreW, 24, TRUE);
        } else ShowWindow(state->nativeComposerActionMoreButton, SW_HIDE);
    } else {
        for (HWND button : state->nativeComposerActionButtons) ShowWindow(button, SW_HIDE);
    }

    const int sendWidth = (std::min)(68, chatWidth);
    const int compactMoreWidth = showCompactComposerMenu ? (std::min)(42, (std::max)(0, chatWidth - sendWidth - 92)) : 0;
    const int emojiWidth = chatWidth >= 150 ? 42 : 0;
    const int editX = chatX + compactMoreWidth + (compactMoreWidth ? 4 : 0) +
        emojiWidth + (emojiWidth ? 4 : 0);
    const int editWidth = (std::max)(0, chatWidth - compactMoreWidth - emojiWidth - sendWidth -
        (compactMoreWidth ? 8 : 0) - (emojiWidth ? 8 : 0) - (chatWidth > sendWidth ? 6 : 0));
    if (showCompactComposerMenu) {
        SetWindowTextW(state->nativeComposerActionMoreButton, L"＋");
        ShowWindow(state->nativeComposerActionMoreButton, SW_SHOW);
        MoveWindow(state->nativeComposerActionMoreButton, chatX, composerY,
            compactMoreWidth, composerHeight, TRUE);
    } else if (!showComposerTools) ShowWindow(state->nativeComposerActionMoreButton, SW_HIDE);
    ShowWindow(state->nativeEmojiButton, emojiWidth >= 36 ? SW_SHOW : SW_HIDE);
    if (emojiWidth >= 36) MoveWindow(state->nativeEmojiButton,
        chatX + compactMoreWidth + (compactMoreWidth ? 4 : 0), composerY,
        emojiWidth, composerHeight, TRUE);
    ShowWindow(state->nativeComposerEdit, editWidth >= 48 ? SW_SHOW : SW_HIDE);
    ShowWindow(state->nativeSendButton, sendWidth >= 38 ? SW_SHOW : SW_HIDE);
    MoveWindow(state->nativeComposerEdit, editX, composerY, editWidth, composerHeight, TRUE);
    MoveWindow(state->nativeSendButton, chatX + chatWidth - sendWidth, composerY,
        sendWidth, composerHeight, TRUE);

    if (showMembers) {
        ShowWindow(state->nativeMemberLabel, SW_SHOW);
        ShowWindow(state->nativeMemberList, SW_SHOW);
        MoveWindow(state->nativeMemberLabel, memberX, 7, memberWidth - 8, 22, TRUE);
        MoveWindow(state->nativeMemberList, memberX, 33, memberWidth - 8,
            (std::max)(1, h - 40), TRUE);
    } else {
        ShowWindow(state->nativeMemberLabel, SW_HIDE);
        ShowWindow(state->nativeMemberList, SW_HIDE);
    }
    if (state->nativeLoadingLabel) MoveWindow(state->nativeLoadingLabel, 0, 0, w, h, TRUE);
}

#ifdef GC_GCK_WEBVIEW2
std::wstring formatHresult(HRESULT result) {
    std::wostringstream text;
    text << L"0x" << std::uppercase << std::hex
         << static_cast<unsigned long>(result);
    return text.str();
}

void layoutControls(const std::shared_ptr<GCKState>& state, int width, int height);

void showWebViewFailure(const std::shared_ptr<GCKState>& state,
    const wchar_t* reason, HRESULT result = S_OK,
    bool showOfficialDownloadLink = true, bool retryAfterInstall = true) {
    if (!state || state->closing) return;
    state->initializationInProgress = false;
    std::wstring message(reason ? reason : L"WebView2 初始化失敗。");
    if (FAILED(result)) message += L"（HRESULT " + formatHresult(result) + L"）";
    if (state->legacyFixedRuntimeMode) {
        if (retryAfterInstall)
            message += L"。舊版 Windows 僅嘗試手動放置的 x64 固定版 Runtime 109；按「Runtime 資料夾」開啟放置位置，完成後按「重新檢查」。";
        else
            message += L"。此 Windows 版本不受目前 WebView2 執行環境支援。";
    } else if (showOfficialDownloadLink) {
        if (retryAfterInstall)
            message += L"。可按「取得 WebView2」前往 Microsoft 官方下載頁；安裝完成後按「重新檢查」。";
        else
            message += L"。仍可按「取得 WebView2」查看 Microsoft 官方資訊，但此系統不受目前使用的 WebView2 SDK 支援。";
    }
    setStatus(state, message);
    state->getWebView2Visible = showOfficialDownloadLink;
    state->retryWebView2Visible = retryAfterInstall;
    if (state->getWebView2Button && IsWindow(state->getWebView2Button))
        ShowWindow(state->getWebView2Button, showOfficialDownloadLink ? SW_SHOW : SW_HIDE);
    if (state->retryWebView2Button && IsWindow(state->retryWebView2Button)) {
        EnableWindow(state->retryWebView2Button, retryAfterInstall ? TRUE : FALSE);
        ShowWindow(state->retryWebView2Button, retryAfterInstall ? SW_SHOW : SW_HIDE);
    }
    RECT client{};
    if (state->hwnd && GetClientRect(state->hwnd, &client))
        layoutControls(state, client.right, client.bottom);
}

bool getNativeWindowsVersion(OSVERSIONINFOEXW& version) {
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);
    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) return false;
    auto getVersion = reinterpret_cast<RtlGetVersionFn>(
        GetProcAddress(ntdll, "RtlGetVersion"));
    if (!getVersion) return false;
    version = {};
    version.dwOSVersionInfoSize = sizeof(version);
    return getVersion(reinterpret_cast<OSVERSIONINFOW*>(&version)) == 0;
}

bool isLegacyWebView2OperatingSystem() {
    // Runtime 109 is the final WebView2 Runtime that supports Windows 7/8/8.1.
    // VRC Classic itself has a Windows 7 baseline, so Vista and older are not accepted.
    OSVERSIONINFOEXW version{};
    if (!getNativeWindowsVersion(version)) return false;
    return version.dwMajorVersion == 6 &&
        version.dwMinorVersion >= 1 && version.dwMinorVersion <= 3;
}

bool isWebView2OperatingSystem() {
    // Microsoft supports Windows 10 SAC 1709+, Windows 10 Enterprise LTSC
    // 2015/2016, and Windows Server 2016+. Allow the older Windows 10 build
    // family to reach the runtime probe because LTSC 2015/2016 share those
    // build numbers; an unsupported installation will still fail gracefully.
    // Use RtlGetVersion so compatibility-manifest version lies do not interfere.
    OSVERSIONINFOEXW version{};
    if (!getNativeWindowsVersion(version)) return false;
    if (version.dwMajorVersion > 10) return true;
    if (version.dwMajorVersion < 10) return false;
    const bool server = version.wProductType != VER_NT_WORKSTATION;
    const DWORD minimumBuild = server ? 14393u : 10240u;
    return version.dwBuildNumber >= minimumBuild;
}

std::wstring getEnvironmentPath(const wchar_t* variable) {
    if (!variable || !*variable) return L"";
    wchar_t value[MAX_PATH * 4]{};
    const DWORD length = GetEnvironmentVariableW(variable, value,
        static_cast<DWORD>(std::size(value)));
    if (length == 0 || length >= std::size(value)) return L"";
    return std::wstring(value, length);
}

bool ensureDirectoryPath(const std::wstring& path) {
    if (path.empty()) return false;
    std::wstring current;
    current.reserve(path.size());
    for (size_t i = 0; i < path.size(); ++i) {
        current.push_back(path[i]);
        if (path[i] == L'\\' || i + 1 == path.size()) {
            if (current.size() > 3 && !CreateDirectoryW(current.c_str(), nullptr) &&
                GetLastError() != ERROR_ALREADY_EXISTS) return false;
        }
    }
    return true;
}

std::wstring getGckManualRuntimeRoot() {
    std::wstring root = getEnvironmentPath(L"LOCALAPPDATA");
    if (root.empty()) root = getEnvironmentPath(L"APPDATA");
    if (root.empty()) return L"";
    root += L"\\VRCClassic\\GC\\KOK\\WebView2FixedRuntime";
    return ensureDirectoryPath(root) ? root : L"";
}

std::wstring getExecutableDirectory() {
    wchar_t path[MAX_PATH * 4]{};
    const DWORD length = GetModuleFileNameW(nullptr, path,
        static_cast<DWORD>(std::size(path)));
    if (length == 0 || length >= std::size(path)) return L"";
    std::wstring result(path, length);
    const size_t slash = result.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return L"";
    result.resize(slash);
    return result;
}

bool isRegularFile(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool hasFixedRuntimeExecutable(const std::wstring& folder) {
    if (folder.empty()) return false;
    std::wstring executable = folder;
    if (executable.back() != L'\\') executable.push_back(L'\\');
    executable += L"msedgewebview2.exe";
    return isRegularFile(executable);
}

void addFixedRuntimeCandidatesFromRoot(const std::wstring& root,
    std::vector<std::wstring>& candidates) {
    if (root.empty()) return;
    if (hasFixedRuntimeExecutable(root)) candidates.push_back(root);

    std::wstring pattern = root;
    if (pattern.back() != L'\\') pattern.push_back(L'\\');
    pattern += L"*";
    WIN32_FIND_DATAW entry{};
    HANDLE find = FindFirstFileW(pattern.c_str(), &entry);
    if (find == INVALID_HANDLE_VALUE) return;
    do {
        if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
            wcscmp(entry.cFileName, L".") == 0 ||
            wcscmp(entry.cFileName, L"..") == 0) continue;
        std::wstring child = root;
        if (child.back() != L'\\') child.push_back(L'\\');
        child += entry.cFileName;
        if (hasFixedRuntimeExecutable(child)) candidates.push_back(std::move(child));
    } while (FindNextFileW(find, &entry));
    FindClose(find);
}

bool queryFixedRuntimeVersion(const std::wstring& folder,
    std::wstring& version, unsigned long& major) {
    LPWSTR versionString = nullptr;
    const HRESULT result = GetAvailableCoreWebView2BrowserVersionString(
        folder.c_str(), &versionString);
    if (FAILED(result) || !versionString) {
        if (versionString) CoTaskMemFree(versionString);
        return false;
    }
    version.assign(versionString);
    CoTaskMemFree(versionString);
    wchar_t* end = nullptr;
    major = wcstoul(version.c_str(), &end, 10);
    return end != version.c_str() && *end == L'.';
}

bool findManualWin7FixedRuntime(std::wstring& runtimeFolder,
    std::wstring& runtimeVersion, std::wstring& failureReason) {
    std::vector<std::wstring> roots;
    const std::wstring appDirectory = getExecutableDirectory();
    if (!appDirectory.empty()) roots.push_back(appDirectory + L"\\WebView2FixedRuntime");
    const std::wstring localAppData = getEnvironmentPath(L"LOCALAPPDATA");
    if (!localAppData.empty())
        roots.push_back(localAppData + L"\\VRCClassic\\GC\\KOK\\WebView2FixedRuntime");
    const std::wstring appData = getEnvironmentPath(L"APPDATA");
    if (!appData.empty())
        roots.push_back(appData + L"\\VRCClassic\\GC\\KOK\\WebView2FixedRuntime");

    std::vector<std::wstring> candidates;
    for (const auto& root : roots) addFixedRuntimeCandidatesFromRoot(root, candidates);

    if (candidates.empty()) {
        failureReason = L"找不到手動固定版 Runtime。請將 x64 WebView2 Fixed Version Runtime 109 CAB 解壓至「" +
            getGckManualRuntimeRoot() + L"」資料夾，然後按「重新檢查」。";
        return false;
    }

    for (const auto& candidate : candidates) {
        std::wstring executable = candidate;
        if (executable.back() != L'\\') executable.push_back(L'\\');
        executable += L"msedgewebview2.exe";
        DWORD binaryType = 0;
        if (!GetBinaryTypeW(executable.c_str(), &binaryType) ||
            binaryType != SCS_64BIT_BINARY) {
            failureReason = L"找到固定版 Runtime，但其架構不是 VRC Classic 所需的 x64。請使用 x64 CAB。";
            continue;
        }

        std::wstring version;
        unsigned long major = 0;
        if (!queryFixedRuntimeVersion(candidate, version, major)) {
            failureReason = L"找到 Runtime 資料夾，但無法辨識版本。請確認 CAB 已完整解壓，且資料夾內直接包含 msedgewebview2.exe。";
            continue;
        }
        if (major != 109) {
            failureReason = L"偵測到 WebView2 Runtime " + version +
                L"。Windows 7／8／8.1 僅允許此程式使用最後相容的 109.x 固定版；較新版本無法在這些系統啟動。";
            continue;
        }
        runtimeFolder = candidate;
        runtimeVersion = version;
        failureReason.clear();
        return true;
    }
    return false;
}

std::wstring getGckUserDataPath() {
    wchar_t root[MAX_PATH * 4]{};
    DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", root,
        static_cast<DWORD>(std::size(root)));
    if (length == 0 || length >= std::size(root)) {
        length = GetEnvironmentVariableW(L"APPDATA", root,
            static_cast<DWORD>(std::size(root)));
    }
    if (length == 0 || length >= std::size(root)) return L"";

    std::wstring path(root);
    path += L"\\VRCClassic\\GC\\KOK\\WebView2";

    // Create each path component. CreateDirectoryW succeeds harmlessly for an
    // existing directory; no account credential or browser cookie is copied.
    std::wstring current;
    for (size_t i = 0; i < path.size(); ++i) {
        current.push_back(path[i]);
        if (path[i] == L'\\' || i + 1 == path.size()) {
            if (current.size() > 3) {
                if (!CreateDirectoryW(current.c_str(), nullptr) &&
                    GetLastError() != ERROR_ALREADY_EXISTS) return L"";
            }
        }
    }
    return path;
}

const wchar_t* permissionName(COREWEBVIEW2_PERMISSION_KIND kind) {
    switch (kind) {
    case COREWEBVIEW2_PERMISSION_KIND_MICROPHONE: return L"麥克風（語音聊天）";
    case COREWEBVIEW2_PERMISSION_KIND_CAMERA: return L"攝影機";
    case COREWEBVIEW2_PERMISSION_KIND_NOTIFICATIONS: return L"桌面通知";
    default: return nullptr;
    }
}

bool isOfficialKookPageUrl(const wchar_t* uri) {
    if (!uri || !*uri) return false;
    constexpr wchar_t prefix[] = L"https://www.kookapp.cn";
    const std::size_t prefixLength = std::size(prefix) - 1;
    if (wcslen(uri) < prefixLength ||
        CompareStringOrdinal(uri, static_cast<int>(prefixLength), prefix,
            static_cast<int>(prefixLength), TRUE) != CSTR_EQUAL) return false;
    const wchar_t boundary = uri[prefixLength];
    return boundary == L'\\' || boundary == L'/' || boundary == L'?' ||
        boundary == L'#' || boundary == L'\0';
}

bool isOfficialKookOrigin(const wchar_t* uri) {
    // The WebView2 permission event reports the full request URL, including
    // /app/... paths. Validate the exact HTTPS host boundary, not an origin-only
    // string comparison, and reject lookalike suffixes such as kookapp.cn.example.
    return isOfficialKookPageUrl(uri);
}

// This bridge reads only rendered/accessibility-facing DOM text and activates
// existing first-party DOM controls. It does not call KOOK private APIs, read
// credentials/cookies, inspect storage, or persist page data outside the UI.
const wchar_t kGckDomBridgeScript[] =
    LR"VGCK_0((() => {
  try {
    if (!window.chrome || !window.chrome.webview) return;
    if (window.__vrcClassicGckBridge && window.__vrcClassicGckBridge.ready) {
      window.chrome.webview.postMessage('VRC_GCK_READY');
      if (window.__vrcClassicGckBridge.publish) window.__vrcClassicGckBridge.publish();
      return;
    }

    const refs = new Map();
    const ids = new WeakMap();
    let nextId = 1;
    let lastPayload = '';
    let timer = 0;
    let lastRoute = location.href;
    let routeMismatchSince = 0;

    const enc = value => encodeURIComponent(String(value == null ? '' : value));
    const clean = value => String(value == null ? '' : value)
      .replace(/[\t\r\n\u00a0\ufeff]+/g, ' ').replace(/\s+/g, ' ').trim();
    const cleanMessage = value => String(value == null ? '' : value)
      .replace(/\r/g, '').replace(/\ufeff/g, '').replace(/\u200b/g, '')
      .split('\n').map(line => line.replace(/[\t\u00a0]+/g, ' ').replace(/[ ]{2,}/g, ' ').trim())
      .filter(Boolean).join('\n').trim();
    const visible = element => {
      if (!element || !element.isConnected) return false;
      const style = window.getComputedStyle(element);
      if (style.display === 'none' || style.visibility === 'hidden' || Number(style.opacity) === 0) return false;
      const rect = element.getBoundingClientRect();
      return rect.width > 3 && rect.height > 3 && rect.bottom > 0 && rect.right > 0 &&
        rect.top < window.innerHeight && rect.left < window.innerWidth;
    };
    // A row can be outside the current scroll viewport and still be a valid
    // DOM row. Keep it in the native projection; virtualized rows that KOOK
    // removes from the DOM naturally disappear from this snapshot.
    const rendered = element => {
      if (!element || !element.isConnected) return false;
      const style = window.getComputedStyle(element);
      if (style.display === 'none' || style.visibility === 'hidden' || Number(style.opacity) === 0) return false;
      const rect = element.getBoundingClientRect();
      return rect.width > 3 && rect.height > 3;
    };
    const visibleIn = (element, container) => {
      if (!rendered(element)) return false;
      return !container || container.contains(element);
    };
    const idFor = element => {
      let id = ids.get(element);
      if (!id) { id = nextId++; ids.set(element, id); }
      refs.set(id, element);
      return id;
    };
    const item = (element, kind, label, clickable = true) => ({
      id: clickable && element ? idFor(element) : 0,
      kind,
      label: clean(label).slice(0, 140)
    });
    const firstText = (root, selectors) => {
      if (!root) return '';
      for (const selector of selectors) {
        const node = root.querySelector(selector);
        if (node) {
          const value = clean(node.getAttribute('title') || node.getAttribute('aria-label') ||
            node.innerText || node.textContent || node.getAttribute('alt') || '');)VGCK_0"
    LR"VGCK_20(          if (value) return value;
        }
      }
      return '';
    };
    const actionLabel = (element, index, side) => {
      const direct = clean(element.getAttribute('aria-label') || element.getAttribute('title') ||
        element.getAttribute('data-name') || element.innerText || element.textContent || '');
      if (direct) {
        const folded = direct.toLowerCase();
        if (['content', '商城活動', '小遊戲'].includes(folded)) return '';
        return direct;
      }
      const classes = String(element.className || '');
      if (classes.includes('client-download-tag')) return '下載客戶端';
      if (classes.includes('show-menu-btn')) return '伺服器選單';
      if (classes.includes('search-channel-icon')) return '搜尋頻道';
      if (classes.includes('invote-btn')) return '邀請成員';
      if (classes.includes('collect-icon')) return '訊息中心';
      if (classes.includes('team-entry')) return '組隊工具';
      if (classes.includes('title-icon-wrapper')) return '';
      if (classes.includes('title-bar-icon-search') || classes.includes('IconNavigationsearch')) return '搜尋';
      if (classes.includes('notify-icon')) return '通知';
      if (classes.includes('IconNavigationpinned')) return '已釘選';
      if (classes.includes('active')) return '成員列表';
      if (side) return '側邊工具 ' + (index + 1);
      return ['下載客戶端', '訊息中心', '組隊工具', '搜尋', '幫助'][index] || ('操作 ' + (index + 1));
    };
    const itemWire = items => items.map(x => x.id + ',' + x.kind + ',' + enc(x.label)).join('|');
    const messageWire = items => items.map(x => x.id + ',' + x.kind + ',' + enc(x.author) + ',' +
      enc(x.time) + ',' + enc(x.body)).join('|');

    const publish = () => {
)VGCK_20"
    LR"VGCK_21(      if (!document.body || !window.chrome || !window.chrome.webview) return;
      for (const [id, element] of refs) {
        if (!element || !element.isConnected) refs.delete(id);
      }

      const guild = firstText(document, ['.current-guild-name', '.guild-name', '.server-name']);
      const routeMatch = location.pathname.match(/\/app\/channels\/(\d+)\/(\d+)/);
      const chatRoot = document.querySelector('.guild-chat');
      const routeMatchesChat = !!(routeMatch && chatRoot &&
        chatRoot.getAttribute('data-guild-id') === routeMatch[1] &&
        chatRoot.getAttribute('data-channel-id') === routeMatch[2]);
      // Wait for KOOK's SPA to render the target channel before publishing chat data.
      // If its DOM contract changed, publish a safe shell-only snapshot after 8 seconds
      // rather than leaving the native loading cover up forever or showing stale messages.
      if (routeMatch && !routeMatchesChat) {
        if (!routeMismatchSince) routeMismatchSince = Date.now();
        if (Date.now() - routeMismatchSince < 8000) return;
      } else routeMismatchSince = 0;
      const channelDataReady = !routeMatch || routeMatchesChat;
      const channel = routeMatchesChat
        ? (firstText(document, ['.room-header .room-title', '.room-title']) || '聊天') : '';
      const title = document.title || 'KOOK';

      // Far-left server rail. Some icon-only server tiles have no accessible text;
      // use stable neutral labels rather than dumping decorative child markup.
      const servers = [];
      const serverNodes = Array.from(document.querySelectorAll('#app-left-nav .menu-icon-item')).filter(visible);
      serverNodes.slice(0, 30).forEach((element, index) => {
        const image = element.querySelector('img');
        const elementId = element.id || '';
        let label = clean(element.getAttribute('aria-label') || element.getAttribute('title') ||
          (image && (image.getAttribute('alt') || image.getAttribute('title'))) || '');
        if (elementId === 'icon-server-add') label = '新增伺服器';
 )VGCK_21"
    LR"VGCK_2(       else if (elementId === 'icon-app-download') label = '下載客戶端';
        else if (element.classList.contains('active')) label = guild || label || '目前伺服器';
        if (!label) label = '伺服器 ' + (index + 1);
        if (elementId.startsWith('kaihei-menu-') && !element.classList.contains('active'))
          label = '伺服器 · ' + label;
        servers.push(item(element, elementId === 'icon-server-add' || elementId === 'icon-app-download' ? 'A' : 'S', label, true));
      });

      // Left channel pane: group headings, channels and voice-channel participants
      // are deliberately separate records, never parent + descendant text dumps.
      const channels = [];
      const channelRoot = document.querySelector('#channel-list-container');
      if (channelRoot) {
        const nodes = Array.from(channelRoot.querySelectorAll(
          '.channel-group, .channel-item[data-channelid], .user-item__container'));
        for (const element of nodes) {
          if (!rendered(element)) continue;
          if (element.matches('.channel-group')) {
            const label = firstText(element, ['.group-titles .group-name', '.group-titles', '.channel-group-title']) || clean(element.innerText || '');
            if (label) channels.push(item(element, 'G', '▾ ' + label, true));
          } else if (element.matches('.channel-item[data-channelid]')) {
            const titleNode = element.querySelector('.channel-info-title-left .text, .channel-info .text');
            let label = clean(titleNode && (titleNode.getAttribute('title') || titleNode.innerText || titleNode.textContent) || '');
            if (!label) label = clean(element.getAttribute('aria-label') || element.textContent || '');
            if (!label) continue;
            const count = firstText(element, ['.len-text']);
            const type = element.classList.contains('type-audio') ? 'V' : 'C';
            const active = element.classList.contains('active') || element.getAttribute('aria-current') === 'true';
            label = (type === 'V' ? '♫ ' : '# ') + label + (count ? '  ' + count : '') +
              (active ? '  ✓' : '');
            channels.push(item(element, type, label, true));
          } else if (element.matches('.user-item__container')) {
            const label = firstText(element, ['.user-item__name-wrapper', '.user-name-text']) || clean(element.textContent || '');
            if (label) channels.push(item(element, 'P', '    · ' + label, true));
          }
          if (channels.length >= 120) break;
        }
      }

      // Right member pane: preserve group separators and one row per member.
      const members = [];
      const memberRoot = document.querySelector('.user-list-container');
      if (memberRoot) {
        for (const group of Array.from(memberRoot.querySelectorAll(':scope > .list-item'))) {
          if (!rendered(gr)VGCK_2"
    LR"VGCK_22(oup)) continue;
          const heading = firstText(group, ['.user-list-group-title']);
          if (heading) members.push(item(null, 'G', '— ' + heading, false));
          for (const user of Array.from(group.querySelectorAll(':scope > .user-item'))) {
            if (!rendered(user)) continue;
            let name = firstText(user, ['.user-name-text', '.user-name-top', '.user-name']);
            if (!name) name = clean(user.textContent || '');
            const game = firstText(user, ['.game-name-text', '.user-game-name']);
            if (name) members.push(item(user, 'M', '  ' + name + (game ? '  ·  ' + game : ''), true));
            if (members.length >= 100) break;
          }
          if (members.length >= 100) break;
        }
      }

      // Main/header and side rail operations: use only the specific visible
      // controls exposed in this KOOK snapshot, with human-readable native labels.
      const headerActions = [];
      const actionSeen = new Set();
      const addAction = (element, label) => {
        if (!element || !visible(element) || actionSeen.has(element) || !label || /^content$/i.test(label) || label.includes('商城活動') || label.includes('小遊戲')) return;
        actionSeen.add(element);
        headerActions.push(item(element, 'A', label, true));
      };
      const topNodes = Array.from(document.querySelectorAll('.win-title-bar-icon-group > *')).filter(visible);
      topNodes.forEach((element, index) => addAction(element, actionLabel(element, index, false)));
)VGCK_22"
    LR"VGCK_23(      const sideNodes = Array.from(document.querySelectorAll('.room-content-slidebar .icon')).filter(visible);
      sideNodes.forEach((element, index) => addAction(element, actionLabel(element, index, true)));
      const guildControls = Array.from(document.querySelectorAll(
        '.server-left-top .show-menu-btn, .server-left-top .search-channel-icon, #channel-list-container .ctrl-btn'))
        .filter(visible);
      guildControls.forEach((element, index) => {
        const channelItem = element.closest('.channel-item');
        const channelName = channelItem
          ? firstText(channelItem, ['.channel-info-title-left .text', '.channel-info .text']) : '';
        const label = channelItem && channelName ? '邀請至「' + channelName + '」' :
          actionLabel(element, index, false) || ('伺服器操作 ' + (index + 1));
        addAction(element, label);
      });
      const headerButtons = Array.from(document.querySelectorAll(
        '.room-header button,.room-header [role="button"], .team-summary__open')) .filter(visible);
      headerButtons.forEach((element, index) => addAction(element,
        element.matches('.team-summary__open') ? '組隊招募工具' :
          (actionLabel(element, index, false) || ('頻道操作 ' + (index + 1)))));
      headerActions.splice(60);

      // Composer tools are mapped by exact selectors, not by every button on the page.
      const com)VGCK_23"
    LR"VGCK_4(poserActions = [];
      const addComposer = (selector, label) => {
        const element = document.querySelector(selector);
        if (element && visible(element) && !composerActions.some(x => refs.get(x.id) === element))
          composerActions.push(item(element, 'A', label, true));
      };
      addComposer('.room-bottom-send-ctrl .emoji-btn', '表情');
      addComposer('.room-bottom-send-ctrl .upload-img-btn', '上傳檔案');
      addComposer('.room-bottom-send-ctrl .voice-message-recording-button', '錄製語音');
            addComposer('.room-bottom-send-ctrl .send-ctrl-right .send-ctrl-btn', '更多輸入工具');
      addComposer('.audio-channel-box .input-mode-button', '切換語音輸入模式');
            addComposer('.audio-channel-box .audio-controller-icos [role="button"][aria-label="麦克风"]', '麥克風');
      addComposer('.audio-channel-box .audio-controller-icos [role="button"][aria-label="耳机"]', '耳機');

      // Parse each direct KOOK message row into structured native fields. Never
      // read the whole message container or its parent: that duplicates nested
      // quote/card text and was the cause of the previous giant text dump.
      const textWithoutUiNoise = node => {
        if (!node) return '';
        const clone = node.cloneNode(true);
        clone.querySelectorAll('.msg-time, .show-all, .poke-msg-ctrls, svg, [aria-hidden="true"]')
)VGCK_4"
    LR"VGCK_12(          .forEach(part => part.remove());
        clone.querySelectorAll('img').forEach(image => {
          const alt = clean(image.getAttribute('alt') || image.getAttribute('title') || '');
          const replacement = document.createTextNode(alt ? ' ' + alt + ' ' : ' ');
          image.replaceWith(replacement);
        });
        return cleanMessage(clone.innerText || clone.textContent || '');
      };
      const cardSummary = node => {
        const title = firstText(node, [
          '.new-invite-link-model .title', '.kui-title', '.website-title',
          '.invite-guild-name-wrapper', '.card-title', '.title'
        ]);
        const description = firstText(node, [
          '.website-description', '.member-info', '.card-description', '.description',
          '.kui-section .markdown-preview', '.section-content .markdown-preview'
        ]);
        const parts = [];
        if (title) parts.push(title);
        if (description && description !== title) parts.push(description);
        const imageCount = node.querySelectorAll('.kui-image, .sizeable-image-wrapper img, img').length;
        if (!parts.length && imageCount) parts.push('圖片／附件卡片');
        if (imageCount) parts.push('含 ' + imageCount + ' 張圖片');
        return parts.join(' — ') || textWithoutUiNoise(node).slice(0, 180);
      };
      const messageBody = content => {
        if (!content) return '';
        const pieces = [];
        for (const child of Array.from(content.children)) {
          if (child.)VGCK_12"
    LR"VGCK_5(matches('.msg-time, .poke-msg-ctrls, .show-all')) continue;
          if (child.matches('.quote-message-wrapper')) {
            const quote = child.querySelector('.quote-message') || child;
            const quoteName = firstText(quote, ['.quote-username']);
            const quoteBody = firstText(quote, ['.markdown-preview.line', '.text-line1']) || textWithoutUiNoise(quote);
            const summary = [quoteName, quoteBody].filter(Boolean).join('：');
            if (summary) pieces.push('引用：' + summary);
          } else if (child.matches('.url-parse-container, .card-message-preview')) {
            const summary = cardSummary(child);
            if (summary) pieces.push('連結／卡片：' + summary);
          } else if (child.matches('.flex')) {
            const summary = firstText(child, ['.prop-msg-text']) || textWithoutUiNoise(child);
            if (summary) pieces.push(summary);
          } else if (child.matches('.markdown-preview, .content-html')) {
            let summary = textWithoutUiNoise(child);
            if (!summary && child.classList.contains('only-emoji')) summary = '[表情訊息]';
            if (!summary && child.querySelector('img')) summary = '[圖片／表情]';
            if (summary) pieces.push(summary);
          } else {
            const summary = textWithoutUiNoise(child);
            if (summary) pieces.push(summary);
          }
        }
        const unique = [];
        for (const piece of pieces) {
          const value = cleanMessage(piece);
          if (value && unique[unique.length - 1] !== value) unique.push(value);
        }
        return unique.join('\n');
      };
      const messages = [];
      let previousAuthor = '';
      const messageBox = channelDataReady ? document.querySelector('.text-message-box') : null;
      if (messageBox) {
        const children = Array.from(messageBox.children).filter(element =>
          element.matches('.text-message-item, .notify-tip-message-item'));
        for (const element of children) {
          if (!visibleIn(element, messageBox)) continue;
          if (element.matches('.notify-tip-message-item')) {
            const date = firstText(element, ['.text']) || clean(element.innerText || element.textContent || '');
            if (date) messages.push({ id: 0, kind: 'D', author: date.slice(0, 80), time: '', body: '' });
            previousAuthor = '';
            continue;
          }
          const right = element.querySelector('.message-right');
          if (!right) continue;
          const ownAuthor = firstText(right, ['.infos .username', '.infos .user-name-info .username']);
          const time = firstText(right, ['.infos .msg-time', '.msg-time']);
          const grouped = element.classList.contains('is-group') && !!previousAuthor;)VGCK_5"
    LR"VGCK_6(
          const author = ownAuthor || (grouped ? previousAuthor : '');
          if (ownAuthor) previousAuthor = ownAuthor;
          else if (!grouped) previousAuthor = '';
          const content = right.querySelector(':scope > .content') || right.querySelector('.content');
          const body = messageBody(content);
          if (!body && !author) continue;
          const kind = grouped ? 'G' : (author ? 'M' : 'S');
          const chars = Array.from(body);
          const clippedBody = chars.slice(0, 520).join('') + (chars.length > 520 ? '…' : '');
          messages.push({ id: idFor(element), kind, author: author.slice(0, 120),
            time: grouped ? '' : time.slice(0, 80), body: clippedBody });
        }
      }
      const recentMessages = messages.slice(-40);

      const composer = channelDataReady ? (document.querySelector('.room-bottom-send-ctrl .slate-editor[contenteditable="true"]') ||
        document.querySelector('.room-bottom-send-ctrl [role="textbox"][contenteditable="true"]')) : null;
      const composerId = composer && visible(composer) ? idFor(composer) : 0;
      const placeholder = document.querySelector('.room-bottom-send-ctrl .editor-placeholder');
      const composerHint = composerId
        ? (firstText(placeholder, ['.editor-placeholder']) || clean(placeholder && placeholder.textContent) ||
          composer.getAttribute('aria-label') || '輸入訊息')
        : '目前頁面尚未提供可辨識的訊息輸入框';
      const composerValue = composerId
        ? String(composer.innerText || composer.textContent || '').replace(/[\ufeff\u200b]/g, '').replace(/\u00a0/g, ' ').slice(0, 5000)
        : '';

      const payload = [
        'P', enc(title), enc(location.href), enc(guild), enc(channel),
        itemWire(servers), itemWire(channels), itemWire(members),
        itemWire(headerActions), itemWire(composerActions), messageWire(recentMessages),
        String(composerId), enc(composerHint), enc(composerValue)
      ].join('\t');
      if (payload.length > 120000) return;
      if (payload !== lastPayload) {
        lastPayload = payload;
        window.chrome.webview.postMessage(payload);
      }
    };

    const click = id => {
      const element = refs.get(Number(id));
      if (!element || !element.isConnected || !visible(element) || typeof element.click !== 'function') return false;
      element.click();
      return true;
    };
    const setDraft = (id, text) => {
      const element = refs.get(Number(id));
      if (!element || !element.isConnected || !visible(element) || typeof text !== 'string' || text.length > 5000) return false;
      element.focus();
      if (element.isContentEditable) {
        try {
          document.execCommand('selectAll', false, null);
   )VGCK_6"
    LR"VGCK_7(       if (!document.execCommand('insertText', false, text)) element.textContent = text;
        } catch (_) { element.textContent = text; }
      } else {
        const proto = element.tagName === 'TEXTAREA' ? HTMLTextAreaElement.prototype : HTMLInputElement.prototype;
        const setter = Object.getOwnPropertyDescriptor(proto, 'value');
        if (setter && setter.set) setter.set.call(element, text);
        else element.value = text;
      }
      try { element.dispatchEvent(new InputEvent('input', { bubbles: true, inputType: 'insertText', data: text })); }
      catch (_) { element.dispatchEvent(new Event('input', { bubbles: true })); }
      return true;
    };
    const send = (id, text) => {
      if (!setDraft(id, text)) return false;
      const element = refs.get(Number(id));
      element.focus();
      // Prefer KOOK's actual send button. Slate/IME builds may ignore synthetic
      // Enter events, while the visible send control follows the app's own handler.
      const root = element.closest('.room-bottom-send-ctrl') || document;
      const before = cleanMessage(element.innerText || element.textContent || '');
      const sendButton = root.querySelector(
        '.send-btn:not([disabled]), .send-button:not([disabled]), .send-ctrl-send:not([disabled]), [data-action="send"]:not([disabled])');
      if (sendButton && visible(sendButton) && !sendButton.getAttribute('aria-disabled')) {
        sendButton.click();
      } else {
        const eventOptions = { key: 'Enter', code: 'Enter', keyCode: 13, which: 13, bubbles: true, cancelable: true };
        element.dispatchEvent(new KeyboardEvent('keydown', eventOptions));
        element.dispatchEvent(new KeyboardEvent('keyup', eventOptions));
      }
      window.setTimeout(() => {
        const after = cleanMessage(element.innerText || element.textContent || '');
        try { window.chrome.webview.postMessage(after !== before ? 'VRC_GCK_SEND_OK' : 'VRC_GCK_SEND_FAIL'); }
        catch (_) {}
      }, 700);
      return true;
    };
    window.__vrcClassicGckBridge = { ready: true, click, setDraft, send, publish };
    window.chrome.webview.postMessage('VRC_GCK_READY');
    publish();
    )VGCK_7"
    LR"VGCK_24(    const schedule = () => {
      if (timer) return;
      timer = window.setTimeout(() => { timer = 0; publish(); }, 220);
    };
    try {
      const observer = new MutationObserver(schedule);
      observer.observe(document.documentElement, { subtree: true, childList: true, characterData: true, attributes: true });
    } catch (_) {}
    const routeChanged = () => {
      const nextRoute = location.href;
      if (nextRoute === lastRoute) { schedule(); return; }
      lastRoute = nextRoute;
      try { window.chrome.webview.postMessage('VRC_GCK_NAV'); } catch (_) {}
      schedule();
    };
    try {
      const originalPushState = history.pushState;
      const originalReplaceState = history.replaceState;
      history.pushState = function() {
        const result = originalPushState.apply(this, arguments);
        routeChanged();
        return result;
      };
      history.replaceState = function() {
        const result = originalReplaceState.apply(this, arguments);
        routeChanged();
        return result;
      };
    } catch (_) {}
    window.addEventListener('hashchange', routeChanged, true);
    window.addEventListener('popstate', routeChanged, true);
    window.setInterval(publish, 1500);
    window.setTimeout(publish, 300);
  } catch (_) {}
})();
)VGCK_24";

std::wstring makeJavaScriptStringLiteral(const std::wstring& value) {
    std::wstring result = L"\"";
    for (wchar_t ch : value) {
        switch (ch) {
        case L'\\': result += L"\\\\"; break;
        case L'"': result += L"\\\""; break;
        case L'\r': result += L"\\r"; break;
        case L'\n': result += L"\\n"; break;
        case L'\t': result += L"\\t"; break;
        default:
            if (ch < 0x20) {
                wchar_t buffer[7]{};
                swprintf_s(buffer, L"\\u%04X", static_cast<unsigned int>(ch));
                result += buffer;
            } else {
                result.push_back(ch);
            }
            break;
        }
    }
    result.push_back(L'"');
    return result;
}

void executeBridgeClick(const std::shared_ptr<GCKState>& state, std::uint32_t id) {
    if (!state || state->closing || !state->webView || id == 0) return;
    const std::wstring script = L"window.__vrcClassicGckBridge&&window.__vrcClassicGckBridge.click(" +
        std::to_wstring(id) + L");";
    state->webView->ExecuteScript(script.c_str(),
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [](HRESULT, LPCWSTR) -> HRESULT { return S_OK; }).Get());
}

void executeBridgeSetDraft(const std::shared_ptr<GCKState>& state,
    std::uint32_t id, const std::wstring& text) {
    if (!state || state->closing || !state->webView || id == 0) return;
    const std::wstring script = L"window.__vrcClassicGckBridge&&window.__vrcClassicGckBridge.setDraft(" +
        std::to_wstring(id) + L"," + makeJavaScriptStringLiteral(text) + L");";
    state->webView->ExecuteScript(script.c_str(),
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [](HRESULT, LPCWSTR) -> HRESULT { return S_OK; }).Get());
}

void executeBridgeSend(const std::shared_ptr<GCKState>& state,
    std::uint32_t id, const std::wstring& text) {
    if (!state || state->closing || !state->webView || id == 0 || text.empty()) return;
    const std::wstring script = L"window.__vrcClassicGckBridge&&window.__vrcClassicGckBridge.send(" +
        std::to_wstring(id) + L"," + makeJavaScriptStringLiteral(text) + L");";
    state->webView->ExecuteScript(script.c_str(),
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [state](HRESULT result, LPCWSTR resultJson) -> HRESULT {
                if (state->closing) return S_OK;
                if (FAILED(result) || !resultJson || wcscmp(resultJson, L"true") != 0) {
                    setStatus(state, L"傳送失敗");
                    return S_OK;
                }
                setStatus(state, L"傳送中…");
                return S_OK;
            }).Get());
}

void updateNativePanelVisibility(const std::shared_ptr<GCKState>& state) {
    if (!state || !state->nativePanel || !state->hwnd) return;
    const bool show = state->nativeProjectionMode && state->nativeProjectionControlsAvailable;
    if (show) {
        RECT client{};
        GetClientRect(state->hwnd, &client);
        const int width = (std::max)(0L, client.right);
        const int height = (std::max)(0L, client.bottom);
        SetWindowPos(state->nativePanel, HWND_TOP, 0,
            static_cast<int>(kGckToolbarHeight), width,
            (std::max)(0, height - static_cast<int>(kGckToolbarHeight)),
            SWP_SHOWWINDOW | SWP_NOACTIVATE);
        if (!state->nativeProjectionReady) {
            // Keep the native HWND in front of WebView2 while the SPA route is
            // loading. Never hide the cover just because the DOM snapshot is
            // temporarily incomplete; otherwise the raw WebApp flashes through.
            for (HWND child = GetWindow(state->nativePanel, GW_CHILD); child;
                child = GetWindow(child, GW_HWNDNEXT)) {
                if (child != state->nativeLoadingLabel) ShowWindow(child, SW_HIDE);
            }
            if (state->nativeLoadingLabel) {
                SetWindowTextW(state->nativeLoadingLabel,
                    state->nativeReadyTimedOut ? L"同步失敗" : L"載入中…");
                MoveWindow(state->nativeLoadingLabel, 0, 0, width,
                    (std::max)(0, height - static_cast<int>(kGckToolbarHeight)), TRUE);
                ShowWindow(state->nativeLoadingLabel, SW_SHOW);
            }
        } else {
            if (state->nativeLoadingLabel) ShowWindow(state->nativeLoadingLabel, SW_HIDE);
            layoutNativeProjectionControls(state, width, height);
        }
    } else {
        ShowWindow(state->nativePanel, SW_HIDE);
    }
    if (state->presentationModeButton) {
        const wchar_t* label = state->nativeProjectionMode
            ? L"WebApp 直出" : L"Win32 原生UI";
        SetWindowTextW(state->presentationModeButton, label);
    }
}
void updateNativeProjection(const std::shared_ptr<GCKState>& state,
    const std::wstring& payload) {
    if (!state || state->closing) return;
    VRCClassicGCKBridge::Snapshot snapshot;
    if (!VRCClassicGCKBridge::parseSnapshot(payload, snapshot)) return;

    const auto previousServers = state->nativeServerItems;
    const auto previousChannels = state->nativeChannelItems;
    const auto previousMembers = state->nativeMemberItems;
    const std::uint32_t previousComposerId = state->composerElementId;

    state->nativeServerItems = std::move(snapshot.servers);
    state->nativeChannelItems = std::move(snapshot.channels);
    state->nativeMemberItems = std::move(snapshot.members);
    state->nativeActionItems = std::move(snapshot.headerActions);
    state->nativeComposerActionItems = std::move(snapshot.composerActions);
    state->composerElementId = snapshot.composerId;

    // Channel snapshots are gated in JavaScript until the route IDs match.
    // Any successfully parsed snapshot is a reliable readiness signal; requiring
    // a non-empty title could leave valid routes stuck behind the loading cover.
    state->nativeProjectionReady = state->bridgeReady;
    if (state->nativeProjectionReady) {
        state->nativeReadyTimedOut = false;
        if (state->hwnd) KillTimer(state->hwnd, kGckBridgeReadinessTimer);
    }

    refreshNativeList(state->nativeServerList, previousServers, state->nativeServerItems);
    refreshNativeList(state->nativeNavList, previousChannels, state->nativeChannelItems);
    refreshNativeList(state->nativeMemberList, previousMembers, state->nativeMemberItems);
    updateNativeActionRow(state->nativeActionItems, state->nativeActionButtons,
        state->nativeActionButtonElementIds, state->nativeActionMoreButton,
        state->nativeActionVisibleCount);
    updateNativeActionRow(state->nativeComposerActionItems, state->nativeComposerActionButtons,
        state->nativeComposerActionButtonElementIds, state->nativeComposerActionMoreButton,
        state->nativeComposerActionVisibleCount);
    refreshNativeMessages(state, snapshot.messages);

    if (state->nativeGuildLabel) {
        const std::wstring label = snapshot.guild.empty() ? L"伺服器／私訊" : snapshot.guild;
        SetWindowTextW(state->nativeGuildLabel, label.c_str());
    }
    if (state->nativeChannelTitle) {
        const std::wstring title = snapshot.channel.empty() ? L"KOOK 聊天" : snapshot.channel;
        SetWindowTextW(state->nativeChannelTitle, title.c_str());
    }
    if (state->nativeMemberLabel) {
        std::size_t count = 0;
        for (const auto& member : state->nativeMemberItems) if (member.kind != L'G') ++count;
        const std::wstring label = L"成員（" + std::to_wstring(count) + L"）";
        SetWindowTextW(state->nativeMemberLabel, label.c_str());
    }

    state->composerHint = snapshot.composerHint;
    if (state->nativeComposerEdit) {
        EnableWindow(state->nativeComposerEdit, snapshot.composerId ? TRUE : FALSE);
        const bool composerChanged = previousComposerId != snapshot.composerId;
        const bool nativeComposerHasFocus = GetFocus() == state->nativeComposerEdit;
        if (composerChanged || (!nativeComposerHasFocus &&
            state->nativeComposerSnapshot != snapshot.composerValue)) {
            state->nativeComposerUpdateInProgress = true;
            SetWindowTextW(state->nativeComposerEdit, snapshot.composerValue.c_str());
            state->nativeComposerUpdateInProgress = false;
        }
        state->nativeComposerSnapshot = snapshot.composerValue;
        SendMessageW(state->nativeComposerEdit, EM_SETCUEBANNER, TRUE,
            reinterpret_cast<LPARAM>(state->composerHint.c_str()));
    }
    if (state->nativeSendButton)
        EnableWindow(state->nativeSendButton, snapshot.composerId ? TRUE : FALSE);

    bool hasClickableChannel = false;
    for (const auto& item : state->nativeChannelItems)
        if (item.id != 0) { hasClickableChannel = true; break; }
    if (state->nativeNavOpenButton)
        EnableWindow(state->nativeNavOpenButton, hasClickableChannel ? TRUE : FALSE);

    updateNativePanelVisibility(state);

    if (state->statusLabel) {
        const std::wstring status = snapshot.channel.empty() ?
            (snapshot.guild.empty() ? L"KOOK" : snapshot.guild) : snapshot.channel;
        SetWindowTextW(state->statusLabel, status.c_str());
    }
}

void installGckDomBridge(const std::shared_ptr<GCKState>& state) {
    if (!state || state->closing || !state->webView) return;
    LPWSTR source = nullptr;
    const HRESULT sourceResult = state->webView->get_Source(&source);
    if (FAILED(sourceResult) || !source || !isOfficialKookPageUrl(source)) {
        if (source) CoTaskMemFree(source);
        return;
    }
    CoTaskMemFree(source);
    state->webView->ExecuteScript(kGckDomBridgeScript,
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [state](HRESULT result, LPCWSTR) -> HRESULT {
                if (state->closing) return S_OK;
                if (FAILED(result))
                    setStatus(state, L"同步初始化失敗");
                return S_OK;
            }).Get());
}

void updateWebViewBounds(const std::shared_ptr<GCKState>& state);

void setNativeProjectionMode(const std::shared_ptr<GCKState>& state, bool enabled) {
    if (!state || state->closing) return;
    state->nativeProjectionMode = enabled;
    saveNativeProjectionMode(enabled);
    updateNativePanelVisibility(state);
    if (state->controller) {
        state->controller->put_IsVisible(TRUE);
        updateWebViewBounds(state);
        if (!enabled) {
            const HWND focused = GetFocus();
            if (focused && state->nativePanel && IsChild(state->nativePanel, focused))
                state->controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        }
    }
    if (state->statusLabel) setStatus(state, enabled ? L"原生介面" : L"WebApp");
}


HRESULT handlePermissionRequest(const std::shared_ptr<GCKState>& state,
    ICoreWebView2PermissionRequestedEventArgs* args) {
    if (!args) return S_OK;
    COREWEBVIEW2_PERMISSION_KIND kind = COREWEBVIEW2_PERMISSION_KIND_UNKNOWN_PERMISSION;
    BOOL userInitiated = FALSE;
    LPWSTR uri = nullptr;
    const HRESULT uriResult = args->get_Uri(&uri);
    const HRESULT kindResult = args->get_PermissionKind(&kind);
    const HRESULT gestureResult = args->get_IsUserInitiated(&userInitiated);
    const wchar_t* name = SUCCEEDED(kindResult) ? permissionName(kind) : nullptr;
    const bool officialOrigin = SUCCEEDED(uriResult) && isOfficialKookOrigin(uri);

    if (!state || state->closing || !state->hwnd || !IsWindow(state->hwnd) ||
        !officialOrigin || FAILED(kindResult) || !name) {
        args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
        if (uri) CoTaskMemFree(uri);
        return S_OK;
    }

    // On Runtime builds that support PermissionRequestedEventArgs3, keep the
    // profile from caching decisions so GC settings remain the source of truth.
    // QueryInterface is optional for the legacy Fixed Runtime 109 path.
    ComPtr<ICoreWebView2PermissionRequestedEventArgs3> extendedArgs;
    if (SUCCEEDED(args->QueryInterface(IID_PPV_ARGS(&extendedArgs))) && extendedArgs)
        extendedArgs->put_SavesInProfile(FALSE);

    // The microphone policy is persistent in GC settings and applies only to
    // the official KOOK HTTPS origin. It deliberately supersedes the transient
    // user-gesture flag when the user explicitly selected Always Allow/Deny.
    if (kind == COREWEBVIEW2_PERMISSION_KIND_MICROPHONE) {
        const int policy = VRCClassicGC_GetGCKMicrophonePermission();
        if (policy == 1) {
            args->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW);
            setStatus(state, L"麥克風已允許");
            if (uri) CoTaskMemFree(uri);
            return S_OK;
        }
        if (policy == 2) {
            args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
            setStatus(state, L"麥克風已拒絕");
            if (uri) CoTaskMemFree(uri);
            return S_OK;
        }
    }

    // Ask every time is the default. Camera/notifications also remain
    // per-request and require a user gesture; no non-official origin is granted.
    if (FAILED(gestureResult) || !userInitiated) {
        args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
        if (uri) CoTaskMemFree(uri);
        return S_OK;
    }

    std::wstring prompt = L"KOOK 官方 WebApp 正在要求使用：";
    prompt += name;
    prompt += L"\n\n來源：";
    prompt += uri ? uri : L"https://www.kookapp.cn";
    prompt += L"\n\n僅在你正在使用 KOOK 對應功能時才允許。\n允許這次官方 KOOK 權限請求嗎？";
    const HWND owner = GetAncestor(state->hwnd, GA_ROOT);
    const int answer = MessageBoxW(owner ? owner : state->hwnd, prompt.c_str(),
        L"VRC Classic — KOOK 網頁權限", MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND);
    args->put_State(answer == IDYES
        ? COREWEBVIEW2_PERMISSION_STATE_ALLOW
        : COREWEBVIEW2_PERMISSION_STATE_DENY);
    if (uri) CoTaskMemFree(uri);
    return S_OK;
}
void updateNavigationButtons(const std::shared_ptr<GCKState>& state) {
    if (!state || state->closing || !state->webView) return;
    BOOL canGoBack = FALSE;
    BOOL canGoForward = FALSE;
    state->webView->get_CanGoBack(&canGoBack);
    state->webView->get_CanGoForward(&canGoForward);
    if (state->backButton) EnableWindow(state->backButton, canGoBack ? TRUE : FALSE);
    if (state->forwardButton) EnableWindow(state->forwardButton, canGoForward ? TRUE : FALSE);
    if (state->reloadButton) EnableWindow(state->reloadButton, TRUE);
}

void updateWebViewBounds(const std::shared_ptr<GCKState>& state) {
    if (!state || state->closing || !state->controller || !state->hwnd) return;
    RECT client{};
    GetClientRect(state->hwnd, &client);
    RECT bounds{};
    bounds.left = 0;
    bounds.top = static_cast<LONG>(kGckToolbarHeight);
    bounds.right = (std::max)(0L, client.right);
    bounds.bottom = (std::max)(bounds.top, client.bottom);
    state->controller->put_Bounds(bounds);
    // Keep the real WebApp at the full viewport size and visible so its SPA,
    // media and realtime connection continue to run. The opaque native panel
    // is a sibling HWND above it in projection mode.
    state->controller->put_IsVisible(TRUE);
    updateNativePanelVisibility(state);
}

#endif // GC_GCK_WEBVIEW2

void openWebView2OfficialDownloadPage(const std::shared_ptr<GCKState>& state) {
    if (!state || state->closing) return;
#ifdef GC_GCK_WEBVIEW2
    if (state->legacyFixedRuntimeMode) {
        const std::wstring folder = getGckManualRuntimeRoot();
        if (folder.empty()) {
            setStatus(state, L"無法建立手動 Runtime 目錄；請確認 LOCALAPPDATA 可寫入。");
            return;
        }
        const HINSTANCE result = ShellExecuteW(nullptr, L"open", folder.c_str(),
            nullptr, nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR>(result) <= 32) {
            setStatus(state, L"無法開啟手動 Runtime 目錄：" + folder);
        } else {
            setStatus(state, L"已開啟 Runtime 目錄。請將 x64 固定版 Runtime 109 CAB 以 expand 完整解壓到此處，再按「重新檢查」。");
        }
        return;
    }
#endif
    const HINSTANCE result = ShellExecuteW(nullptr, L"open", kWebView2OfficialDownloadUrl,
        nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(result) <= 32) {
        setStatus(state, L"無法開啟 Microsoft 官方 WebView2 下載頁；請手動前往 developer.microsoft.com/microsoft-edge/webview2。 ");
    } else {
#ifdef GC_GCK_WEBVIEW2
        setStatus(state, L"已開啟 Microsoft 官方 WebView2 Runtime 下載頁。安裝完成後，請回到此處按「重新檢查」。");
#else
        setStatus(state, L"已開啟 Microsoft 官方 WebView2 下載頁。注意：此診斷建置未包含 WebView2 SDK；即使安裝 Runtime，仍須以 GC_K_USE_WEBVIEW2=true 重新建置。");
#endif
    }
}

#ifdef GC_GCK_WEBVIEW2
void startWebView2(const std::shared_ptr<GCKState>& state) {
    if (!state || state->closing || state->initializationInProgress || state->controller || state->webView)
        return;

    state->fixedRuntimeFolder.clear();
    state->legacyFixedRuntimeMode = isLegacyWebView2OperatingSystem();
    if (state->legacyFixedRuntimeMode) {
        if (state->getWebView2Button) SetWindowTextW(state->getWebView2Button, L"Runtime 資料夾");
        std::wstring runtimeVersion;
        std::wstring failureReason;
        if (!findManualWin7FixedRuntime(state->fixedRuntimeFolder, runtimeVersion, failureReason)) {
            showWebViewFailure(state, failureReason.c_str(), S_OK, true, true);
            return;
        }
        setStatus(state, L"找到手動 WebView2 Fixed Runtime " + runtimeVersion +
            L"（x64）。正在使用獨立 Runtime 啟動 KOOK 官方 WebApp…");
    } else if (!isWebView2OperatingSystem()) {
        showWebViewFailure(state,
            L"目前 Windows 不在此版本 WebView2 SDK 的支援範圍內。",
            S_OK, true, false);
        return;
    } else {
        if (state->getWebView2Button) SetWindowTextW(state->getWebView2Button, L"取得 WebView2");
    }

    if (!state->comInitialized) {
        const HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(comResult)) {
            showWebViewFailure(state,
                L"無法在主視窗執行緒初始化 WebView2 所需的 COM STA。 ", comResult);
            return;
        }
        state->comInitialized = true; // S_OK and S_FALSE both require CoUninitialize.
    }
    state->initializationInProgress = true;

    const std::wstring userDataPath = getGckUserDataPath();
    if (userDataPath.empty()) {
        showWebViewFailure(state, L"無法建立 KOOK WebView2 個人資料目錄。 ",
            HRESULT_FROM_WIN32(GetLastError()));
        return;
    }

    setStatus(state, L"啟動中…");
    state->getWebView2Visible = false;
    state->retryWebView2Visible = true;
    if (state->getWebView2Button) ShowWindow(state->getWebView2Button, SW_HIDE);
    if (state->retryWebView2Button) {
        EnableWindow(state->retryWebView2Button, FALSE);
        ShowWindow(state->retryWebView2Button, SW_SHOW);
    }
    RECT toolbarClient{};
    if (state->hwnd && GetClientRect(state->hwnd, &toolbarClient))
        layoutControls(state, toolbarClient.right, toolbarClient.bottom);

    // Keep the state alive until the asynchronous environment/controller
    // callbacks have completed. The callbacks check closing before touching HWNDs.
    HRESULT createResult = CreateCoreWebView2EnvironmentWithOptions(
        state->fixedRuntimeFolder.empty() ? nullptr : state->fixedRuntimeFolder.c_str(),
        userDataPath.c_str(), nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [state](HRESULT result, ICoreWebView2Environment* environment) -> HRESULT {
                if (state->closing || !state->hwnd || !IsWindow(state->hwnd)) return S_OK;
                if (FAILED(result) || !environment) {
                    showWebViewFailure(state,
                        L"無法啟動 WebView2 Runtime。請確認 Microsoft Edge WebView2 Runtime 已安裝。 ",
                        FAILED(result) ? result : E_FAIL);
                    return S_OK;
                }

                state->environment = environment;
                HRESULT controllerResult = state->environment->CreateCoreWebView2Controller(
                    state->hwnd,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [state](HRESULT controllerHr, ICoreWebView2Controller* controller) -> HRESULT {
                            if (state->closing || !state->hwnd || !IsWindow(state->hwnd)) {
                                if (controller) controller->Close();
                                return S_OK;
                            }
                            if (FAILED(controllerHr) || !controller) {
                                showWebViewFailure(state,
                                    L"無法建立 KOOK WebView2 顯示控制器。 ",
                                    FAILED(controllerHr) ? controllerHr : E_FAIL);
                                return S_OK;
                            }

                            state->controller = controller;
                            HRESULT getViewResult = state->controller->get_CoreWebView2(
                                state->webView.GetAddressOf());
                            if (FAILED(getViewResult) || !state->webView) {
                                showWebViewFailure(state,
                                    L"無法取得 WebView2 瀏覽器介面。 ",
                                    FAILED(getViewResult) ? getViewResult : E_FAIL);
                                state->controller->Close();
                                state->controller.Reset();
                                state->webView.Reset();
                                return S_OK;
                            }
                            state->initializationInProgress = false;
                            state->getWebView2Visible = false;
                            state->retryWebView2Visible = false;
                            if (state->getWebView2Button) ShowWindow(state->getWebView2Button, SW_HIDE);
                            if (state->retryWebView2Button) ShowWindow(state->retryWebView2Button, SW_HIDE);
                            if (state->presentationModeButton)
                                EnableWindow(state->presentationModeButton,
                                    state->nativeProjectionControlsAvailable ? TRUE : FALSE);

                            updateWebViewBounds(state);
                            state->controller->put_IsVisible(TRUE);

                            HRESULT permissionResult = state->webView->add_PermissionRequested(
                                Callback<ICoreWebView2PermissionRequestedEventHandler>(
                                    [state](ICoreWebView2*, ICoreWebView2PermissionRequestedEventArgs* args) -> HRESULT {
                                        return handlePermissionRequest(state, args);
                                    }).Get(), &state->permissionRequestedToken);
                            if (SUCCEEDED(permissionResult))
                                state->permissionRequestedHandlerAdded = true;
                            else
                                setStatus(state, L"權限初始化失敗");

                            HRESULT bridgeEventResult = state->webView->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [state](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        if (state->closing || !args) return S_OK;
                                        LPWSTR source = nullptr;
                                        LPWSTR message = nullptr;
                                        const HRESULT sourceHr = args->get_Source(&source);
                                        const HRESULT messageHr = args->TryGetWebMessageAsString(&message);
                                        const bool trusted = SUCCEEDED(sourceHr) && source &&
                                            isOfficialKookPageUrl(source);
                                        if (trusted && SUCCEEDED(messageHr) && message) {
                                            const std::wstring payload(message);
                                            if (payload == L"VRC_GCK_NAV") {
                                                state->nativeProjectionReady = false;
                                                state->lastBridgePayload.clear();
                                                armGckBridgeReadinessWatchdog(state);
                                                updateNativePanelVisibility(state);
                                            } else if (payload == L"VRC_GCK_READY") {
                                                state->bridgeReady = true;
                                                if (!state->lastBridgePayload.empty())
                                                    updateNativeProjection(state, state->lastBridgePayload);
                                            } else if (payload == L"VRC_GCK_SEND_OK") {
                                                if (state->nativeComposerEdit && !state->pendingSendText.empty()) {
                                                    const int length = GetWindowTextLengthW(state->nativeComposerEdit);
                                                    std::wstring current(static_cast<std::size_t>(length) + 1, L'\0');
                                                    GetWindowTextW(state->nativeComposerEdit, &current[0], length + 1);
                                                    current.resize(static_cast<std::size_t>(length));
                                                    if (current == state->pendingSendText) {
                                                        state->nativeComposerUpdateInProgress = true;
                                                        SetWindowTextW(state->nativeComposerEdit, L"");
                                                        state->nativeComposerUpdateInProgress = false;
                                                        state->nativeComposerSnapshot.clear();
                                                    }
                                                }
                                                state->pendingSendText.clear();
                                                setStatus(state, L"已送出");
                                            } else if (payload == L"VRC_GCK_SEND_FAIL") {
                                                state->pendingSendText.clear();
                                                setStatus(state, L"未送出");
                                            } else if (payload.size() <= 128u * 1024u) {
                                                state->lastBridgePayload = payload;
                                                state->bridgeReady = true;
                                                updateNativeProjection(state, payload);
                                            }
                                        }
                                        if (source) CoTaskMemFree(source);
                                        if (message) CoTaskMemFree(message);
                                        return S_OK;
                                    }).Get(), &state->webMessageToken);
                            if (SUCCEEDED(bridgeEventResult)) state->webMessageHandlerAdded = true;
                            else setStatus(state, L"同步初始化失敗");

                            HRESULT navigationStartingResult = state->webView->add_NavigationStarting(
                                Callback<ICoreWebView2NavigationStartingEventHandler>(
                                    [state](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* args) -> HRESULT {
                                        if (state->closing || !state->hwnd || !IsWindow(state->hwnd)) return S_OK;
                                        LPWSTR target = nullptr;
                                        if (args) args->get_Uri(&target);
                                        const bool official = isOfficialKookPageUrl(target);
                                        if (target) CoTaskMemFree(target);
                                        if (official && state->nativeProjectionMode) {
                                            state->bridgeReady = false;
                                            state->nativeProjectionReady = false;
                                            state->lastBridgePayload.clear();
                                            armGckBridgeReadinessWatchdog(state);
                                            updateNativePanelVisibility(state);
                                            setStatus(state, L"載入中…");
                                        }
                                        return S_OK;
                                    }).Get(), &state->navigationStartingToken);
                            if (SUCCEEDED(navigationStartingResult))
                                state->navigationStartingHandlerAdded = true;

                            HRESULT eventResult = state->webView->add_NavigationCompleted(
                                Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                    [state](ICoreWebView2*,
                                        ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                                        if (state->closing || !state->hwnd || !IsWindow(state->hwnd))
                                            return S_OK;
                                        BOOL success = FALSE;
                                        if (args) args->get_IsSuccess(&success);
                                        if (success) {
                                            state->initializationInProgress = false;
                                            state->getWebView2Visible = false;
                                            state->retryWebView2Visible = false;
                                            if (state->getWebView2Button) ShowWindow(state->getWebView2Button, SW_HIDE);
                                            if (state->retryWebView2Button) ShowWindow(state->retryWebView2Button, SW_HIDE);
                                            state->bridgeReady = false;
                                            state->nativeProjectionReady = false;
                                            state->lastBridgePayload.clear();
                                            armGckBridgeReadinessWatchdog(state);
                                            updateNativePanelVisibility(state);
                                            setStatus(state, L"載入中…");
                                            installGckDomBridge(state);
                                        } else {
                                            COREWEBVIEW2_WEB_ERROR_STATUS webError{};
                                            if (args) args->get_WebErrorStatus(&webError);
                                            setStatus(state, L"KOOK WebApp 載入失敗（WebErrorStatus " +
                                                std::to_wstring(static_cast<int>(webError)) +
                                                L"）。可檢查網路連線或重新載入。");
                                        }
                                        updateNavigationButtons(state);
                                        return S_OK;
                                    }).Get(), &state->navigationCompletedToken);
                            if (SUCCEEDED(eventResult))
                                state->navigationCompletedHandlerAdded = true;

                            setStatus(state, L"載入中…");
                            HRESULT navigateResult = state->webView->Navigate(kKookOfficialWebUrl);
                            if (FAILED(navigateResult)) {
                                showWebViewFailure(state, L"無法導覽至 KOOK 官方 WebApp。 ", navigateResult);
                            } else {
                                updateNavigationButtons(state);
                            }
                            return S_OK;
                        }).Get());
                if (FAILED(controllerResult)) {
                    showWebViewFailure(state,
                        L"WebView2 控制器初始化請求失敗。 ", controllerResult);
                }
                return S_OK;
            }).Get());

    if (FAILED(createResult)) {
        showWebViewFailure(state, L"無法建立 WebView2 環境。 ", createResult);
    }
}

#endif // GC_GCK_WEBVIEW2

void layoutControls(const std::shared_ptr<GCKState>& state, int width, int height) {
    if (!state) return;
    const int w = (std::max)(0, width);
    const int top = 6;
    const int buttonH = 28;
    const int gap = 4;
    int x = 8;
    const bool showFullNavigation = w >= 410;
    const bool showCompactReload = !showFullNavigation && w >= 260;
    auto place = [&](HWND control, int controlWidth, bool visible) {
        if (!control) return;
        if (!visible) { ShowWindow(control, SW_HIDE); return; }
        MoveWindow(control, x, top, controlWidth, buttonH, TRUE);
        ShowWindow(control, SW_SHOW);
        x += controlWidth + gap;
    };
    place(state->backButton, 48, showFullNavigation);
    place(state->forwardButton, 52, showFullNavigation);
    place(state->reloadButton, 66, showFullNavigation || showCompactReload);

    const bool getVisible = state->getWebView2Visible;
    const bool retryVisible = state->retryWebView2Visible;
    const int remainingForMode = w - x - 8;
    const bool showDownload = getVisible && remainingForMode >= 230;
    const bool showRetry = retryVisible && remainingForMode >= (showDownload ? 330 : 220);
    if (showDownload) place(state->getWebView2Button, 112, true);
    else if (state->getWebView2Button) ShowWindow(state->getWebView2Button, SW_HIDE);
    if (showRetry) place(state->retryWebView2Button, 82, true);
    else if (state->retryWebView2Button) ShowWindow(state->retryWebView2Button, SW_HIDE);

    const int modeWidth = (std::min)(104, (std::max)(70, w - 16));
    const bool showMode = w >= 86;
    place(state->presentationModeButton, modeWidth, showMode);
    if (state->statusLabel) {
        const int statusWidth = (std::max)(0, w - x - 8);
        if (statusWidth >= 72) {
            MoveWindow(state->statusLabel, x, top, statusWidth, buttonH, TRUE);
            ShowWindow(state->statusLabel, SW_SHOW);
        } else ShowWindow(state->statusLabel, SW_HIDE);
    }
    layoutNativeProjectionControls(state, w, height);
#ifdef GC_GCK_WEBVIEW2
    updateWebViewBounds(state);
#endif
}
LRESULT CALLBACK gckPageProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_NCCREATE: {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        auto* params = create ? static_cast<GCKCreateParams*>(create->lpCreateParams) : nullptr;
        if (!params || !params->state) return FALSE;
        auto* holder = new (std::nothrow) std::shared_ptr<GCKState>(params->state);
        if (!holder) return FALSE;
        SetLastError(ERROR_SUCCESS);
        const LONG_PTR previous = SetWindowLongPtrW(hwnd, GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(holder));
        if (previous == 0 && GetLastError() != ERROR_SUCCESS) {
            delete holder;
            return FALSE;
        }
        params->state->hwnd = hwnd;
        return TRUE;
    }
    case WM_CREATE: {
        auto state = stateFromWindow(hwnd);
        if (!state) return -1;
        HINSTANCE instance = GetModuleHandleW(nullptr);
        state->backButton = CreateWindowW(L"BUTTON", L"上一頁",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            8, 6, 48, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_BACK)), instance, nullptr);
        state->forwardButton = CreateWindowW(L"BUTTON", L"下一頁",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            60, 6, 52, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_FORWARD)), instance, nullptr);
        state->reloadButton = CreateWindowW(L"BUTTON", L"重新載入",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            116, 6, 60, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_RELOAD)), instance, nullptr);
        state->getWebView2Button = CreateWindowW(L"BUTTON", L"取得 WebView2",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            182, 6, 112, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_GET_WEBVIEW2)), instance, nullptr);
        state->retryWebView2Button = CreateWindowW(L"BUTTON", L"重新檢查",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            300, 6, 82, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_RETRY_WEBVIEW2)), instance, nullptr);
        state->presentationModeButton = CreateWindowW(L"BUTTON", L"WebApp 直出",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            390, 6, 100, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_PRESENTATION_MODE)), instance, nullptr);
        state->statusLabel = CreateWindowW(L"STATIC", L"KOOK",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE,
            498, 6, 240, 28, hwnd,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GCK_STATUS)), instance, nullptr);
        state->nativeProjectionMode = loadNativeProjectionMode();
        loadNativeColumnWidths(state);
        state->nativeProjectionControlsAvailable = createNativeProjectionControls(state, instance);
        if (state->nativeProjectionControlsAvailable && state->nativeProjectionMode)
            updateNativePanelVisibility(state);
        if (!state->nativeProjectionControlsAvailable) {
            // Never sacrifice the working official WebApp view because a native
            // presentation control could not be created on a particular theme/OS.
            state->nativeProjectionMode = false;
            if (state->nativePanel) ShowWindow(state->nativePanel, SW_HIDE);
            if (state->presentationModeButton) ShowWindow(state->presentationModeButton, SW_HIDE);
        }
        HWND controls[] = {state->backButton, state->forwardButton,
            state->reloadButton, state->getWebView2Button,
            state->retryWebView2Button, state->presentationModeButton, state->statusLabel};
        for (HWND control : controls) {
            if (!control) return -1;
            if (state->font)
                SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(state->font), TRUE);
        }
        EnableWindow(state->backButton, FALSE);
        EnableWindow(state->forwardButton, FALSE);
        EnableWindow(state->reloadButton, FALSE);
        EnableWindow(state->retryWebView2Button, FALSE);
        EnableWindow(state->presentationModeButton, FALSE);
        state->getWebView2Visible = false;
        state->retryWebView2Visible = false;
        ShowWindow(state->getWebView2Button, SW_HIDE);
        ShowWindow(state->retryWebView2Button, SW_HIDE);
#ifdef GC_GCK_WEBVIEW2
        if (state->presentationModeButton)
            SetWindowTextW(state->presentationModeButton,
                state->nativeProjectionMode ? L"WebApp 直出" : L"Win32 原生UI");
        setStatus(state, !state->nativeProjectionControlsAvailable
            ? L"原生介面不可用" : (state->nativeProjectionMode ? L"載入中…" : L"WebApp"));
        startWebView2(state);
#else
        ShowWindow(state->presentationModeButton, SW_HIDE);
        ShowWindow(state->nativePanel, SW_HIDE);
        ShowWindow(state->backButton, SW_HIDE);
        ShowWindow(state->forwardButton, SW_HIDE);
        ShowWindow(state->reloadButton, SW_HIDE);
        ShowWindow(state->getWebView2Button, SW_SHOW);
        setStatus(state, L"此建置未啟用 WebView2 宿主；請使用 GC_K_USE_WEBVIEW2=true 重新建置。取得 Runtime 不會補上 SDK。");
#endif
        layoutControls(state, 640, 42);
        return 0;
    }
    case WM_TIMER: {
        if (wParam == kGckBridgeReadinessTimer) {
            auto state = stateFromWindow(hwnd);
            KillTimer(hwnd, kGckBridgeReadinessTimer);
            if (state && state->nativeProjectionMode && !state->nativeProjectionReady) {
                state->nativeReadyTimedOut = true;
                if (state->nativeLoadingLabel)
                    SetWindowTextW(state->nativeLoadingLabel, L"同步失敗");
                setStatus(state, L"同步失敗");
                updateNativePanelVisibility(state);
            }
            return 0;
        }
        break;
    }
    case WM_SIZE: {
        auto state = stateFromWindow(hwnd);
        if (state) layoutControls(state, LOWORD(lParam), HIWORD(lParam));
        return 0;
    }
    case WM_SETFOCUS: {
        auto state = stateFromWindow(hwnd);
#ifdef GC_GCK_WEBVIEW2
        if (state && state->nativeProjectionMode && state->nativeComposerEdit &&
            IsWindowEnabled(state->nativeComposerEdit)) {
            SetFocus(state->nativeComposerEdit);
        } else if (state && state->controller) {
            state->controller->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        }
#else
        (void)state;
#endif
        return 0;
    }
    case WM_CONTEXTMENU: {
        auto state = stateFromWindow(hwnd);
        HWND source = reinterpret_cast<HWND>(wParam);
        if (state && (source == state->nativeMemberList || source == state->nativeMessageList)) {
            POINT point{ static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
            if (point.x == -1 && point.y == -1) GetCursorPos(&point);
            POINT local = point;
            ScreenToClient(source, &local);
            const LRESULT hit = SendMessageW(source, LB_ITEMFROMPOINT, 0,
                MAKELPARAM(local.x, local.y));
            const int index = static_cast<int>(LOWORD(hit));
            if (HIWORD(hit) == 0 && index >= 0) {
                if (source == state->nativeMemberList &&
                    static_cast<std::size_t>(index) < state->nativeMemberItems.size()) {
                    const auto& member = state->nativeMemberItems[static_cast<std::size_t>(index)];
                    if (member.id && member.kind != L'G') {
                        SendMessageW(source, LB_SETCURSEL, index, 0);
                        HMENU menu = CreatePopupMenu();
                        if (menu) {
                            AppendMenuW(menu, MF_STRING, 1, L"開啟成員資料");
                            AppendMenuW(menu, MF_STRING, 2, L"複製名稱");
                            const UINT command = TrackPopupMenu(menu,
                                TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                                point.x, point.y, 0, hwnd, nullptr);
                            DestroyMenu(menu);
                            if (command == 1) executeBridgeClick(state, member.id);
                            else if (command == 2) {
                                std::wstring name = member.label;
                                const std::size_t prefix = name.find_first_not_of(L" \t");
                                if (prefix != std::wstring::npos) name.erase(0, prefix);
                                const std::size_t suffix = name.find(L"  ·  ");
                                if (suffix != std::wstring::npos) name.resize(suffix);
                                copyGckTextToClipboard(hwnd, name);
                            }
                        }
                    }
                } else if (source == state->nativeMessageList &&
                    static_cast<std::size_t>(index) < state->nativeMessages.size()) {
                    const auto& message = state->nativeMessages[static_cast<std::size_t>(index)];
                    if (message.id && message.kind != L'D') {
                        SendMessageW(source, LB_SETCURSEL, index, 0);
                        HMENU menu = CreatePopupMenu();
                        if (menu) {
                            AppendMenuW(menu, MF_STRING, 1, L"複製訊息");
                            if (!message.author.empty()) AppendMenuW(menu, MF_STRING, 2, L"複製發送者");
                            const UINT command = TrackPopupMenu(menu,
                                TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                                point.x, point.y, 0, hwnd, nullptr);
                            DestroyMenu(menu);
                            if (command == 1) copyGckTextToClipboard(hwnd, message.body);
                            else if (command == 2) copyGckTextToClipboard(hwnd, message.author);
                        }
                    }
                }
            }
            return 0;
        }
        break;
    }
    case WM_COMMAND: {
        auto state = stateFromWindow(hwnd);
        if (!state) break;
#ifdef GC_GCK_WEBVIEW2
        if (HIWORD(wParam) == LBN_SELCHANGE &&
            (LOWORD(wParam) == IDC_GCK_SERVER_LIST || LOWORD(wParam) == IDC_GCK_NAV_LIST)) {
            const int controlId = LOWORD(wParam);
            HWND list = reinterpret_cast<HWND>(lParam);
            const LRESULT selected = list ? SendMessageW(list, LB_GETCURSEL, 0, 0) : LB_ERR;
            if (selected >= 0) {
                if (controlId == IDC_GCK_SERVER_LIST &&
                    static_cast<std::size_t>(selected) < state->nativeServerItems.size()) {
                    const auto& item = state->nativeServerItems[static_cast<std::size_t>(selected)];
                    if (item.id) executeBridgeClick(state, item.id);
                } else if (controlId == IDC_GCK_NAV_LIST &&
                    static_cast<std::size_t>(selected) < state->nativeChannelItems.size()) {
                    const auto& item = state->nativeChannelItems[static_cast<std::size_t>(selected)];
                    if (item.id) {
                        state->composerElementId = 0;
                        if (state->nativeComposerEdit) EnableWindow(state->nativeComposerEdit, FALSE);
                        if (state->nativeSendButton) EnableWindow(state->nativeSendButton, FALSE);
                        executeBridgeClick(state, item.id);
                        if (item.kind == L'V') setStatus(state, L"語音頻道");
                    }
                } else if (controlId == IDC_GCK_MEMBER_LIST &&
                    static_cast<std::size_t>(selected) < state->nativeMemberItems.size()) {
                    const auto& item = state->nativeMemberItems[static_cast<std::size_t>(selected)];
                    if (item.id) executeBridgeClick(state, item.id);
                }
            }
            return 0;
        }
        if (LOWORD(wParam) == IDC_GCK_COMPOSER && HIWORD(wParam) == EN_CHANGE &&
            !state->nativeComposerUpdateInProgress && state->composerElementId && state->nativeComposerEdit) {
            const int length = GetWindowTextLengthW(state->nativeComposerEdit);
            if (length >= 0 && length <= 5000) {
                std::wstring draft(static_cast<std::size_t>(length) + 1, L'\0');
                GetWindowTextW(state->nativeComposerEdit, &draft[0], length + 1);
                draft.resize(static_cast<std::size_t>(length));
                state->nativeComposerSnapshot = draft;
                executeBridgeSetDraft(state, state->composerElementId, draft);
            }
            return 0;
        }
        if (HIWORD(wParam) == BN_CLICKED &&
            LOWORD(wParam) >= IDC_GCK_ACTION_BUTTON_BASE &&
            LOWORD(wParam) < IDC_GCK_ACTION_BUTTON_BASE + 5) {
            const std::size_t index = static_cast<std::size_t>(LOWORD(wParam) - IDC_GCK_ACTION_BUTTON_BASE);
            if (index < state->nativeActionButtonElementIds.size())
                executeBridgeClick(state, state->nativeActionButtonElementIds[index]);
            return 0;
        }
        if (HIWORD(wParam) == BN_CLICKED &&
            LOWORD(wParam) >= IDC_GCK_COMPOSER_ACTION_BASE &&
            LOWORD(wParam) < IDC_GCK_COMPOSER_ACTION_BASE + 5) {
            const std::size_t index = static_cast<std::size_t>(LOWORD(wParam) - IDC_GCK_COMPOSER_ACTION_BASE);
            if (index < state->nativeComposerActionButtonElementIds.size())
                executeBridgeClick(state, state->nativeComposerActionButtonElementIds[index]);
            return 0;
        }
#endif
        if (HIWORD(wParam) != BN_CLICKED) break;
        switch (LOWORD(wParam)) {
#ifdef GC_GCK_WEBVIEW2
        case IDC_GCK_PRESENTATION_MODE:
            setNativeProjectionMode(state, !state->nativeProjectionMode);
            return 0;
        case IDC_GCK_NAV_OPEN: {
            const LRESULT selected = SendMessageW(state->nativeNavList, LB_GETCURSEL, 0, 0);
            if (selected >= 0 && static_cast<std::size_t>(selected) < state->nativeChannelItems.size()) {
                const auto& item = state->nativeChannelItems[static_cast<std::size_t>(selected)];
                if (item.id) {
                    state->composerElementId = 0;
                    if (state->nativeComposerEdit) EnableWindow(state->nativeComposerEdit, FALSE);
                    if (state->nativeSendButton) EnableWindow(state->nativeSendButton, FALSE);
                    executeBridgeClick(state, item.id);
                    setStatus(state, L"切換中…");
                }
            }
            return 0;
        }
        case IDC_GCK_ACTION_MORE: {
            if (state->nativeActionItems.size() <= state->nativeActionButtonElementIds.size()) return 0;
            HMENU menu = CreatePopupMenu();
            if (!menu) return 0;
            std::vector<std::uint32_t> menuActionIds;
            for (std::size_t i = state->nativeActionButtonElementIds.size(); i < state->nativeActionItems.size(); ++i) {
                const UINT commandId = static_cast<UINT>(menuActionIds.size() + 1);
                if (AppendMenuW(menu, MF_STRING, commandId, state->nativeActionItems[i].label.c_str()))
                    menuActionIds.push_back(state->nativeActionItems[i].id);
            }
            RECT rc{};
            GetWindowRect(state->nativeActionMoreButton, &rc);
            const UINT commandId = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                rc.left, rc.bottom, 0, hwnd, nullptr);
            DestroyMenu(menu);
            if (commandId > 0 && commandId <= menuActionIds.size())
                executeBridgeClick(state, menuActionIds[commandId - 1]);
            return 0;
        }
        case IDC_GCK_COMPOSER_ACTION_MORE: {
            if (state->nativeComposerActionItems.size() <= state->nativeComposerActionButtonElementIds.size()) return 0;
            HMENU menu = CreatePopupMenu();
            if (!menu) return 0;
            std::vector<std::uint32_t> menuActionIds;
            for (std::size_t i = state->nativeComposerActionButtonElementIds.size();
                i < state->nativeComposerActionItems.size(); ++i) {
                const UINT commandId = static_cast<UINT>(menuActionIds.size() + 1);
                if (AppendMenuW(menu, MF_STRING, commandId, state->nativeComposerActionItems[i].label.c_str()))
                    menuActionIds.push_back(state->nativeComposerActionItems[i].id);
            }
            RECT rc{};
            GetWindowRect(state->nativeComposerActionMoreButton, &rc);
            const UINT commandId = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN,
                rc.left, rc.bottom, 0, hwnd, nullptr);
            DestroyMenu(menu);
            if (commandId > 0 && commandId <= menuActionIds.size())
                executeBridgeClick(state, menuActionIds[commandId - 1]);
            return 0;
        }
        case IDC_GCK_SEND: {
            if (!state->composerElementId || !state->nativeComposerEdit) return 0;
            const int length = GetWindowTextLengthW(state->nativeComposerEdit);
            if (length <= 0 || length > 5000) return 0;
            std::wstring message(static_cast<std::size_t>(length) + 1, L'\0');
            GetWindowTextW(state->nativeComposerEdit, &message[0], length + 1);
            message.resize(static_cast<std::size_t>(length));
            state->pendingSendText = message;
            executeBridgeSend(state, state->composerElementId, message);
            setStatus(state, L"傳送中…");
            return 0;
        }
        case IDC_GCK_NATIVE_EMOJI: {
            if (!state->nativeEmojiButton || !state->nativeComposerEdit || !state->composerElementId) return 0;
            static const wchar_t* const choices[] = {
                L"😀", L"😄", L"😂", L"🥰", L"😍", L"🤔", L"😭", L"😅",
                L"👍", L"👎", L"👏", L"🙏", L"❤️", L"💖", L"✨", L"🎉",
                L"🌹", L"🐱", L"☕", L"♪", L"★", L"☺", L"♡", L"🔥"
            };
            HMENU menu = CreatePopupMenu();
            if (!menu) return 0;
            for (UINT i = 0; i < static_cast<UINT>(std::size(choices)); ++i)
                AppendMenuW(menu, MF_STRING, i + 1, choices[i]);
            RECT buttonRect{};
            GetWindowRect(state->nativeEmojiButton, &buttonRect);
            const UINT selected = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_BOTTOMALIGN,
                buttonRect.left, buttonRect.top, 0, hwnd, nullptr);
            DestroyMenu(menu);
            if (selected > 0 && selected <= std::size(choices)) {
                const wchar_t* emoji = choices[selected - 1];
                SendMessageW(state->nativeComposerEdit, EM_REPLACESEL, TRUE,
                    reinterpret_cast<LPARAM>(emoji));
                const int length = GetWindowTextLengthW(state->nativeComposerEdit);
                std::wstring draft(static_cast<std::size_t>(length) + 1, L'\0');
                GetWindowTextW(state->nativeComposerEdit, &draft[0], length + 1);
                draft.resize(static_cast<std::size_t>(length));
                state->nativeComposerSnapshot = draft;
                executeBridgeSetDraft(state, state->composerElementId, draft);
            }
            SetFocus(state->nativeComposerEdit);
            return 0;
        }
        case IDC_GCK_BACK: {
            BOOL canGoBack = FALSE;
            if (state->webView) {
                state->webView->get_CanGoBack(&canGoBack);
                if (canGoBack) state->webView->GoBack();
            }
            updateNavigationButtons(state);
            return 0;
        }
        case IDC_GCK_FORWARD: {
            BOOL canGoForward = FALSE;
            if (state->webView) {
                state->webView->get_CanGoForward(&canGoForward);
                if (canGoForward) state->webView->GoForward();
            }
            updateNavigationButtons(state);
            return 0;
        }
        case IDC_GCK_RELOAD:
            if (state->webView) state->webView->Reload();
            else startWebView2(state);
            return 0;
#endif
        case IDC_GCK_GET_WEBVIEW2:
            openWebView2OfficialDownloadPage(state);
            return 0;
        case IDC_GCK_RETRY_WEBVIEW2:
#ifdef GC_GCK_WEBVIEW2
            if (state->controller) {
                setStatus(state, L"已就緒");
            } else {
                startWebView2(state);
            }
#else
            setStatus(state, L"此建置未編入 WebView2 SDK；請以 GC_K_USE_WEBVIEW2=true 重新建置後再檢查。 ");
#endif
            return 0;
        default: break;
        }
        break;
    }
    case WM_ERASEBKGND: {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        FillRect(reinterpret_cast<HDC>(wParam), &rc, gckNativePanelBrush());
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, kGckNativeTextColor);
        SetBkColor(dc, kGckNativePanelColor);
        SetBkMode(dc, OPAQUE);
        return reinterpret_cast<LRESULT>(gckNativePanelBrush());
    }
    case WM_NCDESTROY: {
        auto* holder = reinterpret_cast<std::shared_ptr<GCKState>*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (holder && *holder) {
            std::shared_ptr<GCKState> state = *holder;
            state->closing = true;
            state->hwnd = nullptr;
#ifdef GC_GCK_WEBVIEW2
            if (state->webView && state->navigationStartingHandlerAdded) {
                state->webView->remove_NavigationStarting(state->navigationStartingToken);
                state->navigationStartingHandlerAdded = false;
            }
            if (state->webView && state->navigationCompletedHandlerAdded) {
                state->webView->remove_NavigationCompleted(state->navigationCompletedToken);
                state->navigationCompletedHandlerAdded = false;
            }
            if (state->webView && state->permissionRequestedHandlerAdded) {
                state->webView->remove_PermissionRequested(state->permissionRequestedToken);
                state->permissionRequestedHandlerAdded = false;
            }
            if (state->webView && state->webMessageHandlerAdded) {
                state->webView->remove_WebMessageReceived(state->webMessageToken);
                state->webMessageHandlerAdded = false;
            }
            if (state->nativePanel && IsWindow(state->nativePanel)) ShowWindow(state->nativePanel, SW_HIDE);
            if (state->controller) state->controller->Close();
            state->webView.Reset();
            state->controller.Reset();
            state->environment.Reset();
#endif
        }
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        delete holder;
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

bool registerGckWindowClass(HINSTANCE instance) {
    static bool registered = false;
    if (registered) return true;
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = gckPageProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = gckNativePanelBrush();
    wc.lpszClassName = kGckWindowClass;
    if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
        registered = true;
    return registered;
}
} // namespace

HWND VRCClassicGCK_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont) {
    if (!parent || !IsWindow(parent)) return nullptr;
    HINSTANCE module = instance ? instance : GetModuleHandleW(nullptr);
    if (!registerGckWindowClass(module)) return nullptr;

    auto state = std::make_shared<GCKState>();
    state->font = hostFont;
    GCKCreateParams params{state};
    HWND page = CreateWindowExW(WS_EX_CONTROLPARENT, kGckWindowClass, L"",
        WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        0, 0, 1, 1, parent, nullptr, module, &params);
    return page;
}

void VRCClassicGCK_SetTheme(int themeId) {
    // The web content retains KOOK's own visual theme. The Win32 toolbar uses
    // system classic controls and follows the host's standard button-face colors.
    (void)themeId;
}
