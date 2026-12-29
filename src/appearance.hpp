#pragma once

namespace Theme {
constexpr int count = 4;
constexpr int fjordIndex = 2;
constexpr int menuBase = 16320;
constexpr wchar_t settingsKey[] = L"Software\\SuzerainSaveStudio";

struct Palette {
    COLORREF bg, sidebar, panel, input, line, text, muted, dim;
    COLORREF select, accent, accentHover, accentInk, onAccent, focus;
    COLORREF sideText, sideMuted, sideLine, sideHover, stripe, head, hover;
    COLORREF status, blue, red;
};
constexpr COLORREF rgb(unsigned hex) { return RGB(hex >> 16, hex >> 8, hex); }

inline constexpr Palette palettes[count] = {
    {rgb(0xFAF9F6),rgb(0xF2EFE8),rgb(0xFFFEFC),rgb(0xFFFFFF),rgb(0xDEDAD2),rgb(0x2C2926),rgb(0x655E56),rgb(0x6F685F),
     rgb(0xF4E6DA),rgb(0xA44D32),rgb(0x89402A),rgb(0x814029),rgb(0xFFFFFF),rgb(0x98462F),
     rgb(0x38332D),rgb(0x625B51),rgb(0xE1DCD2),rgb(0xEAE4D9),rgb(0xFAF8F4),rgb(0xF3F0E9),rgb(0xF1EDE5),
     rgb(0x486957),rgb(0x496779),rgb(0x994B40)},
    {rgb(0xF7FAF8),rgb(0xEFF6F1),rgb(0xFFFFFF),rgb(0xFFFFFF),rgb(0xDDE7E0),rgb(0x24332C),rgb(0x52645A),rgb(0x617268),
     rgb(0xE3F1E8),rgb(0x327055),rgb(0x275B44),rgb(0x285D46),rgb(0xFFFFFF),rgb(0x347558),
     rgb(0x243C2E),rgb(0x52655A),rgb(0xDDE8DF),rgb(0xE3EEE6),rgb(0xF7FAF8),rgb(0xF0F6F2),rgb(0xEAF2EC),
     rgb(0x366A4B),rgb(0x466A76),rgb(0x944B40)},
    {rgb(0xF3F5F9),rgb(0xE9EFF8),rgb(0xFFFFFF),rgb(0xFFFFFF),rgb(0xDBE0EA),rgb(0x182136),rgb(0x515E73),rgb(0x616E82),
     rgb(0xE0EDFF),rgb(0x0963D4),rgb(0x0753B6),rgb(0x074FAF),rgb(0xFFFFFF),rgb(0x0B65D4),
     rgb(0x15243C),rgb(0x455573),rgb(0xCAD4E2),rgb(0xDBE7F9),rgb(0xEEF1F6),rgb(0xF1F4F9),rgb(0xEAF1FA),
     rgb(0x217052),rgb(0x295DAF),rgb(0xB33335)},
    {rgb(0x14161C),rgb(0x20242D),rgb(0x22252E),rgb(0x191D25),rgb(0x393E4B),rgb(0xF5F6FA),rgb(0xBDC5D4),rgb(0xA1ABBE),
     rgb(0x213D65),rgb(0x84B9FF),rgb(0xA5CEFF),rgb(0xA6CCFF),rgb(0x101C2C),rgb(0x89BEFF),
     rgb(0xEFF4FD),rgb(0xBECBDD),rgb(0x3B4354),rgb(0x303C50),rgb(0x303540),rgb(0x2B303B),rgb(0x323845),
     rgb(0x79D7B2),rgb(0xA9C7FF),rgb(0xFF998F)}
};

inline int selected = fjordIndex;
inline Palette colors = palettes[fjordIndex];
inline const COLORREF &bg=colors.bg, &sidebar=colors.sidebar, &panel=colors.panel, &input=colors.input,
    &line=colors.line, &text=colors.text, &muted=colors.muted, &dim=colors.dim,
    &accent=colors.accent, &accentHover=colors.accentHover, &accentInk=colors.accentInk, &onAccent=colors.onAccent,
    &focus=colors.focus, &sideText=colors.sideText, &sideMuted=colors.sideMuted, &sideLine=colors.sideLine,
    &sideHover=colors.sideHover, &stripe=colors.stripe, &head=colors.head, &hover=colors.hover, &status=colors.status,
    &gold=colors.accent, &goldDark=colors.accentInk, &blue=colors.blue, &green=colors.status, &red=colors.red;
inline const COLORREF& select = colors.select;

inline bool valid(int id) { return id >= 0 && id < count; }
inline int index() { return selected; }
inline bool dark() { return selected == 3; }
inline void use(int id) {
    selected = valid(id) ? id : fjordIndex;
    colors = palettes[selected];
}
inline int stored() {
    DWORD value = 0, bytes = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, settingsKey, L"Appearance", RRF_RT_REG_DWORD,
                     nullptr, &value, &bytes) != ERROR_SUCCESS || value >= count)
        return fjordIndex;
    return static_cast<int>(value);
}
inline void load() { use(stored()); }
inline bool save(int id) {
    if (!valid(id)) return false;
    DWORD value = static_cast<DWORD>(id);
    return RegSetKeyValueW(HKEY_CURRENT_USER, settingsKey, L"Appearance", REG_DWORD,
                           &value, sizeof(value)) == ERROR_SUCCESS;
}

struct Names { const wchar_t* label; const wchar_t* skins[count]; };
inline constexpr Names translations[] = {
    {L"外观",{L"暖纸",L"林间",L"雾蓝",L"午夜"}},
    {L"外觀",{L"暖紙",L"林間",L"霧藍",L"午夜"}},
    {L"Appearance",{L"Paper",L"Forest",L"Fjord",L"Midnight"}},
    {L"外観",{L"ペーパー",L"森林",L"フィヨルド",L"真夜中"}},
    {L"테마",{L"종이",L"숲",L"피오르",L"한밤"}},
    {L"Design",{L"Papier",L"Wald",L"Fjord",L"Mitternacht"}},
    {L"Apparence",{L"Papier",L"Forêt",L"Fjord",L"Minuit"}},
    {L"Apariencia",{L"Papel",L"Bosque",L"Fiordo",L"Medianoche"}},
    {L"Aparência",{L"Papel",L"Floresta",L"Fiorde",L"Meia-noite"}},
    {L"Оформление",{L"Бумага",L"Лес",L"Фьорд",L"Полночь"}},
    {L"Görünüm",{L"Kâğıt",L"Orman",L"Fiyort",L"Gece yarısı"}}
};
inline const wchar_t* label() { return translations[i18n::language].label; }
inline const wchar_t* name(int id) { return translations[i18n::language].skins[valid(id) ? id : fjordIndex]; }
inline int radius(int paperRadius) {
    if(paperRadius <= 7) return paperRadius;
    if(selected == fjordIndex) return std::clamp(paperRadius - 2, 7, 14);
    if(selected == 1) return paperRadius + 3;
    return paperRadius;
}
inline void caption(HWND w) {
    BOOL useDark = dark();
    DwmSetWindowAttribute(w,DWMWA_USE_IMMERSIVE_DARK_MODE,&useDark,sizeof(useDark));
    DwmSetWindowAttribute(w,DWMWA_CAPTION_COLOR,&bg,sizeof(bg));
    DwmSetWindowAttribute(w,DWMWA_TEXT_COLOR,&text,sizeof(text));
}
}
