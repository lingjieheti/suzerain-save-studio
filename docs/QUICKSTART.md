# Suzerain Save Studio

## 第一次使用

1. 把 ZIP 解压到一个文件夹，双击 `SuzerainSaveStudio.exe`。选档窗口打开后可直接输入文件名、战役或回合，扫描完成时会显示匹配结果。想先试试，可以在启动窗口选择索德兰、里奇亚或 The Neutral Lens 示例。
2. 使用自己的存档时，先在游戏里保存并退出。可在选档窗口输入“里奇亚 自动 第3回合”，也可输入“修改时间”列的日期或时分，例如 `18:45`。选中后核对文件名。按 **Ctrl+L** 重开选档器会选中当前文件。临时搜索其他回合后，按 **Esc** 清除搜索，就能回到之前选中的存档。在结果中主动选择另一份文件后，选档器会记住新选择。「打开」使用窗口底部显示的文件。在索德兰的“经济”或“高级字段”中，搜 `GB` 找政府预算，搜 `PW` 找私人资产。也可以粘贴攻略里的字段赋值来查找，例如 `["BaseGame.GovernmentBudget"]=20`。搜索只定位字段。
3. 搜到字段后，按 **↓** 进入结果列表，用方向键选中一项，再按 **Enter**。数字会全选，可以直接输入新值并按 **Enter** 加入待保存项。对于“是／否”字段，焦点会落在当前选项。按 **Ctrl+S** 进入待修改列表，用 **↑ / ↓** 逐项对照原值和新值，核对完再选择“保存到原档”或“另存为”。回到游戏主菜单，手动读取刚才保存的文件。

**按回合找存档**。点击选档器的「回合」表头，回合数大的排在前面，再点一次可反向排序。文件名、战役和修改时间也能排序。遇到同名存档，请看窗口底部的完整路径。

**《中立镜头》Build 220**　打开第三个示例或自己的 DLC 存档，进入「高级字段」，搜索 `Build 220` 或 `补丁2`。新版示例会列出记者反馈评分报告、第三回合坦白过去的恋情，以及结局罗盘的两项分值。旧档只列出已有字段。罗盘分值可能随结局重算，想改本季累计分值时，请在「编辑风格」里选不带「结局罗盘」的条目。

新建故事后，先等游戏进入第一回合，再保存并退出。选档器会自动跳过还没有战役标识的开场临时档。

在「收视与节目」可查收视红线、赞助合约和罚款结果码。「人物关系」分别记录雷娜塔的解雇、复职、任命和尾声状态。只改一项时，其他记录保持原值。先另存副本，再进游戏核对结果。实时面板可查看收视分值和当期目标。

**快速编辑资源**。点击资源页顶部的卡片，或在任一字段编辑页按 **Ctrl+1**、**Ctrl+2**、**Ctrl+3**，即可从左到右选中对应资源。输入新值后按 **Enter**，待保存列会突出显示改动。卡片上的色条表示当前值在可用范围内的位置，里奇亚的上限会随自动同步设置更新。按 **Ctrl+S** 核对后再保存。

玩 **The Neutral Lens** 时，在选档器搜索“中立镜头”或 `TNL`。输入 `TNL turn 3` 可以再按回合筛选。打开「资金与压力」，选中个人财富、电视台预算或压力，输入框旁会显示存档中可读取的上下限。也可以将预算调至存档上限，或将压力降至下限。在「收视与节目」可修改收视率。按 **Ctrl+S** 核对变更并保存。

点放大镜即可输入。编辑器的空搜索框在宽度足够时会显示 **Ctrl+F**。例如用葡语界面输入 `orcamento`，可找到两个示例战役各自的三项预算字段。查索德兰的个人财富可输入 `patrimonio pessoal`。选档器里的战役名和文件名也支持这种拼法。

想在同一战役的另一份存档里复用一组修改，可在「修改预览」导出方案，再打开另一份存档，从「高级字段」导入。例如，方案里写的是政府预算 10，当前已经是 10，就会停在正在查看的字段。如果方案把预算改成 15，则会打开预览，供你核对后保存。

要取出旧进度，可按 **Ctrl+O** 直接选择 Suzerain 的 `.bak` 备份，也可以把它拖到编辑器里。按 **Ctrl+S** 进入修改预览，再点“另存为”。例如，打开 `autosave.json.bak` 时，默认副本名为 `autosave.recovered.json`。已移到其他文件夹的备份也可以这样打开。没有修改数值时，输出的 JSON 与备份逐字节相同。

想找人物关系时，打开里奇亚示例的“高级字段”，按 **Ctrl+F**，粘贴 `[\"RiziaDLC.Relations_`。结果会列出维娜、雨果等人的关系字段。

复制字段名后，在「高级字段」按 **Ctrl+F** 粘贴。只要存档里有这个完整原名，搜索就只匹配该项。例如 `RiziaDLC.Resources_Budget` 只查预算库存。想对照每回合净变化，可用短一些的前缀 `RiziaDLC.Resources_Budge` 查找两项。若没有结果，请核对战役、分类和收藏或待保存筛选。

在索德兰「经济」或「高级字段」里，搜 `ED`、`Economic Development` 或「经济发展」可以查看经济分数。攻略中的 `+2 GB`、`3PW` 和 `-1 ED` 分别定位政府预算、个人财富和经济分数。数字不会写入存档。经济分数与 `BaseGame.Economy_Indicator` 是分开的字段。

要对照一次决策前后的民意，可先在“高级字段”搜索 `PO` 并选中民意字段。等游戏再次写入同一存档后，按 **Ctrl+R** 或点“重新载入”即可在原来的位置查看新值。有待保存的修改时，先按提示决定是否放弃。

在索德兰的「高级字段」搜索 `EPA`，可找到这份存档中的能源保护法政策与第三回合决策记录。输入 `EPA 49%` 可查看键名标明 49% 的记录，输入 `EPA repeal` 可查看标记为废除的记录。右侧说明会显示选中项的原始字段名。

想查索德兰的工业扩张，可在「高级字段」按 **Ctrl+F**，粘贴攻略中的 `Expand automotive industry`。简体中文列表会显示「汽车扩张决策」和「汽车扩张政策」，选中一行可查看或复制原始字段名。农业、电子或军工可以分别搜 `Agricultural Industry`、`Electronics Industry` 或 `Military Industry`。搜索只会列出当前存档已有的字段。

在里奇亚的“资源与经济”或“高级字段”中，输入 `APT`（每回合权威）、`BPT`（每回合预算）或 `EPT`（每回合能源）。例如攻略里写了 `+3Apt`，把这段文字粘到搜索框，就能对照存档里的每回合权威净变化。搜索只定位字段，游戏结算时可能重新计算这个汇总值。

勾选「只看待保存」可集中核对已改的字段。把某项改回存档原值，再选下一行，列表就会移除已还原的项目。按「撤销」可以找回刚才的修改。

在「修改预览」撤回一项后，如果还有其他修改，可以直接用 **↑ / ↓** 继续核对。撤回最后一项后，焦点会移到「撤销」，按 **空格** 即可找回刚才的修改。在备份页按「取消恢复」后，可直接用方向键选择另一份备份。

要重做刚撤销的字段修改，可以点窗口底部的“重做”。如果光标还在搜索框，也可以先按 **↓** 进入结果列表，再按 **Ctrl+Y**。在数值框里把草稿改回当前值，之前的重做记录仍然可用。

在侧栏打开「使用指南」，可以切换指南和组件许可。用 **Tab** 移到正文，看到焦点边框后，按 **Page Down** 或 **Page Up** 翻页。按 **Tab** 继续，按 **Shift+Tab** 返回上一个控件。

在字段列表里选中一项，按 **Tab** 可阅读右侧说明。需要复制其中一段时，按住 **Shift** 并用方向键选中文字，再按 **Ctrl+C**。按 **Tab** 移到下一项，或按 **Shift+Tab** 返回列表。

在选档器或编辑器点“外观”，先选雾蓝、暖纸、林间或午夜，再选材质。菜单里的三个小样用同一条色带预览效果。“通透”能看到控件背后的色彩，“柔雾”让导航和工具栏更柔和，“纯色”使用不透明底色。两种玻璃材质都支持指针反光。想让反光静止，可以关闭 Windows 动画效果。

覆盖存档时，工具会在同目录的 `.rizia-backups` 中保存原版，可在编辑器的备份页恢复。

使用《The Zille War》v1.0.0 等依赖 Suzerain Modding Kit v2.4 的模组时，先退出游戏，再编辑主存档里的预算等常规数值。模组另把进度放在 `moddingkit/`。自动选档会跳过这个伴随目录，直接列出主存档。修改器的“另存为”和“恢复备份”只处理选中的主 JSON。要分支或回退完整的模组进度，请一起保留同一时刻的主档和对应的模组存档。这个行为已用合成双文件验证，模组战役内的结果尚待实测。[Modding Kit 作者的备份说明](https://github.com/suzerain-modding/suzerain-modding-kit/blob/v2.4/docs/guides/user/back-up-saves.md)

在简体或繁体中文界面，选档器和编辑器的“外观”菜单也能切换字体。自动模式优先使用本机的相应苹方字体，常见 Windows 环境会使用微软雅黑 UI 或微软正黑体 UI。

如果想在游戏运行时微调资源，请查阅[实时面板说明](../live/README.zh-CN.md)。

载入战役后，按 **Ctrl+F8** 可查看当前的民意分值。面板打开时会定期读取这一内部数值。要查存档里的公众支持度，可打开「高级字段」搜「民意」或 `PO`。

想支持作者，可从选档窗口底部或编辑器侧栏打开 **赞助作者**，用微信「扫一扫」扫描赞赏码，也可以选择 PayPal 或 USDT。USDT 使用 TRON（TRC20）网络，可在窗口中复制地址。

按 **Ctrl+F8** 开启「按 Ctrl 查看选项结果」，然后关掉面板。鼠标指向选项时，轻按并松开任意一侧的 **Ctrl** 即可查看结果。再按一次或移开鼠标即可收起。移到另一个选项后，再按 Ctrl 查看。这个开关默认关闭，桌面端的「实时模式」也可以设置。

## English quick start

For **The Neutral Lens**, search for `TNL` in the save picker. Add a turn or slot name to narrow the list, for example `TNL turn 3` or `TNL Autosave`. Open a save or the third built-in sample. Select personal wealth, TV budget or stress to see the limits recorded in that save beside the input. The two shortcuts set the budget to its maximum or stress to its minimum. Review changes with **Ctrl+S**. The audience rating, relationships and editorial scores have their own pages.

Click the magnifier to type in either search field. In the editor, **Ctrl+F** focuses search and **↓** takes you to the results. If you change a draft back to the current field value, any previous Redo action becomes available again.

Common Latin accents are optional in field, campaign and filename searches. In the Portuguese interface, try `orcamento` for budget fields or `patrimonio pessoal` for Sordland's personal wealth. When pasting a guide assignment, use the original game key.

To reuse a set of edits, export a patch from **Review changes**, then open another save from the same campaign and import it from **Advanced**. For example, if the patch sets the government budget to 10 and the editor already shows 10, you stay on the current field. If the patch changes it to 15, Review shows the change before you save.

In a campaign, press **Ctrl+F8** to see the internal public opinion score if available. To look it up in a save, search Advanced for `PO`.

Open **Appearance** in the picker or editor. Choose a theme, then **Clear**, **Frosted** or **Solid**. Frosted softens more of the background color behind controls. Turn off Windows animations for stationary highlights.

Open **Support the author** in the save picker or editor sidebar. Scan the appreciation code with WeChat to tip the author, or choose PayPal or USDT. For USDT, use the TRON (TRC20) network.

1. Extract the ZIP and open `SuzerainSaveStudio.exe`. Pick the Sordland, Rizia or The Neutral Lens sample to try the editor.
2. To edit your own campaign, save and quit the game first. Try `Rizia auto turn 3` in the picker. To find a save by its local modification time, enter a date or a time such as `18:45` from the **Modified** column. Check the file name before opening. Press **Ctrl+L** while editing to reopen the picker with the current file selected by its full path. If a filter hides that file, the newest match is highlighted. Clear the filter to return to your earlier selection. Choosing another row updates that selection. Open uses the path shown at the bottom. In Sordland’s **Economy** or **Advanced** tab, search for `GB` to find government budget or `PW` to find personal wealth. You can also paste a guide entry such as `["BaseGame.GovernmentBudget"]=20` to locate the field.
3. From search, press **↓** to enter the results. Select a field with the arrow keys and press **Enter**. For a number, type over the selected value and press **Enter** to stage it. For a yes/no field, focus moves to the current choice. Press **Ctrl+S** to focus the change list. Use **Up / Down** to compare the original and proposed values, then choose **Save to original** or **Save as**. Return to the game's main menu and load the file you just saved.

To recover an earlier save, press **Ctrl+O** and select its `.bak` file, or drag the backup into the editor. Press **Ctrl+S** and choose **Save as**. For example, `autosave.json.bak` suggests `autosave.recovered.json`. This also works with backups moved to another folder. With no edits, the JSON copy contains the exact bytes of the backup.

To find character relationships, open the Rizia sample’s **Advanced** tab, press **Ctrl+F**, and paste `[\"RiziaDLC.Relations_`. The results include the relationship fields for Vina and Hugo.

In a Sordland save, search **Advanced** for `EPA` to find its Energy Protection Act policy and turn-three decision fields. Try `EPA 49%` for records explicitly marked 49 percent, or `EPA repeal` for removal flags. Select a row to see its original field name in the description.

To look up industrial expansion, press **Ctrl+F** in **Advanced** and paste `Expand automotive industry`. Select **Auto decision** or **Auto policy** to inspect or copy its original save key. You can also search `Agricultural Industry`, `Electronics Industry` or `Military Industry`. Results depend on which fields are present in your save.

In Rizia, search Resources or Advanced for `APT` (authority per turn), `BPT` (budget per turn), or `EPT` (energy per turn). Pasting `+3Apt` from a guide finds the saved net authority change. The search leaves the value as recorded in your save. The game may recalculate it at settlement.

In **Advanced**, press **Ctrl+F** and paste a copied field name. A complete key present in the save matches only that field. For example, `RiziaDLC.Resources_Budget` finds the current balance. Shorten it to `RiziaDLC.Resources_Budge` to include the per-turn total. Category, favorites and pending-only filters still apply.

In Sordland's **Economy** or **Advanced** tab, try `ED` or `Economic Development` for the economy score. Guide entries such as `+2 GB`, `3PW` and `-1 ED` locate the budget, personal wealth and economy score respectively. Searching never applies the amount. The economy score and `BaseGame.Economy_Indicator` are separate fields.

To follow public opinion between decisions, search **Advanced** for `PO` and select the opinion field. After the game writes the same save again, press **Ctrl+R** or click **Reload** to see its new value in place. The editor asks before discarding unsaved edits.

The Zille War v1.0.0 uses Suzerain Modding Kit v2.4, which stores additional progress under `moddingkit/`. Automatic discovery skips that companion directory when listing main saves. Studio's Save As and Restore handle the selected main JSON. To copy or roll back a complete modded run, keep its main save and matching mod save from the same point in time. We verified the file operations using synthetic saves. [Modding Kit backup guide](https://github.com/suzerain-modding/suzerain-modding-kit/blob/v2.4/docs/guides/user/back-up-saves.md)

To redo a field change, click **Redo** at the bottom of the editor. From the search box, you can also press **↓** to focus the results, then **Ctrl+Y**.

After reverting a change in **Review**, use the arrow keys to inspect the remaining rows. Reverting the last row focuses **Undo**. Press **Space** to bring that change back. On the backups page, canceling a restore returns focus to the list so you can use the arrow keys to choose another backup.

Open **Help** in the sidebar and choose **Help** or **Licenses**. Press **Tab** until the reading area has a focus ring, then use **Page Down** and **Page Up** to read. Press **Tab** to move on or **Shift+Tab** to go back.

Select a row in the field list and press **Tab** to read its description. Hold **Shift** and use the arrow keys to select the text you want, then press **Ctrl+C** to copy it. Press **Tab** to move on or **Shift+Tab** to return to the list.

To check a choice before selecting it, enable **Preview choices with Ctrl** in the **Ctrl+F8** panel. Close the panel, point to a choice and tap either Ctrl key. Tap Ctrl again or move away to hide the tooltip. Point to another choice and tap Ctrl to see its effects. The setting is off by default and is also available in the editor’s **Live mode** dialog.

For in-game adjustments on Windows Steam, the optional plugin requires BepInEx 6 IL2CPP. Keep the DLL beside the editor, choose **Live mode** at startup, and select the game's executable. In a running campaign, press **Ctrl+F8**, choose a resource, preview your edit and confirm.
