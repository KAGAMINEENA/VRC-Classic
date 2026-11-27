#include "../TC/TCBioMarker.h"
#include <cassert>
#include <iostream>

static std::wstring makeMarker(wchar_t left, wchar_t right) {
    const std::wstring id = L"0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789ABCDEF0123456789AB";
    assert(id.size() == 76);
    return std::wstring(L"<MNATC") + left + id + right + L"USR>";
}

int main() {
    const std::wstring slash = makeMarker(L'/', L'/');
    const std::wstring legacy = makeMarker(L'\\', L'\\');
    const std::wstring mixedLeft = makeMarker(L'\\', L'/');
    const std::wstring mixedRight = makeMarker(L'/', L'\\');
    const std::wstring expected = L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789ab";

    for (const std::wstring* marker : {&slash, &legacy, &mixedLeft, &mixedRight}) {
        assert(VrcClassicTcBioMarker::idFromMarker(*marker) == expected);
        std::wstring found;
        assert(VrcClassicTcBioMarker::findId(L"existing text\r\n" + *marker + L"\r\nend", found));
        assert(found == expected);
    }

    std::wstring invalid = slash;
    invalid[20] = L'G';
    assert(VrcClassicTcBioMarker::idFromMarker(invalid).empty());
    invalid = slash;
    invalid[87] = L'!';
    assert(VrcClassicTcBioMarker::idFromMarker(invalid).empty());
    std::wstring notFound;
    assert(!VrcClassicTcBioMarker::findId(L"no marker here", notFound));

    std::wcout << L"TC Bio marker parser: 4 separator variants + 3 negative cases passed.\n";
    return 0;
}
