#include "../src/i18n.hpp"
#include "../src/field_catalog.hpp"
#include <iostream>
#include <stdexcept>
int main(){int checks=0;auto check=[&](bool value,const char* msg){++checks;if(!value)throw std::runtime_error(msg);};
for(const auto& row:i18n::dictionary())check(row.second.text.size()==10,"translation row size");
for(int lang=0;lang<11;++lang){i18n::setLanguage(lang);check(!tr(L"选择存档").empty(),"save picker");check(!tr(L"Economy").empty(),"economy");check(!tr(L"Unsupported campaign.").empty(),"error");check(tr(L"C:\\预算\\游戏.json")==L"C:\\预算\\游戏.json","path preservation");check(tr(L"BaseGame.GovernmentBudget")==L"BaseGame.GovernmentBudget","key preservation");check(tr(L"我的战役名称")==L"我的战役名称","campaign preservation");}
for(int lang=0;lang<11;++lang){
 i18n::setLanguage(lang);
 const wchar_t* patchReasons[] = {
  L"Unknown, foreign-story or non-editable field",
  L"Enter a whole number for this field",
  L"Boolean fields accept only true or false",
  L"Replacement number is too long",
  L"Enter a finite decimal number, not text or an expression",
  L"Number exceeds the allowed magnitude 2147483647",
  L"Number must be finite and within -2147483647 to 2147483647",
  L"Enter a nonnegative integer."
 };
 const std::wstring heading = L"修改方案没有处理完成。";
 const std::wstring field = L"BaseGame.GovernmentBudget";
 for (const auto* reason : patchReasons) {
  const auto localized = tr(reason);
  check(!localized.empty() && (lang == 2 || localized != reason), "localized patch error");
  check(tr(heading + L"\r\n\r\n" + reason + L"\r\n" + field) ==
        tr(heading) + L"\r\n\r\n" + localized + L"\r\n" + field, "raw patch key below translated reason");
 }
 check(tr(L"修改预览  3")==tr(L"修改预览")+L"  3","numeric caption");
 check(tr(L"Campaign")==tr(L"战役")&&tr(L"Campaign")!=tr(L"类型"),"picker campaign header names its content");
 for(const auto* defs:{&baseDefs,&riziaDefs,&neutralLensDefs})for(const auto& def:*defs){
  std::wstring source=def.label,expected=source;
  if(lang<=1){expected=fieldZh(source.c_str());if(lang==1)expected=i18n::traditional(expected);}
  else if(lang>=3){expected=fieldWest(source,lang);expected=fieldEast(expected,lang);}
  auto known=i18n::dictionary().find(source);if(known!=i18n::dictionary().end())expected=i18n::entryText(known->second);
  check(tr(source)==expected,"field map integration");
  check(!tr(source).empty(),"nonempty field label");
  check(!tr(def.help).empty(),"nonempty field help");
 }
}
i18n::setLanguage(6);check(tr(L"搜索项目或存档字段")==L"Rechercher un champ","French search placeholder");
i18n::setLanguage(2);
i18n::setLanguage(0);check(tr(L"Economy")==L"经济","English key to Chinese");check(tr(L"Military expansion")==std::wstring(fieldZh(L"Military expansion")),"field translation");
i18n::setLanguage(2);check(tr(L"3 个存档 · 最新在前 · 部分文件无法读取")==L"3 saves · newest first · some files unreadable","composed status");
check(tr(L"目标：\r\nC:\\游戏\\预算.json\r\n\r\n保存前自动备份。")==L"Target:\r\nC:\\游戏\\预算.json\r\n\r\nA backup is created before saving.","multiline paths");
const wchar_t* texts[]={
L" · 已到搜索上限",
L" · 部分文件无法读取",
L" 个存档 · 最新在前",
L" 项即将保存",
L"Ctrl+L  选择存档     Ctrl+O  手动打开\r\n",
L"Ctrl+R  重新载入     Ctrl+Z / Y  撤销 / 重做\r\n",
L"Ctrl+S  修改预览     Ctrl+F  搜索字段\r\n",
L"Enter  应用输入\r\n\r\n",
L"Windows 无法替换存档，原档和备份仍保留：",
L"Windows 错误",
L"\r\n\r\n保存前自动备份。",
L"\r\n\r\n注意：战役名称与当前存档不同。",
L"false / 否",
L"true / 是",
L"上限 ",
L"不能低于当前或待保存的库存。请调整库存或上限。",
L"仅修改此字段，剧情条件不联动。",
L"使用\r\n\r\n",
L"使用指南",
L"保存为",
L"保存到原档",
L"保存前退出游戏，保存后在游戏中重新读档。\r\n",
L"已保存并校验备份。请回到游戏主菜单，手动读取这份存档。",
L"保存没有完成。\r\n\r\n",
L"保存过程中原存档又被其他程序修改，请退出游戏并重新打开。",
L"修改方案已导出，只包含字段和值。",
L"修改方案没有处理完成。\r\n\r\n",
L"修改时间",
L"修改预览",
L"再次确认后，将用选中备份替换当前文件；当前版本仍会另做备份。",
L"写入失败：",
L"写入校验失败，原档仍保留。",
L"军备库存",
L"净变化 ",
L"刷新",
L"刷新列表",
L"原值",
L"原值   ",
L"原存档在打开后发生了变化。为避免覆盖游戏的新进度，请重新打开该存档再修改。",
L"原档备份",
L"取消",
L"取消恢复",
L"另存为…",
L"另存修改后的存档",
L"只看待保存",
L"回合",
L"备份可在“备份管理”中恢复。\r\n\r\n",
L"备份已恢复。恢复前的版本也已保存，可在列表中回退。",
L"备份时间",
L"备份校验失败，本次没有覆盖存档。",
L"备份管理",
L"备份详情",
L"复制字段名",
L"外交谈判",
L"大小",
L"字段名已复制",
L"存档列表",
L"家族与人物",
L"导入修改方案",
L"导入方案",
L"导出修改方案",
L"将修改的项目",
L"将恢复到当前打开的存档。\r\n恢复前会再次备份当前文件。\r\n\r\n回合  ",
L"工作区",
L"已取消恢复",
L"已另存。游戏未显示自定义文件名时，请使用原存档名称和位置。",
L"已应用，待保存",
L"已打开  ·  ",
L"已撤销上一步修改",
L"已重做上一步修改",
L"应用修改",
L"开关",
L"待保存",
L"待保存项已清空，点击“撤销”可恢复",
L"必须是非负十进制整数。",
L"快捷键\r\n\r\n",
L"恢复没有完成。\r\n\r\n",
L"恢复这份备份",
L"战役",
L"手动打开",
L"打开备份目录",
L"打开所选",
L"搜索失败，请刷新或添加文件夹",
L"搜索文件名或战役",
L"搜索未完成，请重试。",
L"搜索项目或存档字段",
L"撤销",
L"操作没有完成。\r\n\r\n",
L"操作没有完成。请重新打开存档后重试。",
L"数值",
L"文件名",
L"文件夹",
L"文件读取不完整，请重新打开。",
L"新值",
L"方案写入失败：",
L"方案写入校验失败。",
L"方案已导入，待保存",
L"无匹配项目",
L"无法创建临时文件：",
L"无法创建原档备份，本次没有覆盖存档：",
L"无法创建存档列表：",
L"无法启动存档搜索。",
L"无法完成写入：",
L"无法打开存档选择窗口：",
L"无法打开文件夹选择窗口。",
L"无法打开这个存档。\r\n\r\n",
L"无法读取文件：",
L"无法读取这份备份",
L"无法选择这个文件夹。",
L"暂无修改",
L"暂无备份",
L"未保存",
L"未完成游戏读档验证。",
L"未打开",
L"未打开存档",
L"未知时间",
L"权威",
L"检查修改 →",
L"正在搜索…",
L"没有匹配的存档",
L"没有可导出的修改，请先编辑项目。",
L"没有待保存项",
L"没有需要保存的修改",
L"添加文件夹",
L"清空待保存项",
L"目标：\r\n",
L"确认恢复并备份当前档",
L"类型",
L"组件许可",
L"能源",
L"自动同步资源上限",
L"请先退出 Suzerain，再保存或恢复存档。",
L"请用 .txt 文件导出方案，不能覆盖游戏存档或备份目录。",
L"请返回编辑页调整：",
L"请选择非空且不超过 50 MB 的游戏存档。",
L"资源、上限和军需请输入 0 或正整数，不使用小数、符号或科学计数法。",
L"资源与经济",
L"资源已调整，待保存",
L"资源设为 99",
L"资源设为 999",
L"超过上限。请开启自动同步上限，或手动修改上限。",
L"还原该项",
L"还有未保存的修改。放弃这些修改并继续吗？",
L"这个值还没有应用。\r\n\r\n",
L"这份备份在预览后发生了变化。请刷新列表，重新确认后再恢复。",
L"这是游戏计算的合计值，事件发生时可能重算。修改它不能锁定每回合收入。",
L"选择一个项目",
L"选择一份备份",
L"选择存档",
L"选择存档 → 修改数值 → 修改预览 → 保存。\r\n",
L"选择存档文件夹",
L"选择存档，或拖入 JSON 文件",
L"选择项目",
L"部队状态与部署、阵亡、训练和战棋数据相互关联。军备库存页更适合常规修改。",
L"重做",
L"重新载入",
L"项目",
L"预算",
L"预览版  ",
L"首次保存后将创建备份目录",
L"高级字段",
L"默认目录不存在，请手动打开存档。\r\n",
L"（无法显示的文本）"
};
for(auto text:texts){auto out=tr(text);for(auto c:out)if(c>=0x3400&&c<=0x9fff){std::wcerr<<L"UNTRANSLATED: "<<text<<L"\n";return 3;}++checks;}
std::cout<<"PASS "<<checks<<" localization checks\n";
}
