#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <utility>

// Small, dependency-free protocol shared by the WebView2 DOM bridge and
// portable contract tests. All free-form text is encodeURIComponent UTF-8.
namespace VRCClassicGCKBridge {

struct Item {
    std::uint32_t id = 0;       // zero is reserved for non-clickable group headers
    wchar_t kind = L'I';        // S=server, C=channel, V=voice, P=participant, G=group
    std::wstring label;
};

struct Message {
    std::uint32_t id = 0;       // zero is reserved for date separators
    wchar_t kind = L'M';        // M=message, G=grouped continuation, S=system/interaction, D=date separator
    std::wstring author;
    std::wstring time;
    std::wstring body;
};

struct Snapshot {
    std::wstring title;
    std::wstring url;
    std::wstring guild;
    std::wstring channel;
    std::vector<Item> servers;
    std::vector<Item> channels;
    std::vector<Item> members;
    std::vector<Item> headerActions;
    std::vector<Item> composerActions;
    std::vector<Message> messages;
    std::uint32_t composerId = 0;
    std::wstring composerHint;
    std::wstring composerValue;
};

inline bool appendUtf8CodePoint(const unsigned char* bytes, std::size_t size,
    std::size_t& offset, std::wstring& output) {
    if (offset >= size) return false;
    const unsigned char first = bytes[offset++];
    std::uint32_t codePoint = 0;
    std::size_t continuation = 0;
    if (first <= 0x7Fu) codePoint = first;
    else if (first >= 0xC2u && first <= 0xDFu) { codePoint = first & 0x1Fu; continuation = 1; }
    else if (first >= 0xE0u && first <= 0xEFu) { codePoint = first & 0x0Fu; continuation = 2; }
    else if (first >= 0xF0u && first <= 0xF4u) { codePoint = first & 0x07u; continuation = 3; }
    else return false;
    if (offset + continuation > size) return false;
    for (std::size_t i = 0; i < continuation; ++i) {
        const unsigned char next = bytes[offset++];
        if ((next & 0xC0u) != 0x80u) return false;
        codePoint = (codePoint << 6) | (next & 0x3Fu);
    }
    if ((continuation == 2 && codePoint < 0x800u) ||
        (continuation == 3 && codePoint < 0x10000u) ||
        codePoint > 0x10FFFFu ||
        (codePoint >= 0xD800u && codePoint <= 0xDFFFu)) return false;
    if (sizeof(wchar_t) == 2 && codePoint > 0xFFFFu) {
        codePoint -= 0x10000u;
        output.push_back(static_cast<wchar_t>(0xD800u + (codePoint >> 10)));
        output.push_back(static_cast<wchar_t>(0xDC00u + (codePoint & 0x3FFu)));
    } else output.push_back(static_cast<wchar_t>(codePoint));
    return true;
}

inline int hexValue(wchar_t ch) {
    if (ch >= L'0' && ch <= L'9') return static_cast<int>(ch - L'0');
    if (ch >= L'a' && ch <= L'f') return static_cast<int>(ch - L'a' + 10);
    if (ch >= L'A' && ch <= L'F') return static_cast<int>(ch - L'A' + 10);
    return -1;
}

inline bool decodeURIComponent(const std::wstring& input, std::wstring& output) {
    std::string bytes;
    bytes.reserve(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) {
        if (input[i] == L'%') {
            if (i + 2 >= input.size()) return false;
            const int hi = hexValue(input[i + 1]);
            const int lo = hexValue(input[i + 2]);
            if (hi < 0 || lo < 0) return false;
            bytes.push_back(static_cast<char>((hi << 4) | lo));
            i += 2;
        } else if (static_cast<std::uint32_t>(input[i]) <= 0x7Fu) {
            bytes.push_back(static_cast<char>(input[i]));
        } else return false;
    }
    output.clear();
    const auto* data = reinterpret_cast<const unsigned char*>(bytes.data());
    std::size_t offset = 0;
    while (offset < bytes.size()) if (!appendUtf8CodePoint(data, bytes.size(), offset, output)) return false;
    return true;
}

inline std::vector<std::wstring> split(const std::wstring& input, wchar_t delimiter) {
    std::vector<std::wstring> fields;
    std::size_t begin = 0;
    for (;;) {
        const std::size_t end = input.find(delimiter, begin);
        if (end == std::wstring::npos) { fields.emplace_back(input.substr(begin)); break; }
        fields.emplace_back(input.substr(begin, end - begin));
        begin = end + 1;
    }
    return fields;
}

inline bool parseUnsigned(const std::wstring& value, std::uint32_t& result, bool allowZero) {
    if (value.empty()) return false;
    std::uint32_t parsed = 0;
    for (wchar_t ch : value) {
        if (ch < L'0' || ch > L'9') return false;
        const std::uint32_t digit = static_cast<std::uint32_t>(ch - L'0');
        if (parsed > (UINT32_MAX - digit) / 10u) return false;
        parsed = parsed * 10u + digit;
    }
    if (!allowZero && parsed == 0) return false;
    result = parsed;
    return true;
}

inline bool parseItems(const std::wstring& wire, std::vector<Item>& items,
    std::size_t limit = 80) {
    items.clear();
    if (wire.empty()) return true;
    for (const auto& record : split(wire, L'|')) {
        if (record.empty()) continue;
        const auto fields = split(record, L',');
        if (fields.size() != 3 || fields[1].size() != 1) return false;
        Item item;
        if (!parseUnsigned(fields[0], item.id, true)) return false;
        item.kind = fields[1][0];
        if (!decodeURIComponent(fields[2], item.label)) return false;
        if (item.label.empty()) continue;
        if (item.id == 0 && item.kind != L'G') return false;
        items.push_back(std::move(item));
        if (items.size() >= limit) break;
    }
    return true;
}

inline bool parseMessages(const std::wstring& wire, std::vector<Message>& messages,
    std::size_t limit = 40) {
    messages.clear();
    if (wire.empty()) return true;
    for (const auto& record : split(wire, L'|')) {
        if (record.empty()) continue;
        const auto fields = split(record, L',');
        if (fields.size() != 5 || fields[1].size() != 1) return false;
        Message message;
        if (!parseUnsigned(fields[0], message.id, true)) return false;
        message.kind = fields[1][0];
        if (message.kind != L'M' && message.kind != L'G' && message.kind != L'S' && message.kind != L'D') return false;
        if (!decodeURIComponent(fields[2], message.author) ||
            !decodeURIComponent(fields[3], message.time) ||
            !decodeURIComponent(fields[4], message.body)) return false;
        if (message.kind == L'D') {
            if (message.id != 0 || message.author.empty()) return false;
        } else if (message.id == 0) return false;
        if (message.author.size() > 120 || message.time.size() > 80 || message.body.size() > 2400) return false;
        messages.push_back(std::move(message));
        if (messages.size() >= limit) break;
    }
    return true;
}

inline bool parseSnapshot(const std::wstring& payload, Snapshot& snapshot) {
    const auto fields = split(payload, L'\t');
    if (fields.size() != 14 || fields[0] != L"P") return false;
    Snapshot parsed;
    if (!decodeURIComponent(fields[1], parsed.title) ||
        !decodeURIComponent(fields[2], parsed.url) ||
        !decodeURIComponent(fields[3], parsed.guild) ||
        !decodeURIComponent(fields[4], parsed.channel) ||
        !parseItems(fields[5], parsed.servers, 30) ||
        !parseItems(fields[6], parsed.channels, 120) ||
        !parseItems(fields[7], parsed.members, 100) ||
        !parseItems(fields[8], parsed.headerActions, 60) ||
        !parseItems(fields[9], parsed.composerActions, 30) ||
        !parseMessages(fields[10], parsed.messages, 40) ||
        !parseUnsigned(fields[11], parsed.composerId, true) ||
        !decodeURIComponent(fields[12], parsed.composerHint) ||
        !decodeURIComponent(fields[13], parsed.composerValue)) return false;
    if (parsed.composerHint.size() > 200 || parsed.composerValue.size() > 5000) return false;
    snapshot = std::move(parsed);
    return true;
}

} // namespace VRCClassicGCKBridge
