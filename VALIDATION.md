# Windows validation

## v0.27.0 — The Neutral Lens, Build 220

On Windows we constructed a mixed-campaign fixture from the 4,128 installed Neutral Lens definitions in Steam build 27411434. We changed and reopened all 4,125 integer and boolean fields, preserving the three strings and every byte outside the intended values. All 37 common fields passed individual edits. Three patch batches, undo and redo, and rejection in all six cross-campaign directions passed. The launch fixture still exposes its original 4,121 scalars and 33 of the current common fields. Edits cannot create any of the four absent keys.

The embedded practice save exercises category and Advanced searches, signed numbers, two independent switches, review and reopening with no changes to the original season scores or coordinates. The separate read-only suite passed 233 checks on private copies of 15 Sordland and six Rizia saves. All original file hashes matched afterwards.

The live plugin compiled against bindings generated from the installed Build 220 game. The simulated suites cover rating and target availability, narrow layouts, campaign changes and write protection. The installer rejects incomplete bindings before copying any plugin. The first in-game run exposed a missing IL2CPP span method in Unity's named focus controls. Switching to numeric control IDs restored the input area.

On the Steam version of Build 220 we started a separate campaign in The Neutral Lens. On turn 1, step 1, the live panel matched the save for TV budget (4), personal wealth (2), stress (11), audience rating (0) and minimum target (14). We focused the input and pressed Up. Cancelling the preview left the budget at 4. Confirming a fresh preview changed it to 5. The −1 button and a second confirmation restored it to 4. Both writes were read back from the game. The other four values stayed unchanged. In a separate Rizia session we compared budget, authority, energy and public opinion with the save without writing resources.

The desktop core skipped the temporary turn −1 autosave with an empty story pack and rejected writes to it. Private copies of the active and turn 1 saves each yielded 355 integers and 3,770 booleans including all four additions. For each copy, changing the budget from 4 to 5, reopening and restoring it to 4 reproduced the input byte for byte. This test did not cover loading a desktop-edited file back into the game or later story outcomes.

## v0.26.3 — Selecting a field by its full name

In the public v0.26.2 Windows editor, we selected the per-turn budget in the Rizia sample, entered `RiziaDLC.Resources_Budget` in search and pressed Down and Enter. The editor kept the per-turn value **6** selected instead of the balance **10**. The Neutral Lens sample similarly kept the TV budget cap **15** selected instead of the balance **4**. In the full synthetic Sordland fixture, searching for `BaseGame.Agnolia_TradeDeal` selected a numeric negotiation score ahead of the Boolean flag. On the English Economy page in the Sordland demo, `ED` matched Education and `+2 GB` returned no results.

The v0.26.3 Windows ZIP selected only the requested field in all three campaigns. We checked the two budget balances, the trade flag and the economy score, staged an edit, opened Review with Ctrl+S, verified the single affected field and reverted it. Shortened keys and open quoted prefixes still returned both Rizia budget rows. No source bytes or modification times changed. Native tests also exercise category, favorite and pending-only filters and a draft belonging to a neighboring field.

The packaged editor passed 16 cases at 192 DPI using English and Simplified Chinese, 1200 × 790 and 680 × 485 DIP, and four synthetic files. A separate build isolating theme preferences covered both sizes and languages in Paper, Forest, Fjord and Midnight on the two resource pages. We checked focus after entering the value editor and after reverting the last change.

The English Neutral Lens navigation label was truncated even in a wide window. Shorter localized labels, including **TV ratings**, fit the smaller expanded navigation width in both the regular and selected fonts across all eleven languages.

All eleven native suites passed locally, including 2,309 editor checks and 65 file I/O checks. Windows symlink creation was unavailable locally. Clipboard assertions are reserved for hosted Windows runners. Both packaging tests and 805 simulated live, choice, path, panel and hover checks passed. The live DLL is unchanged from v0.26.2. These tests did not launch the game or verify economic outcomes.

## v0.26.2 — Finding an industrial expansion option

In the public v0.26.1 Windows ZIP, we opened the [synthetic Sordland save](tests/fixture_all_main.json) and searched Advanced in English. The four guide phrases for expanding agricultural, automotive, electronics and military industry each returned zero rows, with or without the word *Expand*. Searching for the raw agricultural decision and policy keys returned one row apiece. At 680 × 485 DIP, the list cut off the sector name in both keys.

The new index associates each guide phrase with the two exact keys for that sector. The automotive decision retains the original spelling `Automative`. Regression tests cover a partial save missing its policy field, a similarly named decision, an independent matching field and pasted raw-key assignments. They also check that a search alone leaves the document and edit history untouched.

In the v0.26.2 packaged editor, searching for `Agricultural Industry` showed **Farm decision** and **Farm policy**. We used the keyboard to select the policy, stage a change, inspect it in Review and revert it. The synthetic source kept its original contents. [Compact Windows screenshot](docs/images/industry-search.png)

We measured the eight titles in each of the eleven languages in a 680 × 485 DIP Windows window at 192 DPI. The first version with short labels still clipped 16 of the 88 selected-row titles. After adapting the column widths and shortening the Russian electronics policy title, all 88 fitted in both the list and the inspector. Resizing restored the type column in the wide layout. The field's type and raw key were also available in the keyboard-readable details.

The local native suites passed, including 2,217 editor checks, along with both packaging tests. Local runs skipped symlink creation and reserved clipboard access for the hosted Windows runner. The live plugin in the ZIP matches v0.26.1 byte for byte. This release was tested with synthetic saves and simulated campaigns. In-game behavior on Suzerain 4.0.0 build 220 remains unverified.

## v0.26.1 — Keyboard focus in Review and Backups

In the public v0.26.0 Windows ZIP, we opened a synthetic Sordland save, staged one edit and used the keyboard to revert it. Review was empty and the next Tab went to the language menu. Canceling an armed backup restore had the same result. We reproduced both at 1200 × 790 and 680 × 485 DIP.

In the v0.26.1 ZIP at both sizes, reverting one of two edits focused the remaining row. Reverting the last row focused Undo. Pressing Space brought the edit back and focused its row. Clearing two edits and undoing restored both. Canceling a restore returned focus to the selected backup. The source and backup kept their original bytes and modification times throughout these workflows. We also exercised the focus transitions with Chinese and English controls in all four themes using a build with isolated appearance preferences.

The new backup focus regression failed against the v0.26.0 source and passed with the fix. All 11 local native suites passed, including 2,124 editor checks and 65 synthetic file I/O checks. They cover a linked Rizia resource and its automatic cap, keyboard history from another control and moving between backups after cancellation. Local tests skipped symlink creation and the hosted runner's clipboard check. Both packaging tests passed. The optional live plugin is the same binary as in v0.26.0. This week's game-related checks used simulated campaigns.

## v0.26.0 — Resource cards, long field lists and the live panel

### Resource cards and long field lists

The native editor tests cover the resource shortcuts, inventory and cap changes, missing limits, picker sorting and the selected save. In a 4,096-row Advanced list, the Windows control returned the correct values for an off-screen row. Typing the first letter of a distant field selected it. Filtering to a single field and then a different single field showed the corresponding values each time. Clearing the filter restored the selected row. Tests also exercised invalid drafts, review, undo and redo.

We compared two local Windows x64 builds of v0.26.0, before and after switching the field list to an on-demand model. Both had the new resource cards. Each round started a fresh process for each build on a private Windows desktop. We alternated which build ran first. Each measurement ran from the synchronous UI command until the native list returned the expected row count. These times exclude application startup and deferred screen composition.

| Operation on a synthetic 4,096-field save | Samples per build | Earlier v0.26.0 build, median ms | Release build, median ms |
| --- | ---: | ---: | ---: |
| Open Advanced | 8 | 212.8 | 121.7 |
| First search, 4,095 matches | 8 | 308.2 | 29.2 |
| Narrow to one match | 24 | 38.5 | 32.5 |
| Clear the query | 24 | 163.9 | 52.0 |
| Repeat the broad search | 24 | 179.5 | 14.0 |

The synthetic Sordland save contained the budget and 4,095 numbered fields. We searched for `QaNumber`, narrowed to `QaNumber0005`, cleared the query and repeated the broad search. Screenshots of the top, bottom and single-match views were byte-identical across the builds. With the separate [synthetic Rizia save](tests/fixture_all_rizia.json), a repeated search for `RiziaDLC.` returned 2,617 fields in a median of 12.3 ms, down from 138.8 ms over 12 trials per build. Timings depend on the machine and workload.

All 11 local native suites passed, including 2,107 editor checks. The local environment skipped symlink creation and live clipboard access. Both packaging tests passed.

### Optional live panel and choice previews

The plugin was built using Suzerain 4.0 bindings. Simulated campaigns and controls covered keyboard adjustments, draft differences, reverting a draft and canceling confirmation when a resource or its bounds changed.

After 200 warm-up draws, a simulated tooltip followed the pointer for 2,000 repaints. It checked the target 2,000 times and reused the existing text dimensions. The earlier v0.26.0 build made 8,000 text measurements over the same sequence. The panel benchmark also exercised idle, edited and confirmation states with 2,000 repaints each and recorded no game writes. These simulations do not measure game frame rates. We have yet to verify the updated plugin, reloading an edited save or turn resolution in a running game.

## v0.25.1 — Finding and editing a Neutral Lens save

We opened the published v0.25.0 Windows editor with synthetic saves from three campaigns that shared a campaign name. The picker found the DLC autosave by its full story name and returned zero matches for `TNL`. In a second fixture the stored bounds for wealth, TV budget and stress were 1–23, 2–26 and 4–47. The previous inspector described the default ranges of 0–12, 0–15 and 0–36.

The v0.25.1 editor tests cover combined campaign, slot and turn searches, bounds changed in the current editing session, one-sided and inconsistent bounds, and out-of-range drafts. The release archive carries the v0.25.0 live plugin. This week's tests use synthetic saves and cover the desktop workflow.

In the packaged Windows editor we entered a TV budget of 28 in a save with limits of 4–27. A hint appeared and cleared when we entered 23. We then staged a new upper limit of 32 in Advanced fields. The inspector showed 4–32 and the budget shortcut used 32. On the same source, 256 picker and resource checks covered all four themes in Chinese and English at 1200 × 790 and 680 × 485 DIP. In the narrow layout, the longest tested signed range wrapped above the input and left the Apply button accessible.

## v0.25.0 — The Neutral Lens and Suzerain 4.0

Suzerain 4.0.0, Steam build 27088448, provided the story definition, variable types and HUD mappings for The Neutral Lens. The installed game's save writer serializes the top-level `variables` string as a Lua `Variable` table. Its source data and generated game assemblies stay outside the distribution.

Using a synthetic save with all 4,124 DLC definitions plus Sordland, Rizia and two similarly named foreign keys, we changed every one of the 4,121 integer and boolean fields, wrote the file, reopened it and compared every byte against an independently generated expected result. All three strings and every foreign value survived unchanged. All 18 common fields were present. The optional read-only campaign suite also passed against 15 existing Sordland saves and six Rizia saves. No player save was modified.

The native editor tests cover the third demo, DLC-only filters, favorites, patch import/export, missing preset bounds and cross-campaign overwrite/restore protection. Windows GUI checks exercised Chinese and English in four themes at 1280 × 820 and 680 × 485. The TV budget preset changed 4 to 15, the stress preset changed 11 to 0 and Review displayed exactly those two changes.

The 0.25.0 live plugin compiled against assemblies generated from the installed 4.0 game and matching Unity 6000.3.27f2 Windows modules. Simulated tests exercised Veins reads, writes, range changes, the stress portrait, selection of the active campaign and read-only previews of choices. A DLC playthrough, reloading an edited save in gameplay, and a live write inside that campaign remain unverified.

## Earlier Windows releases

## Reverting a value in the pending-only list in 0.24.4

In the public 0.24.3 Windows editor, we staged changes to the Sordland budget and personal wealth, enabled the pending-only filter, typed the original budget, and clicked the wealth row. Review showed one change, while the filtered table still showed both rows. Leaving the page and returning removed the extra row.

We repeated the sequence in the 0.24.4 Windows ZIP at 1200 × 790 and 680 × 485 DIP using the mouse and keyboard. The table immediately showed one row. Personal wealth stayed selected, the list kept keyboard focus, and Review showed the same change. Undo restored the budget row and Redo removed it again. The synthetic source file kept its original bytes and modification time.

In the final Windows ZIP, we typed `invalid` in the budget field and clicked personal wealth. A single warning appeared. The budget row stayed selected and its input still read `invalid`. After we corrected the budget to its saved value of 10, one click selected personal wealth and the filtered list immediately showed that one remaining change.

All 11 native suites in `test.ps1` passed locally, including 1,912 editor checks and 58 file I/O checks with synthetic saves. The local run skipped symlink creation and the live clipboard check. The clipboard check runs on GitHub-hosted Windows runners.

## Keeping the selected save through filters in 0.24.3

In the public 0.24.2 Windows ZIP, we opened an older synthetic save and reopened the picker. Entering a query with no matches and pressing Escape moved the selection to the newest file. Filtering to a different save, then clearing the filter without choosing a row, produced the same switch. In each case the Open button targeted the newly highlighted file.

The 0.24.3 archive restored the earlier file in both scenarios. The native regression tests also cover a campaign switch, refreshing while a file is hidden, making a new selection with the keyboard, clicking a different column of an already highlighted row, and choosing between two files named `Slot.json` in different folders. A temporary match can be opened directly. With zero results, Open stays disabled. If a new save appears during a refresh, a previously highlighted default row stays selected.

## Navigation, search and draft state in 0.24.2

The visual reference was the 2026 change to edge shading and highlights in Liquid Glass. The Windows sidebar places the fine reflection on the selected category. The search field uses an inset rim around an opaque typing surface. Tables and resource values keep their solid background. [Apple's WWDC26 design update](https://developer.apple.com/videos/play/wwdc2026/102/?time=1363) · [Materials](https://developer.apple.com/design/human-interface-guidelines/materials) · [Search fields](https://developer.apple.com/design/human-interface-guidelines/search-fields)

On the 0.24.1 public binary, changing a budget from 10 to 17 and undoing the input back to 10 left the unsaved marker active. Closing prompted to discard changes. Clicking the current boolean value had the same effect. We checked both paths on Windows with a synthetic campaign in 0.24.2, including an existing Redo entry. The editor closed cleanly after the draft returned to its current value, and Redo remained available. The source save's bytes and modification time were preserved.

We opened the archived editor with the Rizia sample at 192 DPI and tested 1200 × 790, 800 × 620 and 680 × 485 DIP windows. Recording the sidebar at 60 Hz exposed a partially erased label during the first implementation. After composing each navigation button offscreen and presenting it in a single draw, all three labels remained legible through four adjacent category switches in the final archive. The native editor suite passed 1,862 checks, including repaint clipping. The game DLL matches 0.24.1 byte for byte. [Recorded sidebar transitions](docs/images/navigation-glass.gif)

## Finding localized fields and saves in 0.24.1

We downloaded the public 0.24.0 Windows ZIP and opened both built-in campaign samples. In Portuguese, the regular and Advanced field pages each showed three rows for `Orçamento` and zero for `Orcamento`. Pasting the same word with a separate combining cedilla also produced zero. In the Sordland example, omitting the circumflex in `Patrimônio pessoal` hid the personal wealth field.

The new search accepts all three budget spellings and preserves the row order. We checked Portuguese, German, French and Spanish labels using native Windows controls. In the picker, `arvore acucar` located a synthetic file named `ManualSave_Árvore.json` in the campaign `Revolução de Açúcar`. A mismatched turn still excluded it. Searching preserved the source files and timestamps. Wrapped guide assignments continued to require the original game key. The bundled game plugin is byte-identical to 0.24.0.

The Portuguese budget-cap title exposed a separate layout issue at 800 × 620 DIP and 192 DPI. The old title box was 50 physical pixels high, but the selected font needed 92 to draw both lines of `Orçamento: máximo exibido`. In the release executable, moving down the search results with the keyboard gave the title the required 92 pixels and kept the original value and editing controls below it. [Compare the Windows title captures](docs/images/portuguese-field-title.png)

## Floating navigation and the save picker in 0.24.0

We opened the built-in Rizia example from the Windows executable at 192 DPI. The navigation rail stayed inside the window at 1,200 × 790, 800 × 620 and 680 × 485 DIP. The eight page buttons, language control and sponsor button remained reachable. Tests using the release executable and a build with isolated Windows preferences covered 24 window and appearance combinations and 192 page selections. The isolated default view matched the release screenshot pixel for pixel. We also captured Paper, Forest, Fjord and Midnight in the same campaign, plus the Clear, Frosted and Solid finishes.

In the release save picker we filtered to four synthetic campaign files, opened the live setup dialog with Tab and Space, and loaded the Sordland example. All four fixture hashes stayed the same. We measured the live entry title, localized shortcut context and Ctrl + F8 keycap in all eleven languages at four control widths and 96, 144 and 192 DPI. All 132 combinations fit. The updated material tests cover continuous diffusion across a column and color preservation at a pane's boundaries. All eleven local native suites passed, including 1,763 editor checks. The optional in-game DLL matches the 0.23.7 package byte for byte.

## Importing an unchanged patch in 0.23.7

We opened a synthetic Sordland save with government budget 10 in the published 0.23.6 Windows executable. Importing a patch with the single assignment `BaseGame.GovernmentBudget=10` switched to an empty Review page and reported changes waiting to be saved. The save and undo buttons were disabled, and the source bytes were identical after the operation.

In the 0.23.7 ZIP executable, importing that same patch through the Windows file picker kept the budget search and row selected. Keyboard focus returned to Import. Importing 17 opened Review with one change. Repeating that import added no undo step, and importing 10 after Undo preserved Redo.

The release executable passed 15 file-dialog cases. Restoring the only pending field to 10 left Review empty with Save disabled and Undo available. A canceled or invalid import preserved the typed draft and the existing redo history. With a typed budget of 13 followed by an imported 17, two Undo actions showed 13 then 10, and two Redo actions showed 13 then 17. The source file kept its original contents and modification time.

Using the final Windows application source with isolated preferences, we checked the unchanged-import action in all four themes at 1,200 × 790, 800 × 620 and 680 × 485 DIP. Both new status messages fit the footer in all eleven languages at each size. These tests exercised the desktop editor with synthetic data.

## Opening backup files in 0.23.6

On Windows, the published 0.23.5 editor's Open dialog showed only the JSON file in a test folder containing a save, a Studio backup and an unrelated text file. Switching the filter to All files revealed the backup. After opening a backup moved out of the managed directory, Save As was disabled until we edited a field, at which point Save to original also became available. Recovery requires an existing, readable save or backup. [Earlier player discussion of lost progress](https://www.reddit.com/r/suzerain/comments/1xqgwdh/loaded_turn_6_save_took_me_back_to_start_of_the/)

In the 0.23.6 ZIP executable, the Windows Open dialog listed the JSON and the backup by default and hid the unrelated text file. We selected the timestamped backup, pressed Ctrl+S, and used Space to open Save As. Entering `Recovered` produced a byte-identical `Recovered.json`. A second test opened a moved `Palace.BAK`, staged a budget change, and wrote an edited JSON copy. Both source backups kept their original bytes and modification times. Patch import and export continued to select text files. The checks used synthetic campaigns and did not load the recovered saves in the game.

We repeated Ctrl+S with an unedited, moved `Archive.Chapter.03.BAK` in four themes at 1,200 × 790, 800 × 620 and 680 × 485 DIP. In all 12 cases Save As received visible keyboard focus, both button captions fit and Save to original stayed disabled. The backup's bytes and modification time were preserved. These theme checks used the final Windows application source with an isolated preferences key. Native tests also exercised a shell file drop, a JSON hard link to the open backup and the backup-management Restore command.

## File toolbar and glass edges in 0.23.5

Reload and Folder now share one surface. Open and the save picker share another. The canvas shows through a 16 DIP gap between the groups. Fractional backdrop sampling lets a band of color bend around either rounded end without snapping to whole texture samples. The editor keeps its table and numeric fields on opaque surfaces. Apple's adoption guide illustrates grouping toolbar buttons by task, and WWDC26 describes balancing diffusion, highlights and edge contrast. [Apple adoption guide](https://developer.apple.com/documentation/technologyoverviews/adopting-liquid-glass) · [WWDC26 design update](https://developer.apple.com/videos/play/wwdc2026/102/)

We compared the 0.23.4 and 0.23.5 ZIP executables on Windows at 192 DPI. In the wide Chinese layout the new toolbar fits all four icons and labels. Reload reopened the synthetic save and the Open dialog could be canceled with no pending changes. All four commands remain in the keyboard focus order at 1,200 × 790, 800 × 620 and 680 × 485 DIP. We also compared the localized toolbar in all eleven languages at those sizes using isolated preferences. All 132 buttons kept their previous widths. Native rendering checks compare the gap with the actual canvas and verify that buttons within each group share a continuous surface in every palette, including the solid fallback. [Toolbar comparison](docs/images/file-toolbar.png) · [Rizia sample window](docs/images/rizia-workspace.png)

## Finding the Energy Protection Act in 0.23.5

Players use EPA as shorthand for the Energy Protection Act when discussing percentage limits and repeal. In the published 0.23.4 editor we opened a synthetic Sordland save with 1,480 Advanced fields. Searching `EnergyProtectionAct` returned eight policy and turn-three keys. Searching `EPA` returned nine other matches and missed all eight. Searching `EPA 49%` returned zero. [Player discussion of the choices](https://www.reddit.com/r/suzerain/comments/1thsq9t/what_do_you_do_for_gasom_investment_epa/) · [Player guide](https://steamcommunity.com/sharedfiles/filedetails/?id=3019936015)

In the updated editor, the same search returned 17 entries. The eight policy and turn entries appeared first, followed by the nine existing text matches. `EPA 49%` and `49 EPA` each found the two explicit 49-percent fields. `EPA 20%` found only the turn record marked Keep20Percent. The policy marked Default was separately discoverable using `EPA default`. The Rizia search stayed scoped to its campaign. These checks used synthetic saves and examined stored flags.

## Keyboard access to field details in 0.23.4

In the 0.23.3 release ZIP, pressing Tab from the field list selected the entire description. Both Tab and Shift+Tab then left focus in the description. We reproduced this on Economy and Advanced with a synthetic Rizia campaign at 1,200 × 790 and 680 × 485 DIP. Help uses a separate reading pane.

We launched the 0.23.4 ZIP executable in a real Windows window at 192 DPI. Fifteen checks covered Economy, two Advanced fields, Review and Backups at three window sizes. A two-character selection survived moving focus out and back. Page Down scrolled overflowing text and Page Up returned to the beginning. Reading and selecting text left the synthetic save intact.

The same Windows application entry point ran with isolated theme preferences at 1,200 × 790, 800 × 620 and 680 × 485 DIP. All four themes passed the five scenarios at each size. The focus ring measured four physical pixels at 192 DPI and cleared on exit. The screenshot shows the Fjord theme with a partial selection in a Rizia budget description. [Windows screenshot](docs/images/field-description-focus.png)

## Copying a backup in 0.23.3

We opened a synthetic Rizia backup directly in the published 0.23.2 Windows editor. Its empty change preview disabled Save As. Staging six changes enabled both Save As and Save to original, although the writer rejects destinations in the backup directory.

We opened a synthetic Sordland backup in the 0.23.3 ZIP on Windows. Ctrl+S focused Save As and Space opened the system dialog. After cancellation, accepting the suggested `autosave.recovered.json` name produced a byte-identical copy outside the backup folder. Windows chose the isolated test Desktop as its starting location. After changing budget from 10 to 17, canceling preserved the pending edit. A subsequent Save As wrote 17 to the chosen file. The original backup retained its initial bytes throughout. For a regular save, both write buttons were disabled before editing and enabled after a valid change.

For appearance checks, we launched the same Windows application entry point with a temporary settings key. In each of four themes at 1,200 × 790, 800 × 620 and 680 × 485 DIP, Save As was fully visible and received keyboard focus on Ctrl+S. Switching focus away changed four physical pixels at the sampled edge at 192 DPI. The original-file button remained disabled. File-dialog and output-byte checks above used the executable extracted directly from the ZIP.

The native editor suite also checked a nested backup directory and a filename with multiple dots. Recovery preserved a UTF-8 byte-order mark and CRLF line endings. An invalid resource limit still blocked saving. These checks used synthetic files. Game loading of the recovered JSON has not been verified.

## Guide navigation and keyboard reading in 0.23.2

In the published 0.23.1 editor, a complete 17-stop Tab cycle skipped the text on both Help and Licenses. After focusing the text with the mouse, Page Down advanced the license document by 27, 20 or 12 lines at the three window sizes tested. The previous navigation buttons also had identical faces after focus moved away.

The two pages now share a segmented control. The tint and heavier type identify the current document while the keyboard focus ring follows the reader into its opaque text pane. These choices follow Apple's separation of glass navigation from reading surfaces and Microsoft's guidance on keyboard access and visible focus. [Apple materials](https://developer.apple.com/design/human-interface-guidelines/materials) · [WWDC26 design update](https://developer.apple.com/videos/play/wwdc2026/102/) · [Win32 accessibility](https://learn.microsoft.com/en-us/windows/win32/winauto/accessibility-best-practices)

The 0.23.2 ZIP ran on Windows at 192 DPI. We exercised both pages in four themes at 1,200 × 790, 800 × 620 and 680 × 485 DIP, using the built-in Rizia sample. All 24 combinations allowed forward and reverse Tab traversal. Page Up and Page Down scrolled overflowing text. Typing left the text intact and the change preview stayed empty. The focus ring measured four physical pixels and disappeared on exit. Separate render checks sampled the surface beneath the selected labels in each theme across Clear, Frosted and Solid finishes. The sampled contrast reached 4.5:1 or higher for both labels, including the opaque fallback. [Windows screenshot](docs/images/help-navigation.png)

## Finding Rizia per-turn totals in 0.23.1

In the 0.23.0 Windows editor, the built-in Rizia sample returned no results for APT, BPT or EPT on the resource page. Advanced returned one unrelated substring match for EPT. Searching for the full names located the stored authority, budget and energy net changes of +7, +6 and +8. These are the `Resources_AuthorityModifiersTotal`, `Resources_BudgetModifiersTotal` and `Resources_EnergyModifiersTotal` fields. [Field records](docs/FIELD-EVIDENCE.md)

We extracted the 0.23.1 release ZIP and tested 256 searches in the built-in Rizia and Sordland examples across four themes and window widths of 800 and 1,200 DIP. In 128 keyboard checks we entered the results, selected the first row and opened its value for editing. Signed guide entries located the saved totals of 7, 6 and 8. Advanced still offered the existing GlobalPerception substring result below the energy total for bare EPT. Opening the change preview showed zero staged edits after the searches. This was a Windows desktop test with synthetic data. It did not simulate a decree or a turn settlement.

## Desktop appearance and save discovery in 0.23.0

The toolbar bends the application's backdrop perpendicular to the local edge, including around the curved ends. Local brightness influences the tint, while the numerical table retains an opaque background. The sidebar uses a tinted selection, and the icons in the picker and editor share the same stroke weight. In Appearance, three samples render the same colored stripe with the three actual finishes. These choices follow Apple's guidance on limiting glass to navigation and controls, its guidance on icon weight and its 2026 refinements to diffusion, edge contrast and highlights. [Materials](https://developer.apple.com/design/human-interface-guidelines/materials) · [Icons](https://developer.apple.com/design/human-interface-guidelines/icons) · [WWDC26 design update](https://developer.apple.com/videos/play/wwdc2026/102/)

On Windows, we compared wide and compact layouts in all four themes and all three finishes. With reduced motion the glass reflection stays still. When Windows suppresses transparency, the renderer uses the opaque surface. The pictured campaigns are built-in examples or synthetic saves. The three menu samples were compared in Chinese and English, in light and dark themes, with each finish selected in turn. All 20 navigation and file glyphs were checked at 96 and 144 DPI for visible antialiased strokes within their bounds.

The 0.22.1 picker showed an unreadable-file warning after three valid Modding Kit companion files were added beside otherwise unchanged main saves. With 1,001 synthetic main saves and 1,002 recent companions the old scanner listed 998 main saves and counted 1,002 errors. The updated scanner listed the configured maximum of 1,000 main saves with zero errors. This test covered the Kit's file layout. In-game mod compatibility has not been verified. [Modding Kit v2.4 save implementation](https://github.com/suzerain-modding/suzerain-modding-kit/blob/v2.4/SuzerainModdingKit/Save/SaveManager.cs)

## Reloading a field in 0.22.1

We opened a synthetic Sordland save in the released 0.22.0 Windows executable, searched Advanced for `BaseGame.Public_Opinion` and saw one row with a value of 9. After an external write changed it to 17, clicking Reload removed the search text, displayed 51 rows and selected another field with a value of 8. Entering the query again revealed 17. A player had described reopening a save to compare public opinion across choices. The loss of selection was reproduced in Studio. [Player discussion](https://www.reddit.com/r/suzerain/comments/1qq1buh/the_assembly_always_overturn_my_vetos_for_the/)

On Windows, the 0.22.1 editor retained the query, selected row and keyboard focus while the file on disk changed from −9.5 to 23.25. Reload also retained a manually selected second match. Opening another file in the same campaign cleared the old search and showed the new file's data. We repeated these checks at 1,200 and 800 DIP in each of the four themes using synthetic saves and an isolated test profile.

## Desktop materials in 0.22.0

The Windows editor uses its own renderer for a full-height sidebar, a shared file toolbar and a campaign-aware save picker. Clear and Frosted take their color from the application canvas. Solid uses the theme’s opaque surface. Numerical rows keep a stable background in all three finishes. These choices draw on Apple's guidance for navigation materials and its 2026 refinements to translucency and sidebar structure. [Apple Human Interface Guidelines](https://developer.apple.com/design/human-interface-guidelines/materials) · [Platforms State of the Union, WWDC26](https://developer.apple.com/videos/play/wwdc2026/102/)

Native tests compare the same control over light and dark backgrounds in each theme. The Frosted finish transmits less background contrast than Clear, and Solid returns the theme's panel color. In an isolated Windows profile we selected finishes from the actual menus, switched between the picker and editor, reopened the app and verified the saved preference. With transparency disabled the editor used Solid. We also checked the picker at 200% scaling with four themes and two widths, using synthetic files.

## Looking up public opinion in 0.22.0

In the 0.21.1 Windows editor, searching for 民意 or “public approval” in the Sordland and Rizia examples returned no rows even though both files contained a public opinion field. The desktop editor now recognizes those terms and the guide abbreviation PO. Each campaign uses its own total opinion field. In Advanced, an exact PO query puts the total first and retains other matches such as Manpower. We checked 288 searches and 32 keyboard focus transitions across four themes at widths of 800 and 1,200 DIP. A separate check used the EXE extracted from the release ZIP.

The live panel reads the active campaign’s numeric Dialogue System variable when the scene, turn, story and loaded save match. The indicator is read-only. In simulated Sordland and Rizia sessions we checked zero, negative and fractional scores, missing and invalid variables, refreshes during editing, and campaign switches. An unavailable score left resource editing available. The Chinese and English layouts were checked across four themes and compact and wide simulated screens. This readout has been compiled against the local Steam interop assemblies and tested with game API doubles. Its value and appearance in a running game have yet to be independently verified. [Sordland and Rizia field records](docs/FIELD-EVIDENCE.md)

## Custom field names in 0.21.1

We opened synthetic saves containing custom Unicode fields in the released 0.21.0 desktop editor. The Chinese field list corrupted all-Chinese labels and dropped letters or characters in mixed-script labels. Searching for the raw name found the field, but pasting its quoted assignment returned no results. A separate CSV reader confirmed that the raw key survived export while its display label was corrupted.

In 0.21.1 the display label preserves mixed-script segments and applies the existing Traditional Chinese display rules where selected. Quoted assignments and prefixes find the original field without staging the value from the query. We compared the Simplified and Traditional Chinese labels of all 4,097 catalogued stock keys with 0.21.0. Both sets were identical. A UTF-8 CSV round trip also preserved punctuation, the original key, and pending boolean values.

## Desktop materials and backup selection in 0.21.0

The desktop renderer samples the editor’s own canvas beneath floating controls. The updated edge has a narrow dark outline and a directional highlight. Adjacent file actions share a continuous surface. Resource values sit on one solid panel. These choices follow Apple’s guidance on functional layers, diffusion and legibility. [Materials](https://developer.apple.com/design/human-interface-guidelines/materials) · [WWDC26 material refinements](https://developer.apple.com/videos/play/wwdc2026/102/?time=1363)

We compared both campaigns at five window widths in all 11 interface languages using synthetic saves. No additional text clipping was observed relative to 0.20.3, including with three-digit balances. An offscreen Windows drawing check verified the stationary reflection with reduced motion, the solid fallback, and different hover and pressed states. GDI handle counts remained stable over 3,000 pointer and press redraws.

With 44 synthetic backups, refreshing the list in 0.20.3 left backup 43 selected but showed the top of the list. In 0.21.0 the selected backup stays in view. If an external change invalidates a backup after preview, the restore confirmation closes and the original save retains its bytes. The local native editor suite passed 1,181 checks. Save I/O passed 58 checks.

## Reopening the current save in 0.20.3

A Rizia player described accidentally reloading a slot saved two minutes earlier. To check how the picker distinguishes similar slots, we opened the older of two synthetic files named `Active_slot.json` in different directories. In the 0.20.2 picker, Ctrl+L selected the newer file in the other folder. [Player account](https://www.reddit.com/r/suzerain/comments/1vg1em9/i_accidentally_reloaded_the_game_and_it_changed/) · [Steam guide to identifying save slots](https://steamcommunity.com/sharedfiles/filedetails/?id=3341333208)

The 0.20.3 picker selected the open file in its original position in the newest-first list, including when the opening path differed in letter case. With no open file, or after the open file was moved away, the first result was selected. Refreshing after choosing a different row preserved that choice. We exercised the production picker in a private Windows desktop with an isolated settings key and synthetic save directories, across four themes at 614 and 1,010 DIP at 200% scaling. Keyboard focus stayed in search on opening. All three fixture files retained their contents and modification times.

In a separate 43-save library, reopening the picker at 614 DIP scrolled the current file into view at row 43, with rows 41 through 43 visible.

## Reviewing changes with the arrow keys in 0.20.2

In the published 0.20.1 Windows executable, pressing Ctrl+S from the value input showed a two-row review but left focus on the main window. Pressing Tab reached the language selector. This was reproduced locally. A player discussion illustrates why distinguishing budget from its cap matters when reviewing edits. Microsoft's keyboard guidance describes using arrow keys to navigate within a list. [Steam discussion](https://steamcommunity.com/sharedfiles/filedetails/?id=3463349353) · [Windows keyboard interaction guidance](https://learn.microsoft.com/en-us/windows/apps/develop/input/keyboard-interactions)

We tested the 0.20.2 ZIP's executable with a synthetic Sordland save. Ctrl+S focused the change list, Down inspected the second change, and a second Ctrl+S kept that row selected. An empty review focused its navigation button. After an invalid number triggered a warning, dismissing the warning returned focus to the value input for correction. The source save retained its bytes and modification time. Native window checks covered all four themes at 800 and 1,200 DIP at 200% display scaling.

## Typing while the save picker scans in 0.20.1

Players describe checking the correct slot name before loading an edited save. In our 0.20.0 Windows test, opening the picker and immediately typing `rizia` left the search empty and all six synthetic saves visible. Clicking into the search box first returned the three Rizia saves. The picker disabled the initial focus control during its scan. [Player discussion](https://www.reddit.com/r/suzerain/comments/1lkdjif/guys_i_have_trouble_saving_my_edits/) · [Steam save editing guide](https://steamcommunity.com/sharedfiles/filedetails/?id=3341333208)

With the updated picker, the same keystrokes during a scan returned all three Rizia saves. We also cleared the search during a refresh, selected a campaign using the keyboard, and checked that completion left focus on the campaign selector. The test opened a matching synthetic save with Down and Enter. We ran it in a private Windows desktop with an isolated profile, six synthetic saves, all four themes and widths of 614 and 1,010 DIP at 200% scaling. All six files retained their original contents and modification times.

## Glass controls and readable values in 0.20.0

The sidebar and file tools sample the window's own backdrop. A narrow highlight follows the pointer along a control's rim. Data tables, text inputs and the change review keep a solid reading surface. The diffuse background, directional highlight and darker edge follow Apple's 2026 material refinements. Solid fallbacks respect Windows transparency and high-contrast preferences. [Apple material guidelines](https://developer.apple.com/design/human-interface-guidelines/materials) · [WWDC26 material demonstration](https://developer.apple.com/videos/play/wwdc2026/102/?time=1363) · [Windows guidance on layered materials](https://learn.microsoft.com/en-us/windows/apps/design/style/acrylic)

We opened the native editor on the built-in Rizia campaign in four themes at 800 and 1,200 DIP and 200% display scaling. The picker was exercised with synthetic saves at 614 and 1,010 DIP in each theme. Checks covered moving keyboard focus from search to results, clearing an empty result, opening a sample and switching glass off and on. Moving the pointer between two positions on the same button moved its highlight. [Editor screenshots](docs/images/appearances.png) · [Save picker](docs/images/save-picker.png)

The live panel and choice tooltip use a shared, cached texture with a curved reflection. In simulated campaigns, the panel tests checked keyboard input, both languages, compact layouts and text contrast over the brightest and darkest parts of the texture with black and white scene backgrounds. The live preview image comes from the production panel's drawing instructions with synthetic Rizia data. The new in-game material still awaits verification inside a running campaign. [Simulated panel](docs/images/live-glass-preview.png)

## Editing search results with Enter

In the 0.19.1 Windows editor, pressing Down from the search box focused the results, but pressing Enter left focus in the list. With the packaged 0.19.2 editor, Enter selected the whole budget value for typing. After typing 24, pressing Enter again staged the edit. On yes/no fields, focus landed on the current choice. We tested both choices, empty results, and a pending change in the review list. The synthetic save kept its original bytes and modification time in all four themes at 800 and 1,200 DIP with 200% display scaling.

## Finding the most recent save in a large library

With 2,000 older synthetic saves in one folder and one newer save in another, the 0.19.0 picker could miss the newest save when it scanned the older folder first. The updated scan compares modification times across the entries it visits before parsing up to 2,000 eligible JSON files. The separate 20,000-entry traversal limit still applies.

In a real Windows picker with 2,001 synthetic JSON files, the newest save appeared first, could be found by name, and opened with Enter. The test covered all four themes at 650 and 1,010 DIP at 200% scaling. All file contents and modification times were preserved.

## Liquid Glass on Windows in 0.19.0

The editor draws light-catching edges and translucent navigation over a softened sample of its own background. Save values and the change review retain solid surfaces. The choice of material is independent of the four color themes. These decisions follow Apple's guidance on separating navigation from content and its 2026 refinements for readable edges. [Apple materials guide](https://developer.apple.com/design/human-interface-guidelines/materials) · [WWDC26 design update](https://developer.apple.com/videos/play/wwdc2026/102/?id=206)

On a Windows desktop at 200% scaling, we checked all four themes in the native editor at 800 and 1200 DIP and the picker at 614 and 1010 DIP. The editor opened the built-in Rizia sample. The picker filtered six synthetic files, recovered from an empty result and moved focus from search into the list with Down. Switching the material retained the current theme and field draft. Disabling transparency in an isolated test profile suppressed the effect. [Editor screenshots](docs/images/appearances.png) · [Save picker](docs/images/save-picker.png)

For the 0.19.0 Ctrl+F8 panel and choice tooltip, tests exercised the production drawing and input code using Unity test doubles. Panel previews used synthetic campaign values, four palettes, three screen sizes and two languages. The image is a simulated render. An in-game visual check of this version is still outstanding. [Panel preview](docs/images/live-glass-preview.png)

## Keyboard redo in 0.18.3

In a synthetic Sordland save, we changed the budget from 10 to 22 and undid the change. In the released 0.18.2 editor, pressing Ctrl+Y in either the search box or the value box staged 22 again. In 0.18.3 the budget stayed at 10 until we pressed Down from search and used Ctrl+Y in the results list. The native Windows checks covered all four themes at 800 and 1200 DIP, 200% scaling. The source save kept its original contents and modification time.

## Guide prefix search in 0.18.2

In the bundled Rizia sample, pasting the opening of a quoted relationship key into Advanced search returned zero rows in 0.18.1 and all seven matching rows in 0.18.2. A complete Vina assignment returned just her field. We checked both search forms in the native Windows editor at 200% scaling, in all four themes at window widths of 800 and 1200 DIP. Down moved focus to the results and Escape cleared the focused search. The sample file kept its original bytes.

## Export checks in 0.18.1

On synthetic Rizia saves, the CSV contained the same three resource caps as the review, patch and saved copy. In the native Windows editor, CSV and TXT exports to a backup subfolder were rejected in all four themes at both window widths. Exporting to an ordinary folder succeeded. [Tests and results in PR #2](https://github.com/lingjieheti/suzerain-save-studio/pull/2)

## Desktop save editing in 0.18.0

The maintenance changes were tested on Windows with synthetic Sordland and Rizia saves. Coverage includes conflicts when saving to an existing or new slot, signed numeric values in CSV, GB and PW search, large save directories, and field-specific errors during patch import. Native picker checks covered local modification time searches across four themes and two window widths. [Test cases and results in PR #1](https://github.com/lingjieheti/suzerain-save-studio/pull/1)

## Support options in 0.17.5

The editor and project support page offer a WeChat appreciation code, PayPal and USDT on TRON (TRC20). The GitHub page links to the original WeChat artwork. The editor embeds the full white code panel from that image for offline display.

## Support options in 0.17.4

The desktop editor and GitHub support page offer WeChat Pay, Alipay, PayPal and USDT on TRON (TRC20). The desktop Windows checks covered selecting all four methods with the keyboard in eleven languages and fitting the payment instructions and available actions into two compact window sizes. The original four images were decoded offline to verify their destinations.

## Compact support window and release packaging in 0.17.3

- Native Windows tests exercise both payment methods across eleven interface languages at two compact window sizes. They check that the action and Close buttons fit without overlapping and that resizing back restores the normal layout.
- Packaging checks compare the built editor's Win32 file and product versions with the version on the ZIP. A local test with the withdrawn 0.17.1 executable confirmed that packaging rejects a version mismatch. The quick-start guide links to the companion guide on GitHub and to its bundled copy in the ZIP.

## In-app support in 0.17.2

- The desktop editor passed 860 local checks. All eleven interface languages offered two payment methods, PayPal and USDT on TRON (TRC20). The two retired bitmap resource IDs were absent from the built executable.
- A local QR scan of the documentation found no codes in the ten product screenshots. Each of the two sponsor images decoded to its listed payment destination.

## Ctrl-triggered choice previews in 0.17.1

A standalone left or right Ctrl tap toggles a preview for the pointed choice. Moving to another choice dismisses it. The existing preference is shared between the desktop editor and the game.

- Tested on Windows Steam build 175 with a copy of a Sordland campaign. At the family-origin choices, a left Ctrl tap showed the middle-income effects and a right Ctrl tap dismissed the tooltip on the same option. The dialogue stayed at the selection screen.
- The Windows build passed 98 input/tooltip checks and 307 live panel checks. Regression coverage includes single-frame taps, a key already held when Ctrl is tapped, Ctrl+F8, repeated key events, focus loss, scene changes, and recycled choice controls. The effect parser, dialogue-path and live-state suites passed 47, 54 and 73 checks respectively.

## Choice previews in 0.17.0

- The desktop and in-game switches use the same per-user setting. A new profile starts with previews off. A preview reads the option bound to the hovered control. It does not invoke the option, evaluate Lua or save game state.
- On the Steam Windows 3.1.0 build 175, the release DLL was run with a separate Sordland campaign copy. Hovering the rich, middle-income and poor family origins showed different wealth and public-opinion changes without advancing the dialogue. Wealth still read 0 after comparing all three. Selecting the poor family then took wealth to 1 as previewed. The desktop-enabled switch carried across a game restart and turning it off hid the tooltip. [In-game screenshot](docs/images/choice-preview.jpg)
- The other control families have local binding and synthetic coverage. Their entire story branches have not been played through for this release.
- Synthetic tests exercise Lua and Articy instructions, absolute values and deltas, capped summaries, localized output, hidden single-path dialogue nodes, conditional and cyclic paths. UI tests cover disabled options, binding changes on reused buttons, occluded choices, tooltip geometry, the current carousel item, bill actions and theme changes.
- Local regression runs passed 947 native editor checks, 233 read-only checks across 21 campaign files, 73 simulated live-state checks, 304 panel checks, 47 effect-parser checks, 54 dialogue-path checks and 59 hover checks. The local Windows account skipped symlink creation. The system clipboard test runs on the GitHub-hosted Windows runner.
- To run the standalone choice and pointer suites, use `dotnet run --project tests/choices/ChoiceChecks.csproj -c Release` and `dotnet run --project tests/hover/HoverChecks.csproj -c Release`. Dialogue-path tests run with the existing live-state project.

## In-app support in 0.16.3

- Opened **Support the author** from the save picker and the editor in the extracted release. Closing the window preserved the picker search and an unapplied edit in the Rizia sample. The arrow keys switched methods and Escape returned to the editor.
- Verified the PayPal destination and the TRON address in the app against the published codes.
- Checked the localized donation controls and complete address across all eleven languages. A compact-window layout check exercised 100%, 125%, 150% and 200% scaling. The full local run passed 943 editor checks and 233 read-only campaign checks. Clipboard writes are exercised only on the disposable GitHub-hosted Windows runner. The unchanged optional companion passed 73 simulated state checks and 296 panel checks.

## Chinese font selection in 0.16.2

- Opened both the save picker and editor from the packaged executable on Windows. On this PC, both menus showed **自动（微软雅黑 UI）** checked, offered Noto Sans SC and displayed **苹方 SC（未安装）** disabled. PingFang rendering on a machine with the font installed has not been verified.
- Compared six native views with the same campaign fixtures, window sizes and 200% scaling. Checked the editor and picker at two widths, review and guide search. The final executable reproduced all six candidate screenshots pixel for pixel. [Chinese font comparison](docs/images/chinese-fonts.png)
- The offline PingFang specimen uses only device fonts. Edge checks on this Windows PC covered the missing-font case, disabled JavaScript and viewport widths of 320, 390 and 1024 pixels. The Apple-device sample awaits an on-device visual check.
- The local suite passed 646 native editor checks and 233 read-only campaign checks. It covered retaining draft input and search text while switching fonts. One discovery check for creating a symbolic link was skipped on this local Windows account. The optional companion passed 73 simulated live-state checks and 296 simulated panel checks and matches the shipped 0.16.1 DLL byte for byte.

## Typography in 0.16.1

- Compared the released 0.16.0 editor and the extracted 0.16.1 executable on the same Windows desktop at 200% scaling. Six views used the same synthetic saves and window dimensions. Additional wide and compact Chinese and English views exercised all four themes. The theme/language capture harness isolated user preferences. [Before and after](docs/images/typography.png)
- The native editor suite passed 609 checks. Font measurements cover 100%, 150% and 200% scaling, equal advances for the digits 0–9 and enough vertical space for search and numeric input. At compact width, localized table headings were checked in all eleven languages. A separate two-campaign check measured 396 resource-label extents at three window sizes.
- Installed the packaged companion DLL on the Windows Steam build (3.1.0, build 175). Opened the panel at the main menu with Ctrl+F8 and switched from English to Simplified Chinese. The title, waiting state, buttons, four theme names and shortcut appeared correctly in both languages. All 21 campaign save files retained their original SHA-256 hashes. [In-game screenshot](docs/images/live-panel-preview.png)
- The live suites passed 73 simulated campaign checks and 296 simulated panel checks, including long signed values at compact widths. Live resource writes were tested with the simulated campaigns for this typography update.
- The full local desktop suite passed, including 39 synthetic file-I/O checks and 233 read-only checks on 15 Sordland and 6 Rizia saves. The local discovery suite skipped the symbolic-link creation case because the Windows account could not create the link.

## Search and backups in 0.16.0

- Checked combined campaign, slot-type and turn queries in the native picker, including turn 3 versus 13. The fixture suite also covers digits in filenames, the five game slot prefixes and localized turn/type terms.
- Exercised the executable extracted from the ZIP at picker sizes of 535×440 and 1010×624 and editor sizes of 680×485 and 1160×770 logical pixels. Search, clear, preview, and individual reversion worked using seven synthetic saves. All seven source files retained their original bytes.
- Reproduced the failed guide lookup in the native editor before fixing it. Copied Lua and JSON-escaped assignments now locate the exact field. Ordinary text still returns multiple results. A Rizia sample with an energy stock, turn total and income modifier exercises their ordering and the return to alphabetical browsing after clearing the search.
- Tested similar slot names, filenames containing timestamps, manually named backups and older backup names. Backups can be opened and saved as new copies outside the backup directory. Overwriting files in that directory is blocked.
- Read 15 Sordland and 6 Rizia saves and ran 233 checks on parsing, in-memory edits, export and undo. The 73 simulated live-state and 218 panel checks passed. The bundled companion DLL matches the previous release byte for byte.
- The local build passed 201 native editor checks and 39 synthetic file I/O checks. The discovery suite skipped its symbolic-link creation case because the local account could not create one. Two packages produced from the same compiled files had identical SHA-256 digests.

## Fjord in 0.15.1

The desktop resource strip was checked with both embedded campaigns, 11 languages and three window sizes (1160×770, 840×650 and 680×630). All 396 text-width checks passed. Native Windows screenshots also confirmed the longer French and Russian Sordland economy labels at compact width.

The desktop and optional live panel now start in Fjord when the Windows appearance preference is missing or invalid. The four saved theme IDs retain their meanings. Existing explicit selections, including Paper, are covered by the preference tests. The live panel passed 73 simulated game-state checks and 218 panel checks. The live panel image uses synthetic values rendered from the production drawing code.

## Visual update in 0.15.0

- Tested the Windows workspace with the built-in Rizia sample and the picker with six synthetic saves. Checked wide (1160×770), compact (840×650) and minimum (680×485) editor windows. In the minimum advanced layout the search field occupies its own row. All three filter/import controls have space for their labels in each of the 11 desktop languages. The selection, keyboard focus, long field titles and scrollable notes have dedicated checks in the native suite.
- Captured all four themes from the Windows executable. At 535×440 the picker keeps the primary action visible, including the longer French and Russian captions. The capture process restores the previously selected user preferences.

- The live panel groups resource choices and adjustment buttons. The confirmation view measures the complete value pair using the interface font so the arrow and long signed numbers fit the available space.
- The production plugin built against the local Steam/BepInEx installation. The release passed 73 simulated campaign checks and 206 panel checks, including 24 contrast checks covering grouped controls across the four palettes. The panel screenshots in this release were rendered from the production UI code with sample values.

## Player-requested changes in 0.14.0

- The Windows executable opened the built-in Rizia campaign on a private desktop. Searching for “每回合能源” identified the energy net-change field. At two window sizes, the resource overview displayed current stocks, turn totals and caps. Pending cap adjustments are included in the preview.
- Bookmarked two fields, opened the same campaign in another editor process, filtered the favorites, removed one and checked campaign isolation against the Sordland example. Fifteen isolated registry tests cover persistence, multi-window writes and missing or malformed data. Original game saves were not used for these checks.
- Ran 73 live state checks and 182 panel checks against simulated campaigns and Unity controls. Keyboard and pointer tests exercise all four adjustment buttons, repeated steps, confirmation, in-game value changes, cap changes and integer bounds. The panel tests run in Windows CI at three screen sizes and in four themes. The new relative controls have been exercised in simulation. The earlier live Steam checks are documented below.

## Native editor and files

- Exercised both embedded campaigns through the startup picker. Exported a Sordland sample with its budget changed from 10 to 15 and reopened the output.
- Used multi-word Chinese and raw-key queries on common and advanced pages, including an empty result. Verified selection memory, invalid-input handling, individual reversion, undo/redo and the counts for linked Rizia resource caps.
- Inspected the wide and compact editor layouts in Chinese and English at 200% Windows scaling. The editor screenshots use embedded examples. The save library screenshot uses six synthetic campaign files. Its search, empty results, keyboard focus and campaign choices were exercised in a native Windows dialog.
- Opened a scratch copy of a synthetic save through the executable, applied a budget increase and confirmed that only the expected numeric bytes changed. The pre-save backup matched the original byte for byte. Restoring through the Backups page reproduced the original and kept the modified version as a second backup.
- All 30 synthetic file I/O and setup checks and 159 native editor checks passed, including external modifications, concurrent saves, campaign isolation, the sample overwrite guard, existing plugin handling and theme changes during an active edit.

## Appearance

- Selected all four themes from the actual Windows popup. Exercised both the save picker and editor, including keyboard selection, cancellation, active search, a pending numeric edit, an invalid draft, undo history and restart persistence. Wide and compact layouts were inspected at 200% scaling. The four-theme comparison shows the same embedded Rizia example.
- The native test suite checks localized theme names in all 11 interface languages and exercises missing, invalid and valid preferences in an isolated user registry. The game panel tests independently read and write the same Windows DWORD and reload it when the panel opens.
- In v0.13.2 the native suite checks a minimum text contrast ratio of 4.5:1 for column headings, selected rows, hovered sidebar labels and primary buttons in each theme. The overlay also passed 52 contrast checks across its four palettes.
- Switched all four themes in the running Steam game's Ctrl+F8 panel over the Load Game list. With the panel closed, clicking a campaign group folded it. The same click on an overlaid theme button changed the theme and left the group folded. Closing the panel restored the group's click behavior.

## In-game plugin

- Compiled the .NET 6 IL2CPP plugin against a local Steam installation and BepInEx 6.0.0-be.755 with zero warnings and zero errors. The release includes only the project's plugin DLL.
- All 61 simulated campaign checks and 37 offline panel checks passed for v0.13.2. The panel checks cover keyboard input, confirmation, refresh, theme changes and the pointer target at four screen sizes. The panel image in the guide is an offline rendering with synthetic values.
- Exercised the installer's present/missing-DLL dialogs. From the packaged layout, selected a synthetic game executable through the Windows file chooser and verified the installed plugin bytes.
- In v0.13.0, the plugin ran inside the Windows Steam game with a copy of a real Sordland campaign. The operator changed the government budget from 16 to 17 and restored it to 16. The panel read back both values from the active campaign.
- In a live Sordland campaign, v0.13.1 changed the government budget from 16 to 17 and personal wealth from 1 to 2, and restored both original values. After each of the four writes, the game's native top bar and the Ctrl+F8 panel showed the expected value. The Rizia budget, authority and energy checks used simulated campaigns only.

## Automated and read-only coverage

| Suite | Result |
| --- | --- |
| Parser and renderer | 265 checks passed |
| Session history and patch format | 158 checks passed |
| Save discovery | 23 checks passed. The filesystem symlink test was skipped locally because the account could not create a test symlink. |
| Interface localization | 4,369 checks passed |
| Curated labels | 452 translations across four western languages verified, plus 1,489 checks for eastern languages, Russian and Turkish |
| Display values | 90,256 checks across 11 languages |
| Advanced Chinese names | 24,617 checks across 4,097 fields |
| Local game saves | 233 read-only checks covering 15 Sordland and 6 Rizia files, with zero discovery errors |

For the read-only run, edits and patch round trips were rendered in memory. SHA-256 values before and after matched for every original player save. The published repository includes synthetic fixtures and key/type inventories. Actual player saves are excluded.

The observed save versions were 3.1.0.1.175 and 3.1.0.1.137. Loading numeric changes made with the desktop save editor, in-game event outcomes, unobserved formats and Wine remain unverified. The executable is unsigned.

## Reproduce

Build with `build.ps1 -CompilerKind GCC`, then run `test.ps1 -Compiler <g++.exe>`. Pass `-SaveDirectory <folder>` for the optional read-only check. The default suites use synthetic fixtures. The application's dependency notices are available from Help and in the source tree.

Run `dotnet run --project tests/live/LiveChecks.csproj -c Release` with a .NET 6 SDK to reproduce the simulated campaign suite. To build the actual plugin against your installation, follow the [live panel guide](live/README.zh-CN.md).

The panel test suite can be reproduced on Windows with `dotnet run --project tests/panel/PanelChecks.csproj -c Release`.
