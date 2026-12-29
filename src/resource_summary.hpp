#pragma once

#include <string>
#include <string_view>
#include "field_search.hpp"
#include "i18n.hpp"

struct RiziaResource {
    const wchar_t* name;
    const wchar_t* balanceLabel;
    const char* stock;
    const char* turnTotal;
    const char* cap;
    const char* modifierPrefix;
    const wchar_t* turnUnit;
};

// Stock, calculated totals and HUD limits are separate numbers in the save.
inline constexpr RiziaResource riziaResources[] = {
    {L"预算", L"当前预算", "RiziaDLC.Resources_Budget", "RiziaDLC.Resources_BudgetModifiersTotal",
     "RiziaDLC.Rizia_HUDStat_Budget_Max", "RiziaDLC.Budget_Modifier_", L"BPT"},
    {L"权威", L"当前权威", "RiziaDLC.Resources_Authority", "RiziaDLC.Resources_AuthorityModifiersTotal",
     "RiziaDLC.Rizia_HUDStat_Authority_Max", "RiziaDLC.Authority_Modifier_", L"APT"},
    {L"能源", L"当前能源", "RiziaDLC.Resources_Energy", "RiziaDLC.Resources_EnergyModifiersTotal",
     "RiziaDLC.Rizia_HUDStat_Energy_Max", "RiziaDLC.Energy_Modifier_", L"EPT"}
};

// A guide's signed amount describes a contribution; only its unit identifies
// the saved per-turn total. Never interpret the amount as the field's value.
inline const char* riziaTurnSearchKey(std::wstring_view query) {
    if (!query.empty() && (query.front()==L'+' || query.front()==L'-' || query.front()==L'\u2212')) {
        query.remove_prefix(1);
        const auto digits=query.find_first_not_of(L"0123456789");
        if (digits==0 || digits==query.npos) return nullptr;
        query=field_search::trimmed(query.substr(digits));
    }
    if (query.size()!=3) return nullptr;
    for (const auto& resource:riziaResources)
        if (_wcsnicmp(query.data(),resource.turnUnit,3)==0) return resource.turnTotal;
    return nullptr;
}

inline constexpr char sordlandPublicOpinion[] = "BaseGame.Public_Opinion";
inline constexpr char riziaPublicOpinion[] = "RiziaDLC.Country_PublicOpinion";

// A guide can quote a balance (4GB) or a change (+2 GB). The number
// identifies neither the stored value nor an edit to perform.
inline const char* sordlandGuideKey(std::wstring_view query) {
    if (query.size()==2 && _wcsnicmp(query.data(),L"ED",2)==0) return "BaseGame.Economy";
    if (query.empty()) return nullptr;
    if (query.front()==L'+' || query.front()==L'-' || query.front()==L'\u2212') query.remove_prefix(1);
    const auto digits=query.find_first_not_of(L"0123456789");
    if (digits==0 || digits==query.npos) return nullptr;
    const auto unit=field_search::trimmed(query.substr(digits));
    if (unit.size()!=2) return nullptr;
    if (_wcsnicmp(unit.data(),L"GB",2)==0) return "BaseGame.GovernmentBudget";
    if (_wcsnicmp(unit.data(),L"PW",2)==0) return "BaseGame.PersonalWealth";
    if (_wcsnicmp(unit.data(),L"ED",2)==0) return "BaseGame.Economy";
    return nullptr;
}

inline std::wstring resourceSearchAliases(std::string_view key) {
    if (key == "MediaStory.Compass_Truth" || key == "MediaStory.Compass_Edge" ||
        key == "MediaStory.CorrespondentFeedback_ScoreReports_Enabled" ||
        key == "MediaStory.Turn3_Admit_PastRelationship") {
        std::wstring tags = L"Build 220|Patch 2|补丁2|補丁2|";
        if (key == "MediaStory.Compass_Truth") return tags + L"罗盘真实|罗盘真相|compass truth";
        if (key == "MediaStory.Compass_Edge") return tags + L"罗盘煽情|罗盘猎奇|compass edge";
        if (key == "MediaStory.Turn3_Admit_PastRelationship") return tags + L"第3回合|旧情|前任|雷娜塔|Renata|阿丽娜|Alina";
        return tags + L"记者评分|特派员|反馈报告|score reports";
    }
    if (key == "MediaStory.Turn03_AN_TapeSupply") return L"录音带|磁带|录音余量|tape supply";
    if (key == "MediaStory.TV_Rating") return L"收视率|收視率|收视分值|TV ratings|audience score";
    if (key == "MediaStory.TV_Rating_DangerThreshold") return L"收视红线|收視紅線|收视目标|ratings target";
    if (key == "MediaStory.Sponsorship_DealCount") return L"赞助合同|贊助合約|赞助数量|sponsor count";
    if (key == "MediaStory.Renata_Reinstated") return L"雷娜塔回归|雷娜塔复聘|Renata rehired";
    if (key == "MediaStory.NewDirector_Renata") return L"雷娜塔升职|雷娜塔台长|Renata director";
    if (key == "MediaStoryIsolated.Epilogue_Renata_Left") return L"雷娜塔离开|雷娜塔离职|Renata departure";
    if (key == "MediaStoryUI.Compass_Player_X") return L"结局坐标X|罗盘X|结局定位|compass X";
    if (key == "MediaStoryUI.Compass_Player_Y") return L"结局坐标Y|罗盘Y|结局定位|compass Y";
    if (key == "BaseGame.GovernmentBudget") return L"GB";
    if (key == "BaseGame.PersonalWealth") return L"PW";
    if (key == "BaseGame.Economy") return L"Economic Development|经济发展";
    if (key == sordlandPublicOpinion || key == riziaPublicOpinion)
        return L"民意|支持率|民调|民調|public approval|PO";
    if (key.compare(0, 9, "RiziaDLC.") != 0) return {};
    for (const auto& resource : riziaResources) {
        const std::wstring name = resource.name;
        if (key == resource.stock)
            return L"当前" + name + L"|现有" + name + L"|" + name + L"余额|" + name + L"餘額|" + name
                 + L"库存|balance|stock|on hand|" + tr(resource.balanceLabel);
        if (key == resource.cap)
            return name + L"容量|最大" + name + L"|" + name + L"最大值|cap|capacity|limit";
        if (key == resource.turnTotal)
            return L"每回合" + name + L"收入|" + name + L"每回合收入|" + name + L"产量|每回合"
                 + name + L"净变化|回合净变化|per turn|income|net change|" + tr(L"每回合");
        if (key.compare(0, std::char_traits<char>::length(resource.modifierPrefix), resource.modifierPrefix) == 0)
            return L"每回合" + name + L"来源|" + name + L"修正项|" + name + L"收支明细|modifier|breakdown";
    }
    return {};
}

inline std::wstring turnDelta(const std::wstring& raw) {
    if (raw.empty()) return L"—";
    if (raw.front() == L'-' || raw.front() == L'+') return raw;
    const auto nonzero = raw.find_first_of(L"123456789");
    return nonzero < raw.find_first_of(L"eE") ? L"+" + raw : raw;
}
