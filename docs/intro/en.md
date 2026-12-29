# Suzerain Save Studio

🌐 [Languages](../../README.md#languages)

I used to edit my *Suzerain* saves by hand. Loading the same save twice every time got old, so I made this tool for myself. You can edit a save file or adjust resources while you play. With choice previews turned on, hover over a choice and tap **Ctrl** to see its known direct effects. I’ve added a few other little features along the way. [I’d love to hear your suggestions.](https://github.com/lingjieheti/suzerain-save-studio/issues)

**[Download the Windows 10/11 x64 preview](https://github.com/lingjieheti/suzerain-save-studio/releases/download/v0.27.0/SuzerainSaveStudio-0.27.0-Live-Preview-win-x64.zip)** · [Release notes and checksum](https://github.com/lingjieheti/suzerain-save-studio/releases/tag/v0.27.0)

**v0.27.0 · Build 220**

The Neutral Lens adds 37 commonly used fields including TV budget, stress, personal wealth, audience rating and relationships. Open the third practice save to try the two budget and stress shortcuts.

Sort saves by clicking the file, campaign, turn or modification time heading. On a field page, press **Ctrl+1 / Ctrl+2 / Ctrl+3** to jump to the resource cards from left to right. Press **Enter** to stage the edit and **Ctrl+S** to review it.

In the save picker or editor, open **Appearance** and choose **Clear**, **Frosted** or **Solid** for any of the four color themes.

The floating sidebar marks your current page even when the window is narrow enough to show only icons. In the save picker, choose **Live mode** for the in-game panel, or open one of the three practice campaigns. [View the editor](../images/rizia-workspace.png) · [View the save picker](../images/save-picker.png)

Press **Ctrl+F8** to check the current campaign’s internal public opinion score when available. Search for `PO` in the desktop editor’s Advanced tab to find the saved score.

To check a choice before selecting it, enable **Preview choices with Ctrl** in the **Ctrl+F8** panel, then close the panel. Point to a choice and tap either Ctrl key. Tap Ctrl again or move away to hide the tooltip. To preview another choice, point to it and tap Ctrl. The feature is off by default. Some later outcomes depend on how the story unfolds.

## Try a save

In the Simplified and Traditional Chinese interfaces, open the appearance menu to choose a local Chinese typeface. The automatic setting looks for the matching PingFang family first, followed by the Windows Chinese UI font.

1. Extract the ZIP and open `SuzerainSaveStudio.exe`. Pick a built-in sample to try the editor, or save and quit your game before opening your own file.
2. Search for a field, enter a value and choose **Apply**. Open **Review changes** to compare the old and new values. Use **Save as** to create a copy. The editor makes a backup when you overwrite a save.
3. Return to the game’s main menu and load the edited save.

## Adjust a resource while playing

The optional in-game panel requires Suzerain 4.0 on Steam and BepInEx 6 IL2CPP. For live mode on 3.1, use [v0.24.4](https://github.com/lingjieheti/suzerain-save-studio/releases/tag/v0.24.4). Choose **Live mode** in the editor to install the plugin, then load a campaign and press **Ctrl+F8**. In Sordland you can adjust government budget and personal wealth. In Rizia you can adjust budget, authority and energy. In The Neutral Lens you can adjust TV budget, personal wealth and stress. With the input focused, use **↑ / ↓** to adjust the draft by 1 or hold **Shift** to adjust by 5. Preview the new value and confirm to write it to the running game.

The panel is available in English and Chinese. The v0.26.0 panel has been checked with simulated campaigns. Sordland budget and wealth changes were checked in a live campaign on v0.13.1. [Verification details](../../VALIDATION.md)

<a name="support"></a>

## Support the project

If this saves you a few trips through a save file, you’re welcome to buy me a coffee. Any amount is appreciated.

[View payment options](../../SPONSOR.md) — WeChat appreciation code · PayPal · USDT
