#include "GCModule.h"
#include <windows.h>
#include <algorithm>
#include <iterator>
#include <new>
#include <string>
#include <cstdio>

#ifdef GC_BUILD_K
#include "GCK/GCKModule.h"
#endif

namespace {
std::wstring configPath() {
    wchar_t root[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", root, static_cast<DWORD>(std::size(root)));
    std::wstring path = (n > 0 && n < std::size(root)) ? root : L".";
    path += L"\\VRCClassic";
    CreateDirectoryW(path.c_str(), nullptr);
    path += L"\\GC";
    CreateDirectoryW(path.c_str(), nullptr);
    return path + L"\\gc.ini";
}

HWND createUnavailablePage(HWND parent, HINSTANCE instance, HFONT font,
    const wchar_t* title, const wchar_t* message) {
    if (!parent || !IsWindow(parent)) return nullptr;
    HINSTANCE module = instance ? instance : GetModuleHandleW(nullptr);
    HWND page = CreateWindowExW(WS_EX_CONTROLPARENT, L"STATIC", L"",
        WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        0, 0, 0, 0, parent, nullptr, module, nullptr);
    if (!page) return nullptr;
    HWND heading = CreateWindowW(L"STATIC", title, WS_CHILD | WS_VISIBLE | SS_LEFT,
        24, 24, 680, 32, page, nullptr, module, nullptr);
    HWND body = CreateWindowW(L"STATIC", message, WS_CHILD | WS_VISIBLE | SS_LEFT,
        24, 68, 760, 100, page, nullptr, module, nullptr);
    if (!heading || !body) { DestroyWindow(page); return nullptr; }
    if (font) {
        if (heading) SendMessageW(heading, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        if (body) SendMessageW(body, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
    return page;
}


// GC 導覽頁先建立輕量宿主。GC-K 在使用者明確要求後才初始化 WebView2，
// 避免瀏覽器 Runtime、COM STA 與頁面控制器在 TreeView 通知期間載入。
constexpr wchar_t kGcHostClass[] = L"VRCClassicGCPageHost";
constexpr UINT WM_GC_HOST_OPEN_GCK = WM_APP + 0x461;
constexpr int IDC_GC_HOST_OPEN_GCK = 8791;

struct GcHostState {
    HINSTANCE instance = nullptr;
    HFONT font = nullptr;
    int implementation = VRC_CLASSIC_GC_K;
    HWND heading = nullptr;
    HWND description = nullptr;
    HWND status = nullptr;
    HWND openButton = nullptr;
    HWND kokPage = nullptr;
};

struct GcHostCreateParams {
    GcHostState* state = nullptr;
    bool* attached = nullptr; // 只在 CreateWindowExW 同步呼叫期間有效。
};

void writeGcDiagnostic(const char* stage, DWORD errorCode = ERROR_SUCCESS) {
    wchar_t root[MAX_PATH]{};
    DWORD count = GetEnvironmentVariableW(L"LOCALAPPDATA", root, static_cast<DWORD>(std::size(root)));
    if (count == 0 || count >= std::size(root)) {
        count = GetEnvironmentVariableW(L"APPDATA", root, static_cast<DWORD>(std::size(root)));
        if (count == 0 || count >= std::size(root)) return;
    }
    std::wstring directory = root;
    directory += L"\\VRCClassic";
    CreateDirectoryW(directory.c_str(), nullptr);
    directory += L"\\GC";
    CreateDirectoryW(directory.c_str(), nullptr);
    const std::wstring path = directory + L"\\gc-diagnostic.log";
    HANDLE file = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    SYSTEMTIME now{};
    GetLocalTime(&now);
    char line[256]{};
    const int length = snprintf(line, sizeof(line),
        "%04u-%02u-%02u %02u:%02u:%02u.%03u %s error=%lu\r\n",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
        now.wMilliseconds, stage ? stage : "unknown", static_cast<unsigned long>(errorCode));
    if (length > 0) {
        DWORD written = 0;
        WriteFile(file, line, static_cast<DWORD>((std::min)(static_cast<size_t>(length), sizeof(line) - 1)), &written, nullptr);
    }
    CloseHandle(file);
}

void layoutGcHost(GcHostState& state, int width, int height) {
    if (state.kokPage && IsWindow(state.kokPage)) {
        SetWindowPos(state.kokPage, HWND_TOP, 0, 0, (std::max)(1, width), (std::max)(1, height),
            SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
        return;
    }
    if (state.heading) MoveWindow(state.heading, 22, 22, (std::max)(180, width - 44), 30, TRUE);
    if (state.description) MoveWindow(state.description, 22, 64, (std::max)(180, width - 44), 64, TRUE);
    if (state.openButton) MoveWindow(state.openButton, 22, 146, 210, 30, TRUE);
    if (state.status) MoveWindow(state.status, 22, 188, (std::max)(180, width - 44), 42, TRUE);
}

LRESULT CALLBACK gcHostProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<GcHostState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (message) {
    case WM_NCCREATE: {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        auto* params = create ? static_cast<GcHostCreateParams*>(create->lpCreateParams) : nullptr;
        if (!params || !params->state || !params->attached) return FALSE;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(params->state));
        *params->attached = true;
        return TRUE;
    }
    case WM_CREATE: {
        state = reinterpret_cast<GcHostState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!state) return -1;
        writeGcDiagnostic("GC_HOST_CREATE_BEGIN");
        const HINSTANCE instance = state->instance ? state->instance : GetModuleHandleW(nullptr);
        state->heading = CreateWindowW(L"STATIC", L"GC — GC-K 通訊模組",
            WS_CHILD | WS_VISIBLE | SS_LEFT | SS_CENTERIMAGE, 22, 22, 680, 30,
            hwnd, nullptr, instance, nullptr);
#ifdef GC_GCK_WEBVIEW2
        const wchar_t* gcDescription = L"GC 導覽頁已成功建立。GC-K 以 WebView2 執行 KOOK 官方 WebApp，並可用 Win32 原生控制項呈現可辨識的導覽、操作、訊息與輸入區；也可切回完整網頁直出。";
        const wchar_t* gcOpenLabel = L"載入 KOOK 官方 WebApp…";
#else
        const wchar_t* gcDescription = L"此建置未編入 WebView2 SDK。GC-K 仍會留在 Win32 介面，顯示 Microsoft 官方 Runtime 下載入口與建置提示，不會自動開啟 KOOK 外部瀏覽器。";
        const wchar_t* gcOpenLabel = L"開啟 GC-K 介面…";
#endif
        state->description = CreateWindowW(L"STATIC", gcDescription,
            WS_CHILD | WS_VISIBLE | SS_LEFT, 22, 64, 760, 64, hwnd, nullptr, instance, nullptr);
        state->openButton = CreateWindowW(L"BUTTON", gcOpenLabel,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 22, 146, 230, 30,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_GC_HOST_OPEN_GCK)), instance, nullptr);
        state->status = CreateWindowW(L"STATIC", L"KOOK 官方 WebApp 尚未載入。登入及聊天將由 KOOK 官方頁面處理。",
            WS_CHILD | WS_VISIBLE | SS_LEFT, 22, 188, 760, 42, hwnd, nullptr, instance, nullptr);
        HWND controls[] = {state->heading, state->description, state->openButton, state->status};
        for (HWND control : controls) {
            if (control && state->font) SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(state->font), TRUE);
        }
        if (!state->heading || !state->description || !state->openButton || !state->status) {
            writeGcDiagnostic("GC_HOST_CONTROL_CREATE_FAILED", GetLastError());
            if (state->status) SetWindowTextW(state->status, L"GC 頁面控制項建立不完整。請查看 gc-diagnostic.log。");
        }
        writeGcDiagnostic("GC_HOST_CREATE_OK");
        return 0;
    }
    case WM_SIZE:
        if (state) layoutGcHost(*state, LOWORD(lParam), HIWORD(lParam));
        return 0;
    case WM_COMMAND:
        if (state && LOWORD(wParam) == IDC_GC_HOST_OPEN_GCK && HIWORD(wParam) == BN_CLICKED) {
            if (state->kokPage && IsWindow(state->kokPage)) return 0;
#ifdef GC_GCK_WEBVIEW2
            if (state->status) SetWindowTextW(state->status, L"正在初始化 KOOK 官方 WebApp…");
#else
            if (state->status) SetWindowTextW(state->status, L"正在準備 GC-K 介面…");
#endif
            EnableWindow(state->openButton, FALSE);
            if (!PostMessageW(hwnd, WM_GC_HOST_OPEN_GCK, 0, 0)) {
                if (state->status) SetWindowTextW(state->status, L"無法排程 GC-K 初始化；請重新嘗試。");
                EnableWindow(state->openButton, TRUE);
            }
            return 0;
        }
        break;
    case WM_GC_HOST_OPEN_GCK:
        if (state && !state->kokPage) {
#ifdef GC_BUILD_K
            writeGcDiagnostic("GC_K_CREATE_BEGIN");
            HWND child = nullptr;
            try {
                SetLastError(ERROR_SUCCESS);
                child = VRCClassicGCK_CreatePage(hwnd,
                    state->instance ? state->instance : GetModuleHandleW(nullptr), state->font);
            } catch (...) {
                writeGcDiagnostic("GC_K_CREATE_CPP_EXCEPTION", GetLastError());
            }
            const DWORD errorCode = GetLastError();
            if (child && IsWindow(child)) {
                state->kokPage = child;
                if (state->heading) ShowWindow(state->heading, SW_HIDE);
                if (state->description) ShowWindow(state->description, SW_HIDE);
                if (state->openButton) ShowWindow(state->openButton, SW_HIDE);
                if (state->status) ShowWindow(state->status, SW_HIDE);
                RECT client{};
                GetClientRect(hwnd, &client);
                layoutGcHost(*state, client.right, client.bottom);
                ShowWindow(child, SW_SHOW);
                writeGcDiagnostic("GC_K_CREATE_OK");
            } else {
                writeGcDiagnostic("GC_K_CREATE_FAILED", errorCode);
                if (state->status) SetWindowTextW(state->status,
                    L"GC-K 介面初始化失敗。主程式仍保留 GC 導覽頁；請查看 %LOCALAPPDATA%\\VRCClassic\\GC\\gc-diagnostic.log。");
                if (state->openButton) EnableWindow(state->openButton, TRUE);
            }
#else
            if (state->status) SetWindowTextW(state->status, L"此建置未包含 GC-K。請在 Visual Studio 組態中啟用 GC_BUILD_K。");
            if (state->openButton) EnableWindow(state->openButton, TRUE);
#endif
        }
        return 0;
    case WM_NCDESTROY:
        writeGcDiagnostic("GC_HOST_NCDESTROY");
        if (state) {
            if (state->kokPage && IsWindow(state->kokPage)) DestroyWindow(state->kokPage);
            state->kokPage = nullptr;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete state;
        }
        break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

HWND createGckHostPage(HWND parent, HINSTANCE instance, HFONT font) {
    if (!parent || !IsWindow(parent)) return nullptr;
    writeGcDiagnostic("GC_PAGE_FACTORY_BEGIN");
    HINSTANCE module = instance ? instance : GetModuleHandleW(nullptr);
    static bool registered = false;
    if (!registered) {
        WNDCLASSEXW wc{sizeof(wc)};
        wc.lpfnWndProc = gcHostProc;
        wc.hInstance = module;
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
        wc.lpszClassName = kGcHostClass;
        if (RegisterClassExW(&wc) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) registered = true;
        else writeGcDiagnostic("GC_HOST_CLASS_REGISTER_FAILED", GetLastError());
    }
    if (!registered) return nullptr;
    auto* state = new (std::nothrow) GcHostState{};
    if (!state) { writeGcDiagnostic("GC_HOST_STATE_ALLOC_FAILED", ERROR_NOT_ENOUGH_MEMORY); return nullptr; }
    state->instance = module;
    state->font = font;
    state->implementation = VRC_CLASSIC_GC_K;
    bool stateAttachedToWindow = false;
    GcHostCreateParams createParams{state, &stateAttachedToWindow};
    HWND page = CreateWindowExW(WS_EX_CONTROLPARENT, kGcHostClass, L"",
        WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        0, 0, 0, 0, parent, nullptr, module, &createParams);
    if (!page && !stateAttachedToWindow) {
        writeGcDiagnostic("GC_HOST_WINDOW_CREATE_FAILED", GetLastError());
        delete state;
    } else if (page) {
        writeGcDiagnostic("GC_PAGE_FACTORY_OK");
    }
    return page;
}
}

extern "C" int VRCClassicGC_GetSelectedImplementation(void) {
    const std::wstring path = configPath();
    const int value = GetPrivateProfileIntW(L"General", L"Implementation", VRC_CLASSIC_GC_K, path.c_str());
    if (VRCClassicGC_IsImplementationBuilt(value)) return value;
#ifdef GC_BUILD_K
    return VRC_CLASSIC_GC_K;
#elif defined(GC_BUILD_D)
    return VRC_CLASSIC_GC_D;
#elif defined(GC_BUILD_B)
    return VRC_CLASSIC_GC_B;
#else
    return VRC_CLASSIC_GC_K;
#endif
}

extern "C" void VRCClassicGC_SetSelectedImplementation(int implementation) {
    if (implementation < VRC_CLASSIC_GC_K || implementation > VRC_CLASSIC_GC_B ||
        !VRCClassicGC_IsImplementationBuilt(implementation)) return;
    const std::wstring path = configPath();
    WritePrivateProfileStringW(L"General", L"Implementation", std::to_wstring(implementation).c_str(), path.c_str());
}

extern "C" int VRCClassicGC_GetGCKMicrophonePermission(void) {
    const std::wstring path = configPath();
    const int policy = GetPrivateProfileIntW(L"KOK", L"MicrophonePermission", 0, path.c_str());
    return policy >= 0 && policy <= 2 ? policy : 0;
}

extern "C" void VRCClassicGC_SetGCKMicrophonePermission(int policy) {
    if (policy < 0 || policy > 2) return;
    const std::wstring path = configPath();
    WritePrivateProfileStringW(L"KOK", L"MicrophonePermission",
        std::to_wstring(policy).c_str(), path.c_str());
}

extern "C" int VRCClassicGC_IsImplementationBuilt(int implementation) {
    switch (implementation) {
    case VRC_CLASSIC_GC_K:
#ifdef GC_BUILD_K
        return 1;
#else
        return 0;
#endif
    case VRC_CLASSIC_GC_D:
#ifdef GC_BUILD_D
        return 1;
#else
        return 0;
#endif
    case VRC_CLASSIC_GC_B:
#ifdef GC_BUILD_B
        return 1;
#else
        return 0;
#endif
    default: return 0;
    }
}

extern "C" const wchar_t* VRCClassicGC_GetImplementationName(int implementation) {
    switch (implementation) {
    case VRC_CLASSIC_GC_K: return L"GC-K";
    case VRC_CLASSIC_GC_D: return L"GC-D";
    case VRC_CLASSIC_GC_B: return L"GC-B";
    default: return L"未知";
    }
}

extern "C" HWND VRCClassicGC_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont, int implementation) {
    switch (implementation) {
    case VRC_CLASSIC_GC_K:
#ifdef GC_BUILD_K
        return createGckHostPage(parent, instance, hostFont);
#else
        return createUnavailablePage(parent, instance, hostFont, L"GC — GC-K",
            L"這個 VRC Classic 副本未建置 GC-K 實作。\n\n請在建置設定中啟用 GC_BUILD_K，重新建置後再使用。\n\n目前不會改用其他 GC 實作，也不會共用其他實作的設定或登入資料。");
#endif
    case VRC_CLASSIC_GC_D:
#ifdef GC_BUILD_D
        return createUnavailablePage(parent, instance, hostFont, L"GC — GC-D",
            L"GC-D 已納入這個副本的建置，但實作仍處於預留階段，尚未提供連線功能。");
#else
        return createUnavailablePage(parent, instance, hostFont, L"GC — GC-D",
            L"這個 VRC Classic 副本未建置 GC-D 實作。\n\n請在建置設定中啟用 GC_BUILD_D，重新建置後再使用。");
#endif
    case VRC_CLASSIC_GC_B:
#ifdef GC_BUILD_B
        return createUnavailablePage(parent, instance, hostFont, L"GC — GC-B",
            L"GC-B 已納入這個副本的建置，但實作仍處於預留階段，尚未提供連線功能。");
#else
        return createUnavailablePage(parent, instance, hostFont, L"GC — GC-B",
            L"這個 VRC Classic 副本未建置 GC-B 實作。\n\n請在建置設定中啟用 GC_BUILD_B，重新建置後再使用。");
#endif
    default:
        return createUnavailablePage(parent, instance, hostFont, L"GC",
            L"沒有選擇有效的 GC 實作。請前往程式設定選擇 GC-K、GC-D 或 GC-B。");
    }
}

extern "C" void VRCClassicGC_ResizePage(HWND page, int x, int y, int width, int height) {
    if (page && IsWindow(page)) MoveWindow(page, x, y, (std::max)(0, width), (std::max)(0, height), FALSE);
}
extern "C" void VRCClassicGC_ShowPage(HWND page, BOOL show) {
    if (page && IsWindow(page)) ShowWindow(page, show ? SW_SHOWNA : SW_HIDE);
}
extern "C" void VRCClassicGC_DestroyPage(HWND page) {
    if (page && IsWindow(page)) DestroyWindow(page);
}
extern "C" void VRCClassicGC_SetTheme(int themeId) {
#ifdef GC_BUILD_K
    VRCClassicGCK_SetTheme(themeId);
#else
    (void)themeId;
#endif
}
