#pragma once
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Hosts KOOK's official WebApp. The native projection mirrors visible page text
// and controls through a first-party-only DOM bridge; all authentication, data,
// messaging and media behavior remains inside the official web client.
HWND VRCClassicGCK_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont);
void VRCClassicGCK_SetTheme(int themeId);

#ifdef __cplusplus
}
#endif
