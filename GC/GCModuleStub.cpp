#include "GCModule.h"

extern "C" int VRCClassicGC_GetSelectedImplementation(void) { return VRC_CLASSIC_GC_K; }
extern "C" void VRCClassicGC_SetSelectedImplementation(int) {}
extern "C" int VRCClassicGC_IsImplementationBuilt(int) { return 0; }
extern "C" const wchar_t* VRCClassicGC_GetImplementationName(int) { return L""; }
extern "C" int VRCClassicGC_GetGCKMicrophonePermission(void) { return 0; }
extern "C" void VRCClassicGC_SetGCKMicrophonePermission(int) {}
extern "C" HWND VRCClassicGC_CreatePage(HWND, HINSTANCE, HFONT, int) { return nullptr; }
extern "C" void VRCClassicGC_ResizePage(HWND, int, int, int, int) {}
extern "C" void VRCClassicGC_ShowPage(HWND, BOOL) {}
extern "C" void VRCClassicGC_DestroyPage(HWND) {}
extern "C" void VRCClassicGC_SetTheme(int) {}
