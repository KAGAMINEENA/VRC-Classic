#include "TCModule.h"

extern "C" HWND VRCClassicTC_CreatePage(HWND, HINSTANCE, HFONT, const wchar_t*, const wchar_t*) { return nullptr; }
extern "C" void VRCClassicTC_ResizePage(HWND, int, int, int, int) {}
extern "C" void VRCClassicTC_ShowPage(HWND, BOOL) {}
extern "C" void VRCClassicTC_DestroyPage(HWND) {}
extern "C" int VRCClassicTC_GetIdentityId(wchar_t* output, unsigned int capacity) {
    if (output && capacity) output[0] = L'\0';
    return 0;
}
extern "C" void VRCClassicTC_NotifySettingsChanged(void) {}
extern "C" void VRCClassicTC_SetTheme(int) {}
