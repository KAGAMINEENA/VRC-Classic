#pragma once
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

enum VRCClassicGCImplementation {
    VRC_CLASSIC_GC_K = 0,
    VRC_CLASSIC_GC_D = 1,
    VRC_CLASSIC_GC_B = 2
};

int VRCClassicGC_GetSelectedImplementation(void);
void VRCClassicGC_SetSelectedImplementation(int implementation);
int VRCClassicGC_IsImplementationBuilt(int implementation);
const wchar_t* VRCClassicGC_GetImplementationName(int implementation);

// GC-K microphone policy: 0=ask for each request, 1=always allow on the
// official KOOK origin only, 2=always deny. Stored in the GC settings file.
int VRCClassicGC_GetGCKMicrophonePermission(void);
void VRCClassicGC_SetGCKMicrophonePermission(int policy);

HWND VRCClassicGC_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont, int implementation);
void VRCClassicGC_ResizePage(HWND page, int x, int y, int width, int height);
void VRCClassicGC_ShowPage(HWND page, BOOL show);
void VRCClassicGC_DestroyPage(HWND page);
void VRCClassicGC_SetTheme(int themeId);

#ifdef __cplusplus
}
#endif
