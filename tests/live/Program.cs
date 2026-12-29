using System;
using System.Linq;
using MoonSharp.Interpreter;
using SuzerainSaveStudio.Live;
using UnityEngine.SceneManagement;

internal static class Program
{
    private const string Sordland = "StoryPack_Main", Rizia = "StoryPack_Rizia";
    private const string Budget = "BaseGame.GovernmentBudget", Wealth = "BaseGame.PersonalWealth";
    private const string Stock = "RiziaDLC.Resources_Budget", Cap = "RiziaDLC.Rizia_HUDStat_Budget_Max";
    private static int checks;
    private static GameFlowManager Flow => Managers.Instance.GameFlowManager;
    private static SaveFile File => PersistenceManager.Instance.activeSaveFile;

    private static void Game(string story)
    {
        Managers.Instance = new Managers { GameFlowManager = new GameFlowManager() };
        Panels.Instance = null;
        PersistenceManager.Instance = new PersistenceManager
        {
            Story = story, activeSaveFile = new SaveFile { saveData = new SaveData { currentStoryPack = story } }
        };
        SceneManager.Handle = 1;
        SceneManager.Loaded = true;
        VeinsRuntimeManager.ThrowOnRead = false;
        VeinsRuntimeManager.UnreadableKey = null;
        VeinsRuntimeManager.OnSet = null;
        VeinsRuntimeManager.Writes.Clear();
        VeinsRuntimeManager.Variables.Clear();
        VeinsRuntimeManager.Put(Budget, -3);
        VeinsRuntimeManager.Put(Wealth, 5);
        foreach (string name in new[] { "Budget", "Authority", "Energy" })
        {
            VeinsRuntimeManager.Put("RiziaDLC.Resources_" + name, 10);
            VeinsRuntimeManager.Put("RiziaDLC.Rizia_HUDStat_" + name + "_Max", 50);
        }
    }

    private static void Check(bool value, string description)
    {
        if (!value) throw new Exception(description);
        ++checks;
    }

    private static void Reject(Snapshot previous, string key, int value, string description)
    {
        int writes = VeinsRuntimeManager.Writes.Count;
        Check(!LiveGame.TrySet(previous, key, value, out _) &&
              writes == VeinsRuntimeManager.Writes.Count, description);
    }

    private static void VerifyContextChange(Action change, string description)
    {
        Game(Sordland);
        var previous = LiveGame.Read();
        change();
        Reject(previous, Budget, 8, description);
    }

    private static void ActivityAndIdentity()
    {
        Game(Sordland);
        Check(LiveGame.Read().Fields.Count == 2, "Sordland allowlist");
        Game(Rizia);
        Check(LiveGame.Read().Fields.Count == 3 && LiveGame.Read().Fields.All(f => f.Cap == 50), "Rizia allowlist and caps");
        VerifyContextChange(() => Managers.Instance = null, "Main menu");
        VerifyContextChange(() => Flow.Turn.Steps[Flow.CurrentStepNo - 1] = null, "Inactive step");
        VerifyContextChange(() => Flow.isActiveAndEnabled = false, "Disabled game flow");
        VerifyContextChange(() => SceneManager.Handle = 0, "Invalid scene");
        VerifyContextChange(() => SceneManager.Loaded = false, "Scene not loaded");
        VerifyContextChange(() => PersistenceManager.Instance.Story = "Unknown", "Unsupported campaign");
        VerifyContextChange(() => File.saveData = null, "Save not loaded");
        VerifyContextChange(() => File.saveData.currentStoryPack = Rizia, "Mismatched loaded save");
        VerifyContextChange(() => Flow.CurrentTurnNo++, "Turn advanced");
        VerifyContextChange(() => Flow.CurrentStepNo++, "Step advanced");
        VerifyContextChange(() => Flow.Id++, "Flow instance changed");
        VerifyContextChange(() => SceneManager.Handle++, "Scene changed");
        VerifyContextChange(() => Flow.Turn.Steps[Flow.CurrentStepNo - 1] = new StepEntry(), "Same step index reloaded");
        VerifyContextChange(() => File.saveData = new SaveData { currentStoryPack = Sordland }, "Different save, same turn, step and values");
        VerifyContextChange(() => VeinsRuntimeManager.ThrowOnRead = true, "Read error");
        Game(Sordland);
        Reject(LiveGame.Read(), Stock, 1, "Foreign campaign key");
        Reject(LiveGame.Read(), "BaseGame.Arbitrary", 1, "Unlisted field");
    }

    private static void PublicOpinion()
    {
        const string mainOpinion = "BaseGame.Public_Opinion", riziaOpinion = "RiziaDLC.Country_PublicOpinion";
        foreach (var story in new[] { Sordland, Rizia })
        {
            Game(story);
            string key = story == Sordland ? mainOpinion : riziaOpinion;
            string foreign = story == Sordland ? riziaOpinion : mainOpinion;
            VeinsRuntimeManager.Put(foreign, 91);
            Check(LiveGame.Read().PublicOpinion == null, "A foreign opinion variable cannot substitute for a missing campaign value");
            foreach (double value in new[] { -3.5, 0, 1.125, 12345678901.25 })
            {
                VeinsRuntimeManager.Put(key, value);
                var view = LiveGame.Read();
                Check(view.PublicOpinion == value && view.Find(key) == null, "The current campaign exposes the unscaled opinion only for reading");
                Reject(view, key, 4, "An observed opinion cannot be written");
            }
            foreach (double invalid in new[] { double.NaN, double.NegativeInfinity, double.PositiveInfinity })
            {
                VeinsRuntimeManager.Put(key, invalid);
                Check(LiveGame.Read().PublicOpinion == null, "Nonfinite opinion is unavailable");
            }
            VeinsRuntimeManager.Variables[key] = new DynValue { Type = DataType.String };
            Check(LiveGame.Read().PublicOpinion == null, "Nonnumeric opinion is unavailable");
            VeinsRuntimeManager.Put(key, 7);
            VeinsRuntimeManager.UnreadableKey = key;
            var resource = story == Sordland ? Budget : Stock;
            var snapshot = LiveGame.Read();
            Check(snapshot.PublicOpinion == null && snapshot.Status == "" &&
                  LiveGame.TrySet(snapshot, resource, 4, out _) && VeinsRuntimeManager.Writes.SequenceEqual(new[] { resource }),
                  "A failed opinion lookup preserves normal resource reading and writing");
            VeinsRuntimeManager.UnreadableKey = null;
            File.saveData.currentStoryPack = story == Sordland ? Rizia : Sordland;
            Check(LiveGame.Read().PublicOpinion == null, "A save from a different campaign cannot expose stale opinion");
            File.saveData = null;
            Check(LiveGame.Read().PublicOpinion == null, "Opinion is absent until an active save is loaded");
        }
        Game(Sordland);
        VeinsRuntimeManager.Put(mainOpinion, 7);
        Flow.Turn.Steps[Flow.CurrentStepNo - 1] = null;
        Check(LiveGame.Read().PublicOpinion == null, "The menu or an inactive step cannot expose a previous campaign's opinion");
    }

    private static void Values()
    {
        Game(Sordland);
        var view = LiveGame.Read();
        Check(LiveGame.TrySet(view, Budget, -40, out _) && LiveGame.Read().Find(Budget).Value == -40, "Signed Sordland budget");
        Reject(view, Budget, 1, "External change or stale view");
        Reject(LiveGame.Read(), Wealth, -1, "Negative personal wealth");
        int writes = VeinsRuntimeManager.Writes.Count;
        Check(LiveGame.TrySet(LiveGame.Read(), Wealth, 5, out _) && VeinsRuntimeManager.Writes.Count == writes, "No-op");
        Game(Rizia);
        view = LiveGame.Read();
        Reject(view, Stock, 51, "Above cap");
        Reject(view, Stock, -1, "Negative stock");
        Check(LiveGame.TrySet(view, Stock, 50, out _) && VeinsRuntimeManager.Writes.SequenceEqual(new[]{Stock}), "Exact cap, one targeted write");
        view = LiveGame.Read();
        VeinsRuntimeManager.Put(Cap, 100);
        Reject(view, Stock, 15, "Changed cap");
        VeinsRuntimeManager.Variables.Remove(Cap);
        Check(LiveGame.Read().Find(Stock) == null, "Missing cap disables only its field");
        Reject(view, Stock, 1, "Missing cap cannot be recreated");
        Game(Sordland);
        foreach (double invalid in new[] { 0.25, double.NaN, double.PositiveInfinity,
                   double.NegativeInfinity, int.MinValue - 1d, int.MaxValue + 1d })
        {
            VeinsRuntimeManager.Put(Budget, invalid);
            Check(LiveGame.Read().Find(Budget) == null, "Reject invalid or fractional live number");
        }
        VeinsRuntimeManager.Variables[Budget] = new DynValue { Type = DataType.String };
        Check(LiveGame.Read().Find(Budget) == null, "Ignore nonnumeric live type");
        VeinsRuntimeManager.Variables.Remove(Budget);
        Reject(LiveGame.Read(), Budget, 50, "Do not create a missing variable");
        Game(Sordland);
        foreach (int exact in new[] { int.MinValue, int.MaxValue, 16_777_217, -16_777_217 })
        {
            Check(LiveGame.TrySet(LiveGame.Read(), Budget, exact, out _) && LiveGame.Read().Find(Budget).Value == exact,
                "Exact Int32 round trip without an intermediate float");
        }
    }

    private static void NeutralLensResources()
    {
        Game(LiveGame.NeutralLens);
        var resources = new[] { (LiveGame.TvBudget, 4, 15), (LiveGame.Wealth, 2, 12), (LiveGame.Stress, 11, 36) };
        VeinsRuntimeManager.Put("RiziaDLC.Country_PublicOpinion", 90);
        foreach (var (key, value, cap) in resources)
        {
            VeinsRuntimeManager.Put(key, value);
            VeinsRuntimeManager.Put(key + "_Min", 0);
            VeinsRuntimeManager.Put(key + "_Max", cap);
        }
        var view = LiveGame.Read();
        Check(view.CanEdit && view.Fields.Count == 3 && view.PublicOpinion == null, "The Neutral Lens uses its own three bounded fields");
        Reject(view, Budget, 1, "Mixed campaign data cannot expose the government budget");
        Reject(view, Stock, 1, "Mixed campaign data cannot expose royal resources");
        foreach (var (key, _, cap) in resources)
        {
            view = LiveGame.Read();
            Reject(view, key, cap + 1, "Reject a DLC value above the saved maximum");
            Reject(view, key, -1, "Reject a DLC value below the saved minimum");
            Check(LiveGame.TrySet(view, key, cap, out _) && LiveGame.Read().Find(key).Value == cap, "Write and reread the exact DLC slot");
        }
        int redraws = 0;
        Panels.Instance = new Panels { BottomLeftPanel = new BottomLeftPanel {
            portraitStat = new TemplateHUDPortraitStat {
                currentHUDPortraitStatData = new HUDPortraitStatData {
                    HUDPortraitStatProperties = new HUDStatProperties { StatVariable = LiveGame.Stress } },
                OnSetup = () => redraws++
            }
        } };
        Check(LiveGame.TrySet(LiveGame.Read(), LiveGame.Stress, 11, out _) && redraws == 1, "Stress refreshes its portrait HUD");
        view = LiveGame.Read();
        VeinsRuntimeManager.Put(LiveGame.Stress + "_Min", 3);
        Reject(view, LiveGame.Stress, 4, "A changed minimum invalidates a prepared edit");
        Reject(LiveGame.Read(), LiveGame.Stress, 2, "Read the active minimum from the campaign");
        VeinsRuntimeManager.Variables.Remove(LiveGame.Stress + "_Min");
        Check(LiveGame.Read().Fields.Count == 2 && LiveGame.Read().Find(LiveGame.Stress) == null, "Missing bounds disable only the affected slot");
        File.saveData.currentStoryPack = Sordland;
        Check(!LiveGame.Read().CanEdit, "DLC flow and loaded save must agree");
    }

    private static void NeutralLensRatings()
    {
        const string rating = "MediaStory.TV_Rating", target = "MediaStory.TV_Rating_DangerThreshold";
        const string band = "MediaStory.TV_Rating_Indicator";
        Game(LiveGame.NeutralLens);
        VeinsRuntimeManager.Put(LiveGame.TvBudget, 4);
        VeinsRuntimeManager.Put(LiveGame.TvBudget + "_Min", 0);
        VeinsRuntimeManager.Put(LiveGame.TvBudget + "_Max", 15);
        VeinsRuntimeManager.Put(band, 3);
        VeinsRuntimeManager.Put("BaseGame.Public_Opinion", 17);
        void Read(int? expectedRating, int? expectedTarget, string reason)
        {
            var current = LiveGame.Read();
            Check(current.TvRating == expectedRating && current.MinimumAudienceTarget == expectedTarget &&
                  current.PublicOpinion == null, reason);
        }
        Read(null, null, "A HUD band and foreign opinion are not audience scores");
        VeinsRuntimeManager.Put(rating, 0);
        Read(0, null, "Zero is a valid rating and there is no assumed target");
        VeinsRuntimeManager.Put(target, 14);
        var view = LiveGame.Read();
        Read(0, 14, "Build 220 exposes two independent audience values");
        Check(view.CanEdit && view.Fields.Count == 1 && view.Find(LiveGame.TvBudget) != null,
            "Only available resources participate in editing");
        foreach (var key in new[] { rating, target, band })
            Reject(view, key, 8, "Audience metadata is read-only");
        foreach (var key in new[] { rating, target })
        {
            void Missing() => Read(key == rating ? null : 0, key == target ? null : 14,
                "An invalid or unavailable indicator does not affect its sibling");
            VeinsRuntimeManager.UnreadableKey = key;
            Missing();
            VeinsRuntimeManager.UnreadableKey = null;
            VeinsRuntimeManager.Variables.Remove(key);
            Missing();
            VeinsRuntimeManager.Variables[key] = new DynValue { Type = DataType.String };
            Missing();
            foreach (double invalid in new[] { double.NaN, double.PositiveInfinity, double.NegativeInfinity,
                         1.25, int.MaxValue + 1d, int.MinValue - 1d })
            {
                VeinsRuntimeManager.Put(key, invalid);
                Missing();
            }
            VeinsRuntimeManager.Put(key, key == rating ? 0 : 14);
        }
        VeinsRuntimeManager.Put(rating, int.MinValue);
        VeinsRuntimeManager.Put(target, int.MaxValue);
        Read(int.MinValue, int.MaxValue, "The full integer range is preserved");
        Check(VeinsRuntimeManager.Writes.Count == 0 && LiveGame.TrySet(view, LiveGame.TvBudget, 5, out _) &&
              VeinsRuntimeManager.Writes.SequenceEqual(new[] { LiveGame.TvBudget }),
              "Changing audience indicators neither writes nor invalidates a budget preview");
        File.saveData.currentStoryPack = Sordland;
        Read(null, null, "A mismatched loaded save hides both audience values");
        File.saveData = null;
        Read(null, null, "An unloaded save hides both audience values");
        foreach (var story in new[] { Sordland, Rizia })
        {
            Game(story);
            VeinsRuntimeManager.Put(rating, 42);
            VeinsRuntimeManager.Put(target, 10);
            Read(null, null, "Foreign audience values stay hidden in " + story);
        }
    }

    private static void DraftSteps()
    {
        Game(Sordland);
        var field = LiveGame.Read().Find(Budget);
        int draft = field.Value;
        foreach (int delta in new[] { -5, -1, 1, 5 })
        {
            int expected = draft + delta;
            Check(LiveAdjustment.TryStep(field, draft, delta, out draft) && draft == expected, "Steps accumulate in the draft");
        }
        Check(VeinsRuntimeManager.Writes.Count == 0 && LiveGame.Read().Find(Budget).Value == -3, "Adjusting a draft never writes to the campaign");
        Check(!LiveAdjustment.TryStep(field, int.MaxValue, 1, out draft) && draft == int.MaxValue, "Increment cannot overflow");
        Check(!LiveAdjustment.TryStep(field, int.MinValue, -1, out draft) && draft == int.MinValue, "Decrement cannot underflow");
        Check(!LiveAdjustment.TryStep(LiveGame.Read().Find(Wealth), 0, -1, out draft) && draft == 0, "Wealth cannot step below zero");
        Game(Rizia);
        var before = LiveGame.Read();
        field = before.Find(Stock);
        Check(LiveAdjustment.TryStep(field, 45, 5, out draft) && draft == field.Cap, "Can step to the cap");
        Check(!LiveAdjustment.TryStep(field, 48, 5, out draft) && draft == 48, "A step above the cap preserves the draft");
        Check(LiveAdjustment.TryStep(field, field.Value, 1, out draft), "Previewable Rizia draft");
        VeinsRuntimeManager.Put(Stock, field.Value + 2);
        Reject(before, Stock, draft, "A confirmed adjustment cannot overwrite an intervening resource change");
    }

    private static void Readback()
    {
        Game(Sordland);
        VeinsRuntimeManager.OnSet = (key, value) => VeinsRuntimeManager.Put(key, (float)value);
        Check(!LiveGame.TrySet(LiveGame.Read(), Budget, 16_777_217, out var text) &&
              text.Contains("unconfirmed") && LiveGame.Read().Find(Budget).Value == 16_777_216, "Rounded engine write reported unconfirmed");
        VeinsRuntimeManager.OnSet = (_, _) => throw new InvalidOperationException();
        Check(!LiveGame.TrySet(LiveGame.Read(), Budget, 9, out text) && text.Contains("unconfirmed"), "Set error");
        VeinsRuntimeManager.OnSet = (key, value) => { VeinsRuntimeManager.Put(key, value); SceneManager.Handle++; };
        Check(!LiveGame.TrySet(LiveGame.Read(), Budget, 10, out text) && text.Contains("unconfirmed"), "Reload during write");
    }

    private static TemplateHUDStat Slot(string key, Action redraw) => new()
    {
        currentHUDStatData = new HUDStatData { HUDStatProperties = new HUDStatProperties { StatVariable = key } },
        OnSetup = redraw
    };

    private static void Hud()
    {
        foreach (var story in new[] { Sordland, Rizia })
        {
            Game(story);
            var hud = new HUDPanel();
            Panels.Instance = new Panels { HUDPanel = hud };
            var repainted = new System.Collections.Generic.List<string>();
            hud.instantiatedHUDStats.Add(null);
            hud.instantiatedHUDStats.Add(new TemplateHUDStat());
            foreach (var field in LiveGame.Read().Fields)
                hud.instantiatedHUDStats.Add(Slot(field.Key, () => repainted.Add(field.Key)));
            foreach (var field in LiveGame.Read().Fields)
            {
                repainted.Clear();
                var before = LiveGame.Read();
                Check(LiveGame.TrySet(before, field.Key, field.Value + 1, out _) &&
                      repainted.SequenceEqual(new[] { field.Key }), "Refresh only the matching HUD slot");
                repainted.Clear();
                Reject(before, field.Key, field.Value, "Reject stale write with a live HUD");
                Check(!repainted.Any(), "Rejected write does not touch any HUD slot");
            }
        }
        Game(Sordland);
        var budgetSlot = Slot(Budget, () => throw new InvalidOperationException());
        Panels.Instance = new Panels { HUDPanel = new HUDPanel() };
        Panels.Instance.HUDPanel.instantiatedHUDStats.Add(budgetSlot);
        Check(LiveGame.TrySet(LiveGame.Read(), Budget, 11, out var message) &&
              LiveGame.Read().Find(Budget).Value == 11 && VeinsRuntimeManager.Writes.SequenceEqual(new[] { Budget }) &&
              message.Contains("HUD refresh pending"), "A failed HUD refresh never retries or rejects the verified write");
        VeinsRuntimeManager.OnSet = (_, _) => {};
        int redraws = 0;
        budgetSlot.OnSetup = () => redraws++;
        Check(!LiveGame.TrySet(LiveGame.Read(), Budget, 12, out _) && redraws == 0,
              "An unconfirmed write never repaints the HUD");
    }

    private static void Main()
    {
        ActivityAndIdentity();
        NeutralLensResources();
        NeutralLensRatings();
        PublicOpinion();
        Values();
        DraftSteps();
        Readback();
        Hud();
        ChoicePathChecks.Run();
        Console.WriteLine($"{checks} live state checks passed (in-memory game API doubles).");
    }
}
