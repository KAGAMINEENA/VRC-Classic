#pragma once
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// Creates the native Win32 TC page as a child of the VRC Classic main window.
// The page is compiled into VRCClassic.exe; it never creates a second process.
HWND VRCClassicTC_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont,
    const wchar_t* accountId, const wchar_t* username);
void VRCClassicTC_ResizePage(HWND page, int x, int y, int width, int height);
void VRCClassicTC_ShowPage(HWND page, BOOL show);
void VRCClassicTC_DestroyPage(HWND page);
// Copies the currently initialized TC address into caller-owned buffer.
int VRCClassicTC_GetIdentityId(wchar_t* idOut, unsigned int idCapacity);
void VRCClassicTC_NotifySettingsChanged();
void VRCClassicTC_SetTheme(int themeId);

// Host-owned VRChat profile bridge. These callbacks run on TC's worker thread,
// never on the TC or main UI thread. Return values:
// ReadCurrentBio: 1=success, 0=failure.
// AppendBioMarker: 1=updated, 2=already present, 0=not enough room, -1=API/error.
int VRCClassicHost_ReadCurrentBio(const wchar_t* accountId,
    wchar_t* bioOut, unsigned int bioCapacity,
    wchar_t* errorOut, unsigned int errorCapacity);
int VRCClassicHost_AppendBioMarker(const wchar_t* accountId, const wchar_t* marker,
    wchar_t* bioOut, unsigned int bioCapacity,
    wchar_t* errorOut, unsigned int errorCapacity);
// Returns line-delimited: ToxAddress(76 hex)\tVRChatUserId\tDisplayName.
// Only profile links are returned; Bio text itself is never stored.
int VRCClassicHost_ScanFriendsForTc(const wchar_t* accountId,
    wchar_t* recordsOut, unsigned int recordsCapacity,
    wchar_t* errorOut, unsigned int errorCapacity);

#ifdef __cplusplus
}
#endif
