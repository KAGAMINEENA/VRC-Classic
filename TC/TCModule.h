#pragma once
#include <windows.h>

#ifdef __cplusplus
extern "C" {
#endif

// VRC Classic のメインウィンドウを親にして、Win32 の TC ページを作る。
// ページは VRCClassic.exe に組み込む。別プロセスは起動しない。
HWND VRCClassicTC_CreatePage(HWND parent, HINSTANCE instance, HFONT hostFont,
    const wchar_t* accountId, const wchar_t* username);
void VRCClassicTC_ResizePage(HWND page, int x, int y, int width, int height);
void VRCClassicTC_ShowPage(HWND page, BOOL show);
void VRCClassicTC_DestroyPage(HWND page);
// 初期化済みの TC アドレスを、呼び出し元が用意したバッファへコピーする。
int VRCClassicTC_GetIdentityId(wchar_t* idOut, unsigned int idCapacity);
void VRCClassicTC_NotifySettingsChanged();
void VRCClassicTC_SetTheme(int themeId);

// ホスト側が所有する VRChat プロフィール連携。コールバックは TC のワーカースレッドで動き、
// TC やメイン UI のスレッドでは実行しない。戻り値は次のとおり。
// ReadCurrentBio: 1=成功、0=失敗。
// AppendBioMarker: 1=更新、2=登録済み、0=空き不足、-1=API／エラー。
int VRCClassicHost_ReadCurrentBio(const wchar_t* accountId,
    wchar_t* bioOut, unsigned int bioCapacity,
    wchar_t* errorOut, unsigned int errorCapacity);
int VRCClassicHost_AppendBioMarker(const wchar_t* accountId, const wchar_t* marker,
    wchar_t* bioOut, unsigned int bioCapacity,
    wchar_t* errorOut, unsigned int errorCapacity);
// 1行ずつの形式: ToxAddress(76桁の16進数)\tVRChatUserId\tDisplayName。
// 返すのはプロフィールリンクだけ。Bio 本文は保存しない。
int VRCClassicHost_ScanFriendsForTc(const wchar_t* accountId,
    wchar_t* recordsOut, unsigned int recordsCapacity,
    wchar_t* errorOut, unsigned int errorCapacity);

#ifdef __cplusplus
}
#endif
