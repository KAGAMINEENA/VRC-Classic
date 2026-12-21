#pragma once

// 言語ごとの曜日名と表示方式。
// 言語 ID は VRC Classic 内で共通: 0=繁體中文、1=日本語、2=한국어、3=英語。
namespace vrc_calendar_weekday {

inline int mode_count(int language) {
    return language == 3 ? 3 : 2;
}

inline int default_mode(int language) {
    // 繁體中文は数字の曜日、日本語は七曜の表記。
    // 韓国語は短い曜日名、英語は省略形を使う。
    switch (language) {
    case 1: case 2: case 3: return 1;
    default: return 0;
    }
}

inline int migrate_legacy_mode(int language, bool legacyPlanetary) {
    // 韓国語には旧来の CJK 惑星表記にそのまま当てはまる呼び方がない。
    // 韓国語は短い標準表記にし、英語では古い惑星表記を
    // 惑星名へ、数字の選択肢は通常の曜日略称へ置き換える。
    if (language == 2) return default_mode(language);
    if (language == 3) return legacyPlanetary ? 2 : 1;
    return legacyPlanetary ? 1 : 0;
}

inline const wchar_t* settings_key(int language) {
    switch (language) {
    case 1: return L"WeekdayDisplay_ja";
    case 2: return L"WeekdayDisplay_ko";
    case 3: return L"WeekdayDisplay_en";
    default: return L"WeekdayDisplay_zhTW";
    }
}

inline const wchar_t* option_label(int language, int mode) {
    static const wchar_t* const zh[] = {L"數字（一二三四五六日）", L"星象（日月火水木金土）"};
    static const wchar_t* const ja[] = {L"数字（一二三四五六日）", L"七曜（日月火水木金土）"};
    static const wchar_t* const ko[] = {L"전체 표기（월요일）", L"약칭（월）"};
    static const wchar_t* const en[] = {L"Full (Monday)", L"Abbreviated (Mon.)", L"Planetary (Moon)"};
    if (mode < 0 || mode >= mode_count(language)) return L"";
    switch (language) {
    case 1: return ja[mode];
    case 2: return ko[mode];
    case 3: return en[mode];
    default: return zh[mode];
    }
}

inline const wchar_t* description(int language) {
    switch (language) {
    case 1: return L"曜日見出しを数字表記または七曜表記に切り替えます。";
    case 2: return L"요일 표시는 전체 또는 약칭으로 설정할 수 있습니다.";
    case 3: return L"Choose full weekday names, abbreviations, or planetary names.";
    default: return L"星期標頭可切換數字（一二三四五六日）或星象（日月火水木金土）；日期本身不受影響。";
    }
}

inline const wchar_t* label(int language, int mode, int weekday) {
    if (weekday < 0 || weekday > 6 || mode < 0 || mode >= mode_count(language)) return L"";
    static const wchar_t* const cjkNumeric[] = {L"日",L"一",L"二",L"三",L"四",L"五",L"六"};
    static const wchar_t* const cjkPlanetary[] = {L"日",L"月",L"火",L"水",L"木",L"金",L"土"};
    static const wchar_t* const koFull[] = {L"일요일",L"월요일",L"화요일",L"수요일",L"목요일",L"금요일",L"토요일"};
    static const wchar_t* const koShort[] = {L"일",L"월",L"화",L"수",L"목",L"금",L"토"};
    static const wchar_t* const enFull[] = {L"Sunday",L"Monday",L"Tuesday",L"Wednesday",L"Thursday",L"Friday",L"Saturday"};
    static const wchar_t* const enShort[] = {L"Sun.",L"Mon.",L"Tue.",L"Wed.",L"Thu.",L"Fri.",L"Sat."};
    static const wchar_t* const enPlanetary[] = {L"Sun",L"Moon",L"Mars",L"Mercury",L"Jupiter",L"Venus",L"Saturn"};

    switch (language) {
    case 2: return mode == 1 ? koShort[weekday] : koFull[weekday];
    case 3:
        if (mode == 2) return enPlanetary[weekday];
        return mode == 1 ? enShort[weekday] : enFull[weekday];
    default: return mode == 1 ? cjkPlanetary[weekday] : cjkNumeric[weekday];
    }
}

} // 名前空間 vrc_calendar_weekday の終わり。
