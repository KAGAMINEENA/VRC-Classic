#pragma once

#include <cstddef>
#include <cwctype>
#include <string>

// One shared parser is used by the host-side VRChat API scanner and the
// embedded TC UI. Keep compatibility rules in one place so the two paths
// cannot disagree about whether a Bio already contains a marker.
namespace VrcClassicTcBioMarker {

inline bool equalInsensitive(wchar_t left, wchar_t right) {
    return std::towlower(left) == std::towlower(right);
}

inline bool isHexAddress(const std::wstring& value) {
    if (value.size() != 76) return false;
    for (wchar_t c : value) {
        const wchar_t lower = static_cast<wchar_t>(std::towlower(c));
        if (!((lower >= L'0' && lower <= L'9') || (lower >= L'a' && lower <= L'f'))) return false;
    }
    return true;
}

inline std::wstring idFromMarker(const std::wstring& marker) {
    // Current: <MNATC/<76 hex>/USR>
    // Legacy:  <MNATC\<76 hex>\USR>
    // Mixed separator variants are also accepted for robust migration.
    if (marker.size() != 88) return L"";
    const wchar_t prefix[] = L"<MNATC";
    for (size_t i = 0; i < 6; ++i)
        if (!equalInsensitive(marker[i], prefix[i])) return L"";
    if ((marker[6] != L'/' && marker[6] != L'\\') ||
        (marker[83] != L'/' && marker[83] != L'\\') ||
        !equalInsensitive(marker[84], L'U') ||
        !equalInsensitive(marker[85], L'S') ||
        !equalInsensitive(marker[86], L'R') || marker[87] != L'>') return L"";

    std::wstring id = marker.substr(7, 76);
    if (!isHexAddress(id)) return L"";
    for (wchar_t& c : id) c = static_cast<wchar_t>(std::towlower(c));
    return id;
}

inline bool findId(const std::wstring& bio, std::wstring& idOut) {
    idOut.clear();
    size_t position = 0;
    while (position < bio.size()) {
        position = bio.find(L'<', position);
        if (position == std::wstring::npos || position + 88 > bio.size()) break;
        const std::wstring candidate = bio.substr(position, 88);
        const std::wstring id = idFromMarker(candidate);
        if (!id.empty()) {
            idOut = id;
            return true;
        }
        ++position;
    }
    return false;
}

} // namespace VrcClassicTcBioMarker
