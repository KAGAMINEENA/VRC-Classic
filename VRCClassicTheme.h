#pragma once
#ifndef VRC_CLASSIC_THEME_H
#define VRC_CLASSIC_THEME_H

#include <windows.h>

enum VrcClassicThemeId {
    VRC_THEME_CLASSIC = 0,
    VRC_THEME_VALENTINE = 1,
    VRC_THEME_XMAS2008BLUE = 2,
    VRC_THEME_PUMPKIN = 3,
    VRC_THEME_SUMMER2008 = 4,
    VRC_THEME_SPRINGTIME = 5,
    VRC_THEME_MONEYTWINS = 6,
    VRC_THEME_DARKSIDE = 7,
    VRC_THEME_OFFICE2007PINK = 8,
    VRC_THEME_CARAMEL = 9,
    VRC_THEME_NANASAKI = 10,
    VRC_THEME_XMAS_SP = 11, // 隠し季節テーマ。WindowsUI のレイアウトに、Classic 風の季節飾りを合わせる。
    VRC_THEME_COUNT = 12
};

inline bool VrcClassicIsThemeIdValid(int themeId) {
    return themeId >= VRC_THEME_CLASSIC && themeId < VRC_THEME_COUNT;
}

inline bool VrcClassicIsCustomTheme(int themeId) {
    return VrcClassicIsThemeIdValid(themeId) && themeId != VRC_THEME_CLASSIC;
}

inline const wchar_t* VrcClassicThemeName(int themeId) {
    switch (themeId) {
    case VRC_THEME_VALENTINE: return L"VALENTINE";
    case VRC_THEME_XMAS2008BLUE: return L"XMAS2008BLUE";
    case VRC_THEME_PUMPKIN: return L"PUMPKIN";
    case VRC_THEME_SUMMER2008: return L"SUMMER2008";
    case VRC_THEME_SPRINGTIME: return L"SPRINGTIME";
    case VRC_THEME_MONEYTWINS: return L"MONEYTWINS";
    case VRC_THEME_DARKSIDE: return L"DARKSIDE";
    case VRC_THEME_OFFICE2007PINK: return L"OFFICE2007PINK";
    case VRC_THEME_CARAMEL: return L"CARAMEL";
    case VRC_THEME_NANASAKI: return L"✙747✙";
    case VRC_THEME_XMAS_SP: return L"XMAS.SP";
    default: return L"WindowsUI";
    }
}

struct VrcThemePalette {
    COLORREF window;
    COLORREF surface;
    COLORREF surfaceAlt;
    COLORREF text;
    COLORREF mutedText;
    COLORREF header;
    COLORREF headerText;
    COLORREF border;
    COLORREF borderHighlight;
    COLORREF disabledSurface;
    COLORREF disabledText;
    COLORREF selection;
    COLORREF selectionText;
};

inline VrcThemePalette VrcClassicGetThemePalette(int themeId) {
    switch (themeId) {
    case VRC_THEME_VALENTINE:
        return { RGB(255,235,239), RGB(255,246,248), RGB(250,226,235), RGB(88,56,69), RGB(151,112,128),
            RGB(235,174,193), RGB(109,55,76), RGB(211,158,176), RGB(245,218,228), RGB(244,232,236),
            RGB(174,146,157), RGB(244,205,220), RGB(86,47,64) };
    case VRC_THEME_XMAS2008BLUE:
        return { RGB(230,241,250), RGB(250,253,255), RGB(222,237,249), RGB(24,43,63), RGB(53,77,101),
            RGB(86,142,190), RGB(9,35,65), RGB(135,174,207), RGB(195,222,242), RGB(235,243,249),
            RGB(145,164,181), RGB(190,220,244), RGB(30,59,87) };
    case VRC_THEME_PUMPKIN:
        return { RGB(248,237,215), RGB(255,250,235), RGB(245,226,184), RGB(75,55,32), RGB(112,82,43),
            RGB(201,139,34), RGB(47,29,8), RGB(171,119,42), RGB(235,194,110), RGB(245,237,220),
            RGB(159,140,111), RGB(243,197,104), RGB(73,48,18) };
    case VRC_THEME_SUMMER2008:
        return { RGB(222,245,248), RGB(250,255,255), RGB(218,241,242), RGB(25,59,67), RGB(40,75,82),
            RGB(75,169,181), RGB(13,54,62), RGB(120,190,196), RGB(194,231,233), RGB(233,246,246),
            RGB(143,168,170), RGB(173,224,226), RGB(28,75,82) };
    case VRC_THEME_SPRINGTIME:
        return { RGB(235,245,221), RGB(252,255,246), RGB(229,241,205), RGB(40,60,30), RGB(61,85,44),
            RGB(136,179,91), RGB(41,66,18), RGB(160,190,125), RGB(211,232,177), RGB(241,246,231),
            RGB(155,169,140), RGB(204,229,159), RGB(47,74,34) };
    case VRC_THEME_MONEYTWINS:
        return { RGB(226,239,251), RGB(250,253,255), RGB(222,235,249), RGB(29,50,78), RGB(53,78,109),
            RGB(76,139,204), RGB(8,32,62), RGB(128,171,215), RGB(198,222,246), RGB(236,244,251),
            RGB(147,166,187), RGB(185,215,244), RGB(28,57,89) };
    case VRC_THEME_DARKSIDE:
        // チャコールとアンティークゴールドの雰囲気は残しつつ、補助文字や枠の明るさを上げる。
        // 薄いラベル、無効状態のコントロール、情報量の多いプロフィール行を読みやすくするため。
        return { RGB(27,28,32), RGB(43,44,49), RGB(59,60,66), RGB(255,255,250), RGB(247,244,233),
            RGB(105,84,38), RGB(255,255,250), RGB(153,145,122), RGB(245,211,132), RGB(68,69,75),
            RGB(238,235,224), RGB(194,158,78), RGB(24,21,14) };
    case VRC_THEME_OFFICE2007PINK:
        return { RGB(249,236,243), RGB(255,250,253), RGB(246,226,237), RGB(85,55,72), RGB(143,108,130),
            RGB(205,151,181), RGB(91,54,78), RGB(188,143,169), RGB(242,210,229), RGB(246,236,242),
            RGB(166,145,158), RGB(239,203,224), RGB(86,48,72) };
    case VRC_THEME_CARAMEL:
        return { RGB(244,237,219), RGB(255,252,241), RGB(241,231,207), RGB(80,66,47), RGB(105,86,58),
            RGB(198,165,100), RGB(63,45,22), RGB(179,155,115), RGB(231,211,166), RGB(245,240,226),
            RGB(163,151,129), RGB(226,206,157), RGB(75,56,30) };
    case VRC_THEME_XMAS_SP:
        // 深い常緑色のデスクトップ、ろうそくのような暖かい文字色、アンティーク真鍮の
        // 枠、ベルベットレッドの選択色。作業領域全体は暗めに保つ。
        return { RGB(16,31,24), RGB(25,43,33), RGB(34,55,41), RGB(248,241,218), RGB(202,194,164),
            RGB(7,56,34), RGB(255,224,151), RGB(139,100,47), RGB(231,190,96), RGB(42,49,39),
            RGB(168,159,130), RGB(126,20,34), RGB(255,239,196) };
    case VRC_THEME_NANASAKI:
        // NEEDY GIRL OVERDOSE を思わせる疑似デスクトップ配色。ラベンダー／ピンクの
        // ウィンドウ、深い紫の枠、強いマゼンタ、シアンのフォーカス表示。
        // Win32 コントロール自体はそのまま使い、色と状態の見た目だけを変える。
        return { RGB(239,216,249), RGB(255,247,255), RGB(247,216,244), RGB(47,13,72), RGB(91,45,116),
            RGB(250,91,193), RGB(55,14,78), RGB(105,43,143), RGB(31,211,242), RGB(232,215,239),
            RGB(122,99,137), RGB(255,76,184), RGB(47,13,72) };
    default:
        return {
            GetSysColor(COLOR_BTNFACE), GetSysColor(COLOR_WINDOW), GetSysColor(COLOR_BTNFACE),
            GetSysColor(COLOR_WINDOWTEXT), GetSysColor(COLOR_GRAYTEXT), GetSysColor(COLOR_ACTIVECAPTION),
            GetSysColor(COLOR_CAPTIONTEXT), GetSysColor(COLOR_3DSHADOW), GetSysColor(COLOR_3DHIGHLIGHT),
            GetSysColor(COLOR_BTNFACE), GetSysColor(COLOR_GRAYTEXT), GetSysColor(COLOR_HIGHLIGHT),
            GetSysColor(COLOR_HIGHLIGHTTEXT)
        };
    }
}

#endif
