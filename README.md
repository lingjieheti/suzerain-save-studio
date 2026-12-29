# Suzerain Save Studio

<a name="languages"></a>

**简体中文** · [繁體中文](docs/intro/zh-TW.md) · [English](docs/intro/en.md) · [日本語](docs/intro/ja.md) · [한국어](docs/intro/ko.md) · [Deutsch](docs/intro/de.md) · [Français](docs/intro/fr.md) · [Español](docs/intro/es.md) · [Português (Brasil)](docs/intro/pt-BR.md) · [Русский](docs/intro/ru.md) · [Türkçe](docs/intro/tr.md)

我以前玩《Suzerain》主要靠改存档，每次都要读两遍档，觉得有点麻烦，就给自己做了这个修改器。现在既可以改存档，也可以直接在游戏里调资源。开启选项预览后，把鼠标放在选项上，轻按一下 **Ctrl** 就能看到已知的直接效果。还有一些顺手做的小功能，欢迎大家[提提建议](https://github.com/lingjieheti/suzerain-save-studio/issues)～

打开里奇亚示例，点页面顶部的「能源」卡片，或按 **Ctrl+3**，就能直接改能源库存。按 **Enter** 暂存，按 **Ctrl+S** 查看库存和联动上限。选档时，点「回合」表头可把回合数大的存档排到前面，再点一次即可反向排序。文件名、战役和修改时间也能排序。

**v0.27.0 预览版** 支持《中立镜头》Build 220。在「高级字段」搜索 `Build 220` 或 `补丁2`，可以查看存档里已有的两项结局罗盘分值、记者反馈评分报告开关和第三回合感情线标记。实时面板可同时查看收视分值和当期目标。

玩 **The Neutral Lens** 时，在选档器输入 `TNL turn 3` 可以找到第三回合的 DLC 存档，也可以点第三个内置示例练习。编辑个人财富、电视台预算或压力时，输入框旁会显示这份存档记录的范围。[查看预算上限的界面实拍](docs/images/neutral-lens-resource-range.png)

支持 Windows 10 / 11 x64。解压后双击即可编辑存档，也可以先打开内置示例试试。

在选档窗口底部或编辑器左侧点 **赞助作者**，可离线查看微信赞赏码、PayPal 和 USDT 收款码。USDT 使用 **TRON（TRC20）** 网络。

**[下载 v0.27.0 Windows 完整包](https://github.com/lingjieheti/suzerain-save-studio/releases/download/v0.27.0/SuzerainSaveStudio-0.27.0-Live-Preview-win-x64.zip)** · [发布说明与 SHA-256](https://github.com/lingjieheti/suzerain-save-studio/releases/tag/v0.27.0) · [♡ 赞助作者](SPONSOR.md)

![液态玻璃外观的 Windows 编辑器，里奇亚内置示例显示预算、权威和能源](docs/images/rizia-workspace.png)

在左侧切换相邻分类时，玻璃选中条会沿侧栏滑到下一项。缩窄窗口后，图标旁的短色标仍指向当前页。启动时也可以直接选择「实时模式」，入口上标着游戏内快捷键 **Ctrl + F8**。[侧栏切换实录](docs/images/navigation-glass.gif) · [查看选档器](docs/images/save-picker.png)

[三种材质实拍对比](docs/images/glass-finishes.png) · [按钮反光动图](docs/images/glass-hover.gif) · [四套配色与宽窄窗口](docs/images/appearances.png) · [游戏内面板的模拟预览](docs/images/live-glass-preview.png)

## 快速上手

完整包内含桌面编辑器和可选的 **Ctrl+F8 游戏内实时面板**。解压后运行 EXE 即可编辑存档。若要使用实时面板，在启动窗口选择“实时模式”。实时面板适用于 Steam 版《Suzerain》4.0，需要 BepInEx 6 IL2CPP。游戏 3.1 的实时模式可使用 [v0.24.4](https://github.com/lingjieheti/suzerain-save-studio/releases/tag/v0.24.4)。各战役可编辑的资源、安装步骤与验证范围见[实时面板使用说明](live/README.zh-CN.md)。

1. 在游戏中保存并退出。打开选档器就可以输入“里奇亚 自动 第3回合”。即使存档还在扫描，结果出现时也会按已输入的条件筛选。同一回合有多个存档时，可再输入“修改时间”列显示的日期或时分，例如 `18:45`。选中后核对文件名，也可以点“手动打开”。首次使用可以先选“索德兰示例”或“里奇亚示例”。
2. 选择左侧分类，按中文名称查找项目，或在「高级字段」粘贴复制的完整原名，单独查看该字段。查索德兰的政府预算可以搜 `+2 GB` 或 `["BaseGame.GovernmentBudget"]=20`，查经济分数可以搜 `ED`。搜索只定位字段。核对原值后输入新数值，再点「应用修改」。
3. 打开“修改预览”，核对原值与新值。可以单独撤回某项，也可以撤销或重做。选择“另存为”输出副本，或保存到原档。回到游戏主菜单，手动读取刚修改的存档。

## 常用数值和收藏

- **快速调整资源**。在任一字段编辑页按 **Ctrl+1 / Ctrl+2 / Ctrl+3**，可依次定位资源页从左到右的三张卡片。存档中有可用的上下限时，色条会标出当前值的位置。表格会突出显示待保存的数值。
- **随手搜索**。点放大镜或按 **Ctrl+F** 就能输入，按 **↓** 进入结果列表。把刚编辑的数值改回当前值后，可以直接离开该字段，之前可用的「重做」也能继续使用。
- **跟踪同一字段**。例如在「高级字段」搜索 `PO`，选中公众支持度。游戏再次写入同一个存档后，按 **Ctrl+R** 即可保留搜索和选中项，直接对照新的分值。
- **查看当前民意**。载入战役，按 **Ctrl+F8**。如果游戏提供该数值，面板会显示当前战役的民意分值，打开期间会随游戏更新。它是游戏内部的支持度分数。桌面端也可在「高级字段」搜索「民意」或 `PO`，查看存档里的公众支持度。
- **收藏字段**。选中常用或高级字段，在右侧点“收藏字段”。换同一战役的存档后，到“高级字段”点“只看收藏”，可继续编辑这些数值。每个战役各用一份收藏。
- **查索德兰能源保护法**。在「高级字段」搜索 `EPA`，可对照存档中的政策和第三回合决策记录。想看 49% 的选项，直接搜 `EPA 49%`。
- **查里奇亚资源**。在高级字段搜索“能源”时，当前库存会排在收入修正项前面。在「资源与经济」或「高级字段」搜索 `APT`、`BPT`、`EPT`，可分别找到权威、预算、能源的每回合净变化。也可以直接粘贴攻略里的 `+3Apt`。例如里奇亚示例会显示它自己存下的权威净变化 **+7**。净变化是存档记下的汇总值，游戏结算时可能重新计算。
- **选择前查看结果**。按 **Ctrl+F8**，开启「按 Ctrl 查看选项结果」，再关掉面板。将鼠标指向选项，轻按一下左或右 **Ctrl**，就能看到「私人资产 +2」这样的变化。再按一次或移开鼠标，小窗就会收起。换一个选项后可再次按 Ctrl 查看。此功能默认关闭，剧情结果尚不明确时会显示「暂无可确认的直接效果」。[查看游戏内提示实拍](docs/images/choice-preview.jpg)
- **在游戏里微调**。按 **Ctrl+F8**，选中资源后可点 **−5、−1、+1、+5**。在输入框里也可以按 **↑ / ↓** 加减 1，按住 **Shift** 再按方向键可加减 5。核对草稿和原值的差额后，先预览再确认。如果操作期间游戏已更新该资源，请按面板提示重新核对。

[查看收藏界面](docs/images/field-favorites.png) · [粘贴攻略找字段](docs/images/guide-search.png) · [修改前后对照](docs/images/change-review.png) · [玩家反馈与五款同类工具对照](docs/PLAYER-RESEARCH.zh-CN.md)

## 选择外观

在简体或繁体中文界面，打开 **外观** 即可选择中文字体。选择 **自动** 时，编辑器先查找电脑上的苹方简体或苹方繁体，再选用对应的 Windows 中文界面字体。也可手动选择本机已有的 Noto Sans。选档器和编辑器会记住同一项选择。数字列保持等宽，方便逐位核对原值和新值。[查看 Windows 字体实机对比](docs/images/chinese-fonts.png)

想先看看苹方的效果，可以在 iPhone 或 Mac 的浏览器打开里奇亚样张。页面会检测浏览器能否使用设备上的苹方，再显示切换按钮。[下载离线字体样张](https://github.com/lingjieheti/suzerain-save-studio/releases/download/v0.16.2/PingFang-preview.html)

打开里奇亚存档后，可以在同一行比较预算、权威和能源。大字是现有库存，旁边的小字显示每回合变化与上限。游戏内的 Ctrl+F8 面板使用游戏自带字体显示中文和英文。

默认配色是 **雾蓝**。打开 **外观**，可以先看同一道色带透过三种材质的效果，再决定用哪一种。[查看外观菜单](docs/images/appearance-menu.png)

工具栏的圆角会扭曲背后的光带，侧栏用带色的玻璃标出当前分类。沿按钮边缘移动鼠标，反光会跟随指针，按下时向内收。数值和修改预览使用实色底，长时间对照也清楚。选档器和编辑器的 **外观** 菜单提供 **雾蓝、暖纸、林间、午夜** 四套配色，每套配色都可以再选择一种材质。**通透**能看见背后的色彩，**柔雾**让工具栏和侧栏的底色更均匀，**纯色**适合偏爱实色界面的玩家。关闭 Windows 动画效果后，桌面端保留静态玻璃。开启高对比度或关闭系统透明效果时，桌面端使用实色。

## 功能

| 使用场景 | 可以做什么 |
| --- | --- |
| 索德兰本体 | 51 项常用字段，涵盖经济、政治、人物、外交与军事。预算与私人资产均有 +5 快捷操作。 |
| 里奇亚 DLC | 63 项常用字段，涵盖资源、军备、家族与外交。可将库存设为 99 或 999，预览中可核对联动上限。 |
| The Neutral Lens DLC | 37 项常用字段，涵盖资金与压力、收视与节目、人物关系和报道风格。可将电视台预算调至当前存档的上限，或将压力调至下限。 |
| 找字段 | 常用页与高级页支持多词检索、结果计数和待保存筛选。可搜中文释义、原始键或本地化字段名，例如葡语界面输入 `orcamento` 就能找到 `Orçamento`。中文词库覆盖已检查的 4,097 个高级字段。 |
| 修改与复用 | 在预览中逐项撤回。字段 CSV 的 `Original` 列保留存档原值，`Current` 列反映修改预览，包括自动调高的里齐亚资源上限。也可导入或导出绑定当前战役的修改方案。 |
| 保存与恢复 | 覆盖与恢复前都会备份当前文件。按 **Ctrl+O** 或把 Suzerain 的 `.bak` 备份拖入编辑器，再按 **Ctrl+S** 选择「另存为」，即可取出 JSON 副本。已移到其他文件夹的备份也适用。 |
| 界面与语言 | 窄窗口切换为图标导航，支持高 DPI 和 11 种界面语言。部分较长说明及少见报错使用英文。 |

按 **Ctrl+L** 重开选档器，会选中正在编辑的存档。比如你选了第 3 回合，临时搜第 5 回合再清除搜索，就会回到第 3 回合。如果你在结果里点选了另一份存档，清除搜索会保留这次选择。

`Ctrl+O` 手动打开，`Ctrl+F` 搜索，`Ctrl+S` 打开修改预览，按 ↑ / ↓ 逐项核对原值和新值。撤回最后一项后，直接按空格即可撤销。备份保存在原档同目录的 `.rizia-backups` 文件夹。

在索德兰的「高级字段」输入 `Agricultural Industry` 或 `Expand automotive industry`，可以找到农业或汽车扩张的决策和政策记录。电子、军工也可以按攻略里的英文选项名搜索。[搜索示例](docs/QUICKSTART.md)

侧栏的「使用指南」可切换指南与组件许可。顶部带底色的一侧是当前页。按 **Tab** 移到正文后，可用 **Page Down / Page Up** 翻页。[查看指南界面](docs/images/help-navigation.png)

## 兼容性与验证

v0.27.0 修复了 Build 220 中实时面板的数值输入区可能消失的问题。已在《中立镜头》第一回合用 **Ctrl+F8** 核对电视台预算、个人财富、压力、收视分值和最低收视目标。取消预览后，预算保持为 4。分别确认两次修改后，游戏回读结果为 **4 → 5 → 4**。

桌面编辑器可识别《中立镜头》第一回合的活动档和回合档。新建故事时，游戏会先写入一份缺少战役标识的临时档。选档器会跳过它，请等第一回合加载完成再选档。

此前已对 15 个索德兰和 6 个里奇亚存档进行只读验证，并在 Windows 桌面使用合成数据测试保存与恢复。这两类存档的版本为 `3.1.0.1.175` 和 `3.1.0.1.137`。桌面编辑器改动数值后重新进游戏读档的效果仍待验证。内置示例用于练习编辑流程。[字段依据](docs/FIELD-EVIDENCE.md) · [语言覆盖](docs/LANGUAGES.md)

在真实索德兰战役副本中，0.13.1 完成了政府预算 **16 → 17 → 16** 和个人财富 **1 → 2 → 1** 两组测试。四次操作后，游戏原生顶栏和 Ctrl+F8 面板显示的数值均一致。在里奇亚第二回合核对了预算、权威、能源和民意，未改写资源。[验证记录](VALIDATION.md)

## English quick start

Click a column heading to sort saves by file, campaign, turn or modification time. Click a resource card, or use **Ctrl+1 / Ctrl+2 / Ctrl+3** from a field page to edit the corresponding value. The Advanced list loads cell text on demand. Press **Enter** to stage a change without losing your place and **Ctrl+S** to review it.

In The Neutral Lens, press **Ctrl+F8** to check the audience rating and minimum target. In Sordland or Rizia, the same shortcut shows the public opinion score when available. This read-only number is the game's internal score. In the desktop editor, search **Advanced** for `PO` to find the saved value.
Start typing `Rizia auto turn 3` as soon as the save picker opens. Results use your latest search when the scan finishes. Add a local date or time from the **Modified** column, such as `18:45`, to distinguish saves from the same turn. Paste a guide entry such as `["BaseGame.GovernmentBudget"]=20` into **Advanced** to find that exact field. Enter your preferred amount in the inspector to make the edit.

Bookmark any available field in its inspector and find it again under **Advanced** with the favorites filter. Favorites are stored per campaign. In the live panel, use **−5, −1, +1, +5** to prepare a change, then preview and confirm it.

To see what a choice changes, enable **Preview choices with Ctrl** in the **Ctrl+F8** panel, close it, then point to the choice and tap either Ctrl key. Tap again or move away to dismiss the preview.

The desktop editor uses equal-width digits in numeric columns and inputs. The Ctrl+F8 panel uses the game's own font for English and Chinese, with bold headings and larger resource values. [View the new panel with simulated campaign data](docs/images/live-glass-preview.png)

New installations open in **Fjord**. Move the pointer along a glass button to see the highlight follow its edge, then press to see it shift inward. Rizia’s resource cards show the current balances alongside their per-turn changes and caps when available. Under **Appearance**, choose **Paper**, **Forest**, **Fjord** or **Midnight**. Pair any theme with **Clear** for more background color, **Frosted** for a quieter toolbar and sidebar, or **Solid** for an opaque finish. Turning off Windows animations keeps the desktop glass still. High contrast or disabled transparency gives it a solid finish.

Download and extract the Windows x64 ZIP above. Run the executable, open a discovered save or try one of the three built-in samples. Select a field, enter a value and apply it. In **Review changes**, inspect each original and proposed value before saving. To use the optional in-game resource panel, choose **Live mode** on startup. Live mode requires Suzerain 4.0 on Steam and BepInEx 6 IL2CPP. For live mode on 3.1, use [v0.24.4](https://github.com/lingjieheti/suzerain-save-studio/releases/tag/v0.24.4). Open a campaign and press **Ctrl+F8**. Focus the input and press **↑ / ↓** to adjust a draft by 1 or hold **Shift** to adjust by 5. Check the difference, then preview and confirm.

The v0.26.0 plugin has been tested with simulated campaigns only. In a live Sordland campaign, v0.13.1 changed the government budget from 16 to 17 and personal wealth from 1 to 2, and restored both original values. The game's top bar and the panel agreed after all four writes. Rizia’s three resources have been tested in simulation only. [HUD verification and test coverage](VALIDATION.md)

## 从源码构建

在 Windows 上使用 x64 MinGW-w64 GCC、windres 和 PowerShell。发布程序使用 GCC 13.2.0 构建。以下命令采用 Strawberry Perl 附带工具链的默认位置。

```powershell
.\build.ps1 -Toolchain C:\Strawberry\c\bin -CompilerKind GCC
.\test.ps1 -Compiler C:\Strawberry\c\bin\g++.exe
```

程序位于 `build/SuzerainSaveStudio.exe`。测试默认使用合成数据。向 `test.ps1` 传入 `-SaveDirectory <目录>` 可额外运行只读存档检查。按[实时面板说明](live/README.zh-CN.md)编译插件后，运行 `python tools/package_release.py build/dist` 即可生成带中英入门说明的完整包与 SHA-256 校验文件。

本项目是独立的非官方玩家工具，与 Torpor Games 无隶属关系。应用源码使用 [MIT 许可](LICENSE)，编译运行库的许可见 [第三方说明](src/THIRD-PARTY-NOTICES.txt)。
