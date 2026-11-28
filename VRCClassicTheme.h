#pragma once
#ifndef VRC_CLASSIC_THEME_H
#define VRC_CLASSIC_THEME_H

#include <windows.h>

enum VrcClassicThemeId {
    VRC_THEME_CLASSIC = 0,
    VRC_THEME_VALENTINE = 1
};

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
    if (themeId == VRC_THEME_VALENTINE) {
        // Harmonized Valentine palette: warm rose surfaces, readable plum text,
        // soft pink selection, and one consistent border tone across controls.
        return {
            RGB(255, 235, 239), // window / wallpaper base
            RGB(255, 246, 248), // content surface
            RGB(250, 226, 235), // alternate rows and section headers
            RGB(88, 56, 69),    // primary text
            RGB(151, 112, 128), // secondary text
            RGB(235, 174, 193), // caption / accent
            RGB(109, 55, 76),   // caption text
            RGB(211, 158, 176), // common border
            RGB(245, 218, 228), // highlight border
            RGB(244, 232, 236), // disabled surface
            RGB(174, 146, 157), // disabled text
            RGB(244, 205, 220), // selection
            RGB(86, 47, 64)     // selected text
        };
    }
    return {
        GetSysColor(COLOR_BTNFACE),
        GetSysColor(COLOR_WINDOW),
        GetSysColor(COLOR_BTNFACE),
        GetSysColor(COLOR_WINDOWTEXT),
        GetSysColor(COLOR_GRAYTEXT),
        GetSysColor(COLOR_ACTIVECAPTION),
        GetSysColor(COLOR_CAPTIONTEXT),
        GetSysColor(COLOR_3DSHADOW),
        GetSysColor(COLOR_3DHIGHLIGHT),
        GetSysColor(COLOR_BTNFACE),
        GetSysColor(COLOR_GRAYTEXT),
        GetSysColor(COLOR_HIGHLIGHT),
        GetSysColor(COLOR_HIGHLIGHTTEXT)
    };
}

#endif
