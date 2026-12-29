using System;
using System.Linq;
using System.Runtime.InteropServices;
using Microsoft.Win32;

using SuzerainSaveStudio.Live;
using UnityEngine;
using UnityEngine.SceneManagement;

internal static class Program
{
    private const string Budget = "BaseGame.GovernmentBudget";
    private const string SordlandOpinion = "BaseGame.Public_Opinion";
    private const string RiziaOpinion = "RiziaDLC.Country_PublicOpinion";
    private const string RiziaBudget = "RiziaDLC.Resources_Budget";
    private const string RiziaCap = "RiziaDLC.Rizia_HUDStat_Budget_Max";
    private static readonly LivePanel Panel = new(IntPtr.Zero);
    private static int checks;

    private static void Check(bool condition, string description)
    {
        if (!condition) throw new Exception(description);
        ++checks;
    }

    private static void Frame(EventType type, KeyCode key = KeyCode.None, bool control = false,
        Vector2 position = default, bool shift = false)
    {
        Event.current = new Event { type = type, rawType = type, keyCode = key,
            control = control, shift = shift, mousePosition = position };
        Panel.OnGUI();
    }

    private static void Click(string label)
    {
        Frame(EventType.Repaint);
        var rect = GUI.Buttons[label];
        var center = new Vector2(rect.x + rect.width / 2, rect.y + rect.height / 2);
        Frame(EventType.MouseDown, position: center);
        Frame(EventType.MouseUp, position: center);
        Frame(EventType.Repaint);
    }

    private static void Key(KeyCode key,bool shift = false)
    {
        Frame(EventType.KeyDown, key, shift: shift);
        Frame(EventType.KeyUp, key);
        Frame(EventType.Repaint);
    }

    private static void Poll()
    {
        Time.realtimeSinceStartup += 2f;
        Frame(EventType.Layout);
        Frame(EventType.Repaint);
    }

    private static void LoadCampaign(string story)
    {
        Managers.Instance = new Managers { GameFlowManager = new GameFlowManager() };
        PersistenceManager.Instance = new PersistenceManager
        {
            Story = story, activeSaveFile = new SaveFile { saveData = new SaveData { currentStoryPack = story } }
        };
        SceneManager.Handle = 1;
        SceneManager.Loaded = true;
    }

    private static void ThemePreferences(RegistryKey root)
    {
        const string path = @"Software\SuzerainSaveStudio";
        const string name = "Appearance";
        Check(PanelPreferences.ReadAppearance() == PanelAppearance.Fjord, "A new profile opens in Fjord");
        Check(PanelPreferences.ReadChinese(true) && !PanelPreferences.ReadChinese(false),
            "On first launch the language follows the supplied game default");
        Check(PanelPreferences.WriteChinese(true) && PanelPreferences.ReadChinese(false),
            "An explicit panel language survives the game default changing");
        Check(PanelPreferences.WriteChinese(false) && !PanelPreferences.ReadChinese(true),
            "Choosing English persists for future hover previews");
        using var key = root.CreateSubKey(path);
        key.SetValue("GlassEffects", 0, RegistryValueKind.DWord);
        Check(!PanelPreferences.ReadGlassEffects(), "The desktop glass toggle also applies to the game panel");
        key.DeleteValue("GlassEffects");
        using var personal = root.CreateSubKey(@"Software\Microsoft\Windows\CurrentVersion\Themes\Personalize");
        personal.SetValue("EnableTransparency", 0, RegistryValueKind.DWord);
        Check(!PanelPreferences.ReadGlassEffects(), "Reduced Windows transparency overrides the default glass material");
        personal.DeleteValue("EnableTransparency");
        Check(key.GetValue(name) == null, "Choosing the initial palette does not create a user preference");
        foreach (int index in new[] { 0, 1, 2, 3 })
        {
            Check(PanelPreferences.WriteAppearance(index) && PanelPreferences.ReadAppearance() == index,
                $"An explicit selection of {PanelAppearance.Choices[index].English} persists");
        }
        key.SetValue(name, -1, RegistryValueKind.DWord);
        Check(PanelPreferences.ReadAppearance() == PanelAppearance.Fjord, "A negative palette index falls back to Fjord");
        key.SetValue(name, PanelAppearance.Choices.Length, RegistryValueKind.DWord);
        Check(PanelPreferences.ReadAppearance() == PanelAppearance.Fjord, "An unknown palette index falls back to Fjord");
        key.SetValue(name, "0", RegistryValueKind.String);
        Check(PanelPreferences.ReadAppearance() == PanelAppearance.Fjord, "A preference of the wrong type falls back to Fjord");
        key.DeleteValue(name);
    }

    private static void DraftAndKeyboard()
    {
        LoadCampaign("StoryPack_Main");
        VeinsRuntimeManager.Put(Budget, 22);
        VeinsRuntimeManager.Put("BaseGame.PersonalWealth", 2);
        Panel.Awake();
        Frame(EventType.KeyDown, KeyCode.F8, control: true);
        Frame(EventType.KeyUp, KeyCode.F8);
        Frame(EventType.Repaint);
        var fjord = PanelAppearance.Choices[PanelAppearance.Fjord];
        Check(GUI.Fills[0] == (PanelPreferences.ReadGlassEffects() ? fjord.GlassFace : fjord.Background),
            "The panel opens using Fjord when there is no saved choice");
        Check(!GUI.Labels.Any(label => label.Contains("opinion score")), "Absent opinion has no display row");
        foreach (var (button, expected) in new[] { ("+5", "27"), ("-1", "26"), ("-5", "21"), ("+1", "22") })
        {
            Click(button);
            Check(GUI.DisplayedDraft == expected && VeinsRuntimeManager.Writes.Count == 0, button + " affects only the draft");
        }
        // Clicking +1 leaves it focused. Tab advances to +5, Preview, and then Confirm.
        Key(KeyCode.Tab);
        Key(KeyCode.Return);
        Check(GUI.DisplayedDraft == "27", "Activate the focused step with Enter");
        VeinsRuntimeManager.Put(SordlandOpinion, -2.5);
        Poll();
        Check(GUI.Labels.Contains("Public opinion score  -2.5") && GUI.DisplayedDraft == "27",
            "Polling the Sordland score preserves the resource draft and its keyboard focus");
        Key(KeyCode.Tab);
        Key(KeyCode.Return);
        Check(GUI.Labels.Contains("22   →   27") && VeinsRuntimeManager.Writes.Count == 0, "Keyboard preview shows both values");
        VeinsRuntimeManager.Put(SordlandOpinion, 0);
        Poll();
        Check(GUI.Labels.Contains("Public opinion score  0") && GUI.Labels.Contains("22   →   27"),
            "Zero is visible and score changes leave a pending confirmation intact");
        Key(KeyCode.Tab);
        Key(KeyCode.Return);
        Check(VeinsRuntimeManager.Writes.SequenceEqual(new[] { Budget }) && LiveGame.Read().Find(Budget).Value == 27 &&
            GUI.Labels.Any(label => label.Contains("Verified in game")), "Confirmation writes once and rereads the value");
        VeinsRuntimeManager.Variables.Remove(SordlandOpinion);
        Poll();
        Check(!GUI.Labels.Any(label => label.Contains("opinion score")) && GUI.DisplayedDraft == "27",
            "A score that disappears leaves no stale label and keeps resources available");
    }

    private static void ChoiceHints(RegistryKey root)
    {
        using var key = root.OpenSubKey(@"Software\SuzerainSaveStudio", true);
        Check(!PanelPreferences.ReadChoiceHints() && key.GetValue("ChoiceHints") == null, "Hints start off");
        int writes = VeinsRuntimeManager.Writes.Count;
        var draft = GUI.DisplayedDraft;
        Click("Off");
        Check(PanelPreferences.ReadChoiceHints() && GUI.Buttons.ContainsKey("On") &&
            GUI.DisplayedDraft == draft && VeinsRuntimeManager.Writes.Count == writes, "Toggling hints preserves game and draft");
        Click("Close");
        Frame(EventType.Repaint);
        Check(ChoiceHover.LastEnabled, "Closing the panel enables the Ctrl preview shortcut");
        Panel.OnApplicationFocus(false);
        Check(!ChoiceHover.LastEnabled, "Focus loss resets previews even before the next repaint");
        Panel.OnApplicationFocus(true);
        Frame(EventType.KeyDown, KeyCode.F8, control: true);
        Frame(EventType.KeyUp, KeyCode.F8);
        Frame(EventType.Repaint);
        Check(!ChoiceHover.LastEnabled && GUI.Buttons.ContainsKey("On"),
            "Ctrl+F8 opens the panel and suppresses the shortcut despite the enabled preference");
        Frame(EventType.KeyDown, KeyCode.F8, control: true);
        Frame(EventType.KeyUp, KeyCode.F8);
        Frame(EventType.Repaint);
        Check(ChoiceHover.LastEnabled, "Closing the panel restores the enabled shortcut");
        key.SetValue("ChoiceHints", "1", RegistryValueKind.String);
        Panel.OnApplicationFocus(true);
        Frame(EventType.Repaint);
        Check(!ChoiceHover.LastEnabled, "An invalid external preference safely disables previews");
        Frame(EventType.KeyDown, KeyCode.F8, control: true);
        Frame(EventType.KeyUp, KeyCode.F8);
        Frame(EventType.Repaint);
        Check(!ChoiceHover.LastEnabled && GUI.Buttons.ContainsKey("Off"), "Opening the panel suppresses previews");
        key.DeleteValue("ChoiceHints");
    }

    private static void DraftTools()
    {
        int writes = VeinsRuntimeManager.Writes.Count;
        int measurements = GUIStyle.Measurements;
        Frame(EventType.Layout);
        Check(GUI.Fills.Count == 0 && GUI.Sheets.Count == 0 && GUIStyle.Measurements == measurements,
            "Layout skips textures and width measurement");
        Frame(EventType.Repaint);
        Check(GUIStyle.Measurements == measurements, "An unchanged repaint reuses fitted label widths");
        Check(!GUI.Buttons.ContainsKey("Reset draft"), "A clean field has no reset action");
        Key(KeyCode.UpArrow);
        Check(GUI.DisplayedDraft == "27", "Arrows do not edit an unfocused value");
        Click("+5");
        Check(GUI.Labels.Contains("Draft  +5"), "The panel shows a signed draft delta before preview");
        Key(KeyCode.Tab);
        Key(KeyCode.Tab);
        Key(KeyCode.Return);
        Check(GUI.DisplayedDraft == "27" && !GUI.Buttons.ContainsKey("Reset draft"),
            "Keyboard reset returns focus to the value and preserves its original amount");
        Key(KeyCode.DownArrow,shift:true);
        Check(GUI.DisplayedDraft == "22" && GUI.Labels.Contains("Draft  -5"), "Shift+Down steps by five");
        Key(KeyCode.UpArrow);
        Check(GUI.DisplayedDraft == "23" && GUI.Labels.Contains("Draft  -4"), "Up steps by one");
        Key(KeyCode.Return);
        Key(KeyCode.UpArrow);
        Check(GUI.Labels.Contains("27   →   23") && !GUI.Buttons.ContainsKey("Reset draft"),
            "Confirmation has no draft controls and ignores arrow edits");
        Key(KeyCode.Escape);
        Click("Reset draft");
        GUI.TypedText = "-";
        Frame(EventType.Repaint);
        Check(GUI.Labels.Contains("Enter a whole number."), "Partial input gives immediate feedback");
        Click("Reset draft");
        Check(GUI.DisplayedDraft == "27" && writes == VeinsRuntimeManager.Writes.Count,
            "Neither keyboard adjustment nor reset writes to the campaign");
    }

    private static void NumericTextFocus()
    {
        int writes = VeinsRuntimeManager.Writes.Count;
        Check(GUIUtility.keyboardControl == GUIUtility.TextId, "Reset focuses the numeric IMGUI control");
        Key(KeyCode.Tab);
        Check(GUIUtility.keyboardControl == 0, "Tab releases the native edit control");
        GUIUtility.TextId++;
        Key(KeyCode.Tab, shift: true);
        Check(GUIUtility.keyboardControl == GUIUtility.TextId, "Shift+Tab uses the current field ID");
        GUI.TypedText = "32";
        Frame(EventType.Repaint);
        Key(KeyCode.Return);
        Check(GUIUtility.keyboardControl == 0 && GUI.Labels.Contains("27   →   32"),
            "Preview releases native focus and displays the typed value");
        GUIUtility.TextId++;
        Key(KeyCode.Escape);
        Check(GUIUtility.keyboardControl == GUIUtility.TextId && GUI.DisplayedDraft == "32",
            "Escape focuses the restored text control and keeps the draft");
        GUIUtility.keyboardControl = 901;
        Click("Refresh");
        Check(GUIUtility.keyboardControl == 901, "Refresh does not release another panel's control");
        var rect = GUI.TextBounds;
        var center = new Vector2(rect.x + rect.width / 2, rect.y + rect.height / 2);
        Frame(EventType.MouseDown, position: center);
        Frame(EventType.MouseUp, position: center);
        Check(GUIUtility.keyboardControl == GUIUtility.TextId, "Clicking the field acquires native focus");
        Key(KeyCode.Escape);
        Check(GUIUtility.keyboardControl == 0, "Closing the panel does not leave its field focused");
        Frame(EventType.KeyDown, KeyCode.F8, control: true);
        Frame(EventType.KeyUp, KeyCode.F8);
        Frame(EventType.Repaint);
        Check(GUIUtility.keyboardControl == 0 && GUI.DisplayedDraft == "27" &&
              VeinsRuntimeManager.Writes.Count == writes, "Reopening the panel neither steals focus nor writes");
    }

    private static void StaleAndInvalidDrafts()
    {
        Click("+1");
        VeinsRuntimeManager.Put(Budget, 29);
        Poll();
        Check(GUI.DisplayedDraft == "29" && GUI.Labels.Any(text => text.Contains("Adjust again")),
            "A game change replaces a stale relative draft");

        Click("+5");
        Click("Preview change");
        VeinsRuntimeManager.Put(Budget, 31);
        Click("Confirm write to game");
        Check(GUI.DisplayedDraft == "31" && VeinsRuntimeManager.Writes.Count == 1, "Confirm rejects changes between polls");

        foreach (var (draft, step) in new[] { ("2147483647", "+1"), ("-2147483648", "-1"), ("-", "+5") })
        {
            GUI.TypedText = draft;
            Frame(EventType.Repaint);
            Click(step);
            Check(GUI.DisplayedDraft == draft && VeinsRuntimeManager.Writes.Count == 1, "Invalid step preserves the draft");
        }
        VeinsRuntimeManager.Put(SordlandOpinion, 1.5);
        Poll();
        Check(GUI.Labels.Contains("Public opinion score  1.5") && GUI.DisplayedDraft == "-",
            "Refreshing a score preserves a partly typed resource value");
        LoadCampaign("StoryPack_Rizia");
        VeinsRuntimeManager.Put(RiziaOpinion, 4.25);
        foreach (string resource in new[] { "Budget", "Authority", "Energy" })
        {
            VeinsRuntimeManager.Put("RiziaDLC.Resources_" + resource, 10);
            VeinsRuntimeManager.Put("RiziaDLC.Rizia_HUDStat_" + resource + "_Max", 15);
        }
        Poll();
        Click("+5");
        Click("+1");
        Check(GUI.DisplayedDraft == "15" && GUI.Labels.Any(text => text.Contains("outside")),
            "A step cannot exceed the Rizia resource cap");
        Click("Preview change");
        VeinsRuntimeManager.Put(RiziaCap, 12);
        Poll();
        Check(GUI.DisplayedDraft == "10" && !GUI.Buttons.ContainsKey("Confirm write to game") &&
            LiveGame.Read().Find(RiziaBudget).Value == 10, "A cap change invalidates the pending confirmation");
    }

    private static double Luminance(Color color)
    {
        static double Linear(byte channel)
        {
            double value = channel / 255.0;
            return value <= 0.04045 ? value / 12.92 : Math.Pow((value + 0.055) / 1.055, 2.4);
        }
        return 0.2126 * Linear(color.R) + 0.7152 * Linear(color.G) + 0.0722 * Linear(color.B);
    }

    private static void GroupedControlContrast()
    {
        foreach (var theme in PanelAppearance.Choices)
        {
            static Color Composite(Color face, Color under)
            {
                byte Channel(byte a, byte b) => (byte)Math.Round((a * face.A + b * (255 - face.A)) / 255.0);
                return new Color(Channel(face.R, under.R), Channel(face.G, under.G), Channel(face.B, under.B), 255);
            }
            void Contrast(Color foreground, Color background, double minimum, string element)
            {
                double first = Luminance(foreground), second = Luminance(background);
                double ratio = (Math.Max(first, second) + 0.05) / (Math.Min(first, second) + 0.05);
                Check(ratio >= minimum, $"{theme.English} {element}: contrast {ratio:F2}");
            }
            Contrast(theme.Muted, theme.Hover, 4.5, "resource label on the shared background");
            Contrast(theme.Text, theme.Hover, 4.5, "step and theme buttons");
            Contrast(theme.Muted, theme.Surface, 4.5, "selected resource label");
            Contrast(theme.Text, theme.Surface, 4.5, "selected resource value");
            Contrast(theme.Accent, theme.Surface, 3, "selected item indicator");
            Contrast(theme.OnAccent, theme.Accent, 4.5, "primary action");
            Contrast(theme.Accent, theme.Selection, 4.5, "draft change");
            foreach (var ink in new[] {theme.Gold,theme.Violet,theme.Teal})
            {
                Contrast(ink,theme.Surface,3,"resource focus");
                Contrast(ink,theme.Border,3,"range fill against its track");
            }
            foreach (var scene in new[] { new Color(0, 0, 0, 255), Color.white })
            {
                var face = Composite(theme.GlassFace, scene);
                theme.DrawGlass(new Rect(0, 0, 320, 240), 16, 1, true);
                var reflection = GUI.Sheets.Last().Pixels.Select(p => (Color)p).ToArray();
                var brightest = reflection.OrderByDescending(p => Luminance(Composite(p, face))).First();
                var darkest = reflection.OrderBy(p => Luminance(Composite(p, face))).First();
                Contrast(theme.Muted, face, 4.5, "panel metadata over a light or dark game scene");
                Contrast(theme.Text, face, 4.5, "choice summary over the scene");
                Contrast(theme.Accent, face, 4.5, "choice heading over the scene");
                Contrast(theme.Muted, Composite(theme.RailFace, face), 4.5, "resource labels on the glass rail");
                foreach (var reflectionPixel in new[] {brightest, darkest})
                {
                    var litFace = Composite(reflectionPixel, face);
                    Contrast(theme.Muted, litFace, 4.5, "metadata at the light and dark ends of the reflection");
                    Contrast(theme.Accent, litFace, 4.5, "choice heading over the reflection");
                    var litRail = Composite(reflectionPixel, Composite(theme.RailFace, litFace));
                    Contrast(theme.Muted, litRail, 4.5, "resource label over layered reflections");
                }
            }
            if (theme == PanelAppearance.Choices[PanelAppearance.Fjord])
            {
                Contrast(theme.Muted, theme.Background, 4.5, "resource labels directly on the panel");
                Contrast(theme.Accent, theme.Background, 3, "selected resource underline");
            }
        }
    }

    private static void Layouts(bool chinese)
    {
        var labels = new[] { "-5", "-1", "+1", "+5", chinese ? "预览修改" : "Preview change" };
        foreach (var (width, height) in new[] { (1920, 1080), (334, 415), (320, 240) })
        {
            Screen.width = width;
            Screen.height = height;
            foreach (var theme in PanelAppearance.Choices)
            {
                Click(chinese ? theme.Chinese : theme.English);
                Check(GUI.Fills[0] == (PanelPreferences.ReadGlassEffects() ? theme.GlassFace : theme.Background),
                    "Selected palette is used by the live panel");
                if (PanelPreferences.ReadGlassEffects())
                {
                    var sheen = GUI.Sheets.Distinct().Single();
                    Check(sheen.Pixels.Length == sheen.Width * sheen.Height &&
                        sheen.Pixels[0].A < sheen.Pixels[(sheen.Height - 1) * sheen.Width].A,
                        "The glass surfaces share a single textured reflection with a brighter top edge");
                }
                else Check(GUI.Sheets.Count == 0, "Opaque mode does not submit a reflection texture");
                var heading = GUI.LabelTypes[chinese ? "实时编辑" : "Live editor"];
                var name = GUI.LabelTypes[chinese ? "王国预算" : "Royal budget"];
                var value = GUI.LabelTypes["10"];
                var primary = GUI.ButtonTypes[chinese ? "预览修改" : "Preview change"];
                string opinionLabel = chinese ? "民意分值  4.25" : "Public opinion score  4.25";
                var opinion = GUI.LabelTypes[opinionLabel];
                var refresh = GUI.Buttons[chinese ? "刷新" : "Refresh"];
                var opinionStyle = new GUIStyle { fontSize = opinion.Size };
                Check(refresh.y + refresh.height <= opinion.Bounds.y &&
                    opinion.Bounds.y + opinion.Bounds.height <= name.Bounds.y &&
                    opinionStyle.CalcSize(new GUIContent(opinionLabel)).x <= opinion.Bounds.width,
                    $"Opinion fits between campaign controls and resource cards in {theme.English} at {width}×{height}");
                Check(GUI.LabelTypes.Values.All(label => label.Font == null) &&
                    GUI.ButtonTypes.Values.All(button => button.Font == null),
                    "Every painted label and action inherits the player's registered GUI font");
                Check(heading.Weight == FontStyle.Bold && primary.Weight == FontStyle.Bold &&
                    heading.Size > name.Size, "Heading and primary action have emphasis in both languages");
                Check(value.Weight == FontStyle.Normal && value.Size > name.Size,
                    "Resource figures stay prominent and use regular digits in every palette");
                var group = GUI.Group;
                float scale = GUI.GroupScale;
                Check(group.x >= 0 && group.y >= 0 && (group.x + group.width) * scale <= width + .01f &&
                    (group.y + group.height) * scale <= height + .01f, "Panel fits the screen");
                float previousRight = 0;
                foreach (string label in labels)
                {
                    var rect = GUI.Buttons[label];
                    Check(rect.x >= previousRight && rect.width >= 28 && rect.x + rect.width <= group.width &&
                        rect.y >= 0 && rect.height >= 28 && rect.y + rect.height <= group.height,
                        $"Control {label} fits {theme.English} at {width}×{height}");
                    previousRight = rect.x + rect.width;
                }
            }
        }
    }

    private static void CompactType()
    {
        LoadCampaign("StoryPack_Main");
        VeinsRuntimeManager.Put(Budget, int.MinValue);
        VeinsRuntimeManager.Put(SordlandOpinion, -double.MaxValue);
        Poll();
        Click("English");
        Screen.width = 334;
        Screen.height = 415;
        Frame(EventType.Repaint);
        void Fits(string text)
        {
            var draw = GUI.LabelTypes[text];
            var style = new GUIStyle { font = draw.Font, fontSize = draw.Size };
            Check(style.CalcSize(new GUIContent(text)).x <= draw.Bounds.width,
                "Compact label fits: " + text);
        }
        Fits("Government budget");
        Fits("-2147483648");
        Fits("Public opinion score  -1.79769313486E+308");
        GUI.TypedText = "2147483647";
        Frame(EventType.Repaint);
        Fits("Draft  +4294967295");
        Click("Preview change");
        Fits("-2147483648   →   2147483647");
    }

    private static void MenuLabels()
    {
        Managers.Instance = null;
        PersistenceManager.Instance = null;
        Poll();
        foreach (bool zh in new[] { false, true, false })
        {
            if (!GUI.Buttons.ContainsKey(zh ? "English" : "简体中文"))
                Click(zh ? "简体中文" : "English");
            var title = zh ? "实时编辑" : "Live editor";
            var hint = zh ? "Ctrl+F8  显示或隐藏面板" : "Ctrl+F8  Show or hide panel";
            var state = zh ? "当前没有可编辑的战役" : "No editable campaign";
            var header = GUI.LabelTypes[title];
            var footer = GUI.LabelTypes[hint];
            Check(GUI.Labels.Count(s => s==title)==1 && GUI.Labels.Count(s => s==hint)==1 &&
                GUI.Labels.Contains(state) && header.Bounds.y < 20 && footer.Bounds.y > 350 &&
                header.Size > footer.Size, "The title, empty state and footer survive a complete menu repaint");
            Check(!GUI.Labels.Any(label => label.Contains(zh ? "民意分值" : "opinion score")),
                "Returning to the game menu clears the previous campaign's score");
        }
    }

    private static void NeutralLensPanel()
    {
        LoadCampaign(LiveGame.NeutralLens);
        foreach (var (key, value, cap) in new[] { (LiveGame.TvBudget, 4, 15), (LiveGame.Wealth, 2, 12), (LiveGame.Stress, 11, 36) })
        {
            VeinsRuntimeManager.Put(key, value);
            VeinsRuntimeManager.Put(key + "_Min", 0);
            VeinsRuntimeManager.Put(key + "_Max", cap);
        }
        Poll();
        if (!GUI.Buttons.ContainsKey("简体中文")) Click("English");
        Check(GUI.Labels.Any(s => s.StartsWith("The Neutral Lens")) && GUI.Labels.Contains("TV budget") &&
            GUI.Labels.Contains("Stress") && GUI.Labels.Contains("Range 0 – 15") &&
            !GUI.Labels.Any(s => s.Contains("Public opinion")), "The DLC panel shows its own campaign, fields and bounds");
        Screen.width = 1920;
        Screen.height = 1080;
        Frame(EventType.Repaint);
        Check(GUI.Labels.Contains("/ 15") && GUI.Labels.Contains("/ 12") && GUI.Labels.Contains("/ 36"),
            "A wide panel identifies the cap on all three resource cards");
        GUI.TypedText = "16";
        Frame(EventType.Repaint);
        Check(GUI.Labels.Contains("Outside the allowed range."), "An excessive draft is flagged before preview");
        Click("Reset draft");
        GUI.TypedText = "7";
        Frame(EventType.Repaint);
        Click("Preview change");
        VeinsRuntimeManager.Put(LiveGame.TvBudget + "_Max", 14);
        Poll();
        Check(!GUI.Buttons.ContainsKey("Confirm write to game") && GUI.DisplayedDraft == "4" &&
            GUI.Labels.Contains("Range 0 – 14") && GUI.Labels.Contains("/ 14") && !GUI.Labels.Contains("/ 15"),
            "A changed cap dismisses a typed preview and refreshes every limit label");
        Click("+1");
        Click("Preview change");
        Click("Confirm write to game");
        Check(VeinsRuntimeManager.Writes.Last() == LiveGame.TvBudget && LiveGame.Read().Find(LiveGame.TvBudget).Value == 5,
            "The DLC panel commits the previewed budget to the selected slot");
    }

    private static void NeutralLensRatings()
    {
        const string rating = "MediaStory.TV_Rating", target = "MediaStory.TV_Rating_DangerThreshold";
        int writes = VeinsRuntimeManager.Writes.Count;
        VeinsRuntimeManager.Put("MediaStory.TV_Rating_Indicator", 3);
        VeinsRuntimeManager.Put(rating, 0);
        VeinsRuntimeManager.Put(target, 14);
        Poll();
        void Fits(string text, bool zh)
        {
            var line = GUI.LabelTypes[text];
            var refresh = GUI.Buttons[zh ? "刷新" : "Refresh"];
            var first = GUI.LabelTypes[zh ? "电视台预算" : "TV budget"];
            var style = new GUIStyle { fontSize = line.Size };
            Check(line.Size >= 11 && style.CalcSize(new GUIContent(text)).x <= line.Bounds.width &&
                  refresh.y + refresh.height <= line.Bounds.y && line.Bounds.y + line.Bounds.height <= first.Bounds.y &&
                  line.Bounds.x + line.Bounds.width <= GUI.Group.width,
                  $"Audience line fits at {Screen.width}×{Screen.height}: {text}");
        }
        foreach (var (width, height) in new[] { (1920, 1080), (320, 240), (320, 480) })
        {
            Screen.width = width;
            Screen.height = height;
            Frame(EventType.Repaint);
            Fits("TV rating  0  ·  Minimum target  14", false);
            Click("简体中文");
            Fits("收视分值  0  ·  最低收视目标  14", true);
            Click("English");
        }
        VeinsRuntimeManager.Put(rating, int.MinValue);
        VeinsRuntimeManager.Put(target, int.MaxValue);
        Poll();
        Fits("Rating -2147483648 · Min 2147483647", false);
        Click("简体中文");
        Fits("收视 -2147483648 · 目标 2147483647", true);
        Click("English");
        Click("+1");
        VeinsRuntimeManager.Variables.Remove(rating);
        VeinsRuntimeManager.Put(target, 11);
        Poll();
        Fits("Minimum TV rating  11", false);
        Check(GUI.DisplayedDraft == "6", "A missing rating leaves the draft intact");
        Click("Preview change");
        VeinsRuntimeManager.Put(rating, -2);
        VeinsRuntimeManager.Variables.Remove(target);
        Poll();
        Fits("TV rating  -2", false);
        Check(GUI.Labels.Contains("5   →   6"), "Audience changes preserve the pending confirmation");
        VeinsRuntimeManager.Variables.Remove(rating);
        Poll();
        Check(!GUI.Labels.Any(label => label.Contains("rating") || label.Contains("target")) &&
              GUI.Labels.Contains("5   →   6"), "Both missing values hide the line without using the HUD band");
        VeinsRuntimeManager.Put(rating, 19);
        VeinsRuntimeManager.Put(target, 14);
        LoadCampaign("StoryPack_Rizia");
        VeinsRuntimeManager.Put(RiziaOpinion, 1.25);
        Poll();
        Check(GUI.Labels.Contains("Public opinion score  1.25") &&
              !GUI.Labels.Any(label => label.Contains("rating") || label.Contains("target")) &&
              !GUI.Buttons.ContainsKey("Confirm write to game") && VeinsRuntimeManager.Writes.Count == writes,
              "Switching campaign restores opinion and clears the DLC preview without writing");
    }

    private static void ResourceFractions()
    {
        Check(LiveAdjustment.TryFraction(new LiveField("x",0,int.MinValue,int.MaxValue),out float half)
            && Math.Abs(half-.5f) < 1e-6f, "A full signed range cannot overflow");
        Check(LiveAdjustment.TryFraction(new LiveField("x",2,-2,14),out float quarter)
            && quarter == .25f, "Resource fill is relative to both campaign bounds");
        foreach (var field in new[] { new LiveField("x",1,0,null), new LiveField("x",2,2,2),
            new LiveField("x",-1,0,5), new LiveField("x",6,0,5) })
            Check(!LiveAdjustment.TryFraction(field,out _), "No invented progress outside a meaningful range");
    }

    [DllImport("advapi32.dll")]
    private static extern int RegOverridePredefKey(IntPtr predefined, IntPtr replacement);

    private static void Main()
    {
        // Theme clicks exercise real persistence in a private registry key for this process.
        string name = @"Software\SuzerainSaveStudioPanelTest-" + Guid.NewGuid().ToString("N");
        using var user = RegistryKey.OpenBaseKey(RegistryHive.CurrentUser, RegistryView.Registry64);
        var currentUser = new IntPtr(unchecked((int)0x80000001));
        using var temporary = user.CreateSubKey(name);
        try
        {
            if (RegOverridePredefKey(currentUser, temporary.Handle.DangerousGetHandle()) != 0)
                throw new InvalidOperationException("Unable to isolate the theme preference.");
            try
            {
                ThemePreferences(temporary);
                ResourceFractions();
                DraftAndKeyboard();
                ChoiceHints(temporary);
                DraftTools();
                NumericTextFocus();
                StaleAndInvalidDrafts();
                GroupedControlContrast();
                Layouts(false);
                Click("简体中文");
                Layouts(true);
                CompactType();
                NeutralLensPanel();
                NeutralLensRatings();
                MenuLabels();
            }
            finally
            {
                if (RegOverridePredefKey(currentUser, IntPtr.Zero) != 0)
                    throw new InvalidOperationException("Unable to release the registry redirection.");
            }
        }
        finally
        {
            temporary.Close();
            user.DeleteSubKeyTree(name);
        }
        Console.WriteLine($"{checks} live panel checks passed (simulated Unity GUI and campaigns).");
    }
}
