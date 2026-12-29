using System;
using System.Collections.Generic;
using MoonSharp.Interpreter;
using UnityEngine.SceneManagement;

namespace SuzerainSaveStudio.Live;

public sealed class LiveField
{
    public string Key { get; }
    public int Value { get; }
    public int Minimum { get; }
    public int? Cap { get; }

    internal LiveField(string key, int value, int minimum, int? cap)
    {
        Key = key;
        Value = value;
        Minimum = minimum;
        Cap = cap;
    }
}

public sealed class Snapshot
{
    public string Story { get; }
    public int Turn { get; }
    public int Step { get; }
    public double? PublicOpinion { get; }
    public int? TvRating { get; }
    public int? MinimumAudienceTarget { get; }
    public bool CanEdit => LoadedData != null && Fields.Count > 0;
    public string Status { get; }
    public IReadOnlyList<LiveField> Fields { get; }

    internal SaveData LoadedData { get; }
    internal StepEntry LoadedStep { get; }
    internal int SceneHandle { get; }
    internal int FlowId { get; }

    internal Snapshot(string status, string story = "", int turn = 0, int step = 0,
        List<LiveField> fields = null, SaveData data = null, StepEntry loadedStep = null,
        int sceneHandle = 0, int flowId = 0, double? publicOpinion = null,
        int? tvRating = null, int? minimumAudienceTarget = null)
    {
        Story = story;
        Turn = turn;
        Step = step;
        PublicOpinion = publicOpinion;
        TvRating = tvRating;
        MinimumAudienceTarget = minimumAudienceTarget;
        Fields = fields == null
            ? (IReadOnlyList<LiveField>)Array.Empty<LiveField>()
            : fields.AsReadOnly();
        Status = status;
        LoadedData = data;
        LoadedStep = loadedStep;
        SceneHandle = sceneHandle;
        FlowId = flowId;
    }

    public bool SameSession(Snapshot other)
    {
        return other != null && CanEdit && other.CanEdit && Story == other.Story &&
            Turn == other.Turn && Step == other.Step && FlowId == other.FlowId &&
            SceneHandle == other.SceneHandle &&
            Il2CppSystem.Object.ReferenceEquals(LoadedData, other.LoadedData) &&
            Il2CppSystem.Object.ReferenceEquals(LoadedStep, other.LoadedStep);
    }

    internal LiveField Find(string key)
    {
        // Avoid boxing the read-only collection's enumerator on every IMGUI event.
        for (int i = 0; i < Fields.Count; i++)
        {
            var field = Fields[i];
            if (field.Key == key) return field;
        }
        return null;
    }
}

// Called on Unity's main thread. Reads and writes only pre-existing numeric
// Veins variables. Each set is a single slot in the active campaign.
public static class LiveGame
{
    private const string Main = "StoryPack_Main";
    private const string Rizia = "StoryPack_Rizia";
    internal const string NeutralLens = "StoryPack_Stories_NeutralLens";
    internal const string TvBudget = "MediaStory.TV_Budget";
    internal const string Wealth = "MediaStory.Ilias_PersonalWealth";
    internal const string Stress = "MediaStory.Ilias_Stress";
    private const string TvRating = "MediaStory.TV_Rating";
    private const string MinimumAudienceTarget = "MediaStory.TV_Rating_DangerThreshold";
    private const string GovernmentBudget = "BaseGame.GovernmentBudget";
    private const string Inactive = "请载入战役。 / Load a campaign.";
    private const string Stale = "战役或回合已切换，请刷新。 / Session changed. Refresh.";

    private static bool ReadFiniteNumber(string key, out double value)
    {
        value = 0;
        var result = VeinsRuntimeManager.Lua?.GetVariable(key);
        if (result == null || result.Type != DataType.Number) return false;
        value = result.Number;
        return double.IsFinite(value);
    }

    private static bool ReadInteger(string key, out int value)
    {
        value = 0;
        if (!ReadFiniteNumber(key, out var raw) || raw < int.MinValue || raw > int.MaxValue ||
            raw != Math.Truncate(raw)) return false;
        value = (int)raw;
        return true;
    }

    private static void AddField(List<LiveField> list, string key, string capKey = null, string minKey = null)
    {
        if (!ReadInteger(key, out var value)) return;
        int minimum = key == GovernmentBudget ? int.MinValue : 0;
        if (minKey != null && !ReadInteger(minKey, out minimum)) return;
        int? cap = null;
        if (capKey != null)
        {
            if (!ReadInteger(capKey, out var maximum) || maximum < minimum) return;
            cap = maximum;
        }
        list.Add(new LiveField(key, value, minimum, cap));
    }

    private static double? ReadPublicOpinion(string story)
    {
        if (story != Main && story != Rizia) return null;
        var key = story == Main ? "BaseGame.Public_Opinion" : "RiziaDLC.Country_PublicOpinion";
        try
        {
            return ReadFiniteNumber(key, out var value) ? value : null;
        }
        catch (Exception)
        {
            // An optional indicator can be unavailable while the resource slots are still usable.
            return null;
        }
    }

    // The raw audience score and the board's target are independent. Neither
    // can be reconstructed from the HUD band or belongs in the editable list.
    private static int? ReadOptionalInteger(string key)
    {
        try { return ReadInteger(key, out var value) ? value : null; }
        catch (Exception) { return null; }
    }

    public static Snapshot Read()
    {
        try
        {
            var managers = Managers.Instance;
            var flow = managers ? managers.GameFlowManager : null;
            var scene = SceneManager.GetActiveScene();
            if (!scene.IsValid() || !scene.isLoaded) return new Snapshot(Inactive);
            if (!flow || !flow.isActiveAndEnabled || !VeinsRuntimeManager.IsLoaded) return new Snapshot(Inactive);
            var persistence = PersistenceManager.Instance;
            if (!persistence) return new Snapshot(Inactive);
            string story = persistence.GetCurrentStoryPack();
            int turn = flow.CurrentTurnNo;
            int step = flow.CurrentStepNo;
            if (story != Main && story != Rizia && story != NeutralLens)
                return new Snapshot("暂不支持此战役。 / Unsupported campaign.");
            if (turn < 1 || step < 1) return new Snapshot(Inactive, story);
            var currentTurn = flow.GetCurrentTurn();
            var steps = currentTurn?.Steps;
            if (steps == null || step > steps.Count) return new Snapshot(Inactive, story);
            var currentStep = steps[step - 1];
            if (currentStep == null) return new Snapshot(Inactive, story);

            var fields = new List<LiveField>();
            int expectedCount;
            if (story == Main)
            {
                AddField(fields, GovernmentBudget);
                AddField(fields, "BaseGame.PersonalWealth");
                expectedCount = 2;
            }
            else if (story == Rizia)
            {
                AddField(fields, "RiziaDLC.Resources_Budget", "RiziaDLC.Rizia_HUDStat_Budget_Max");
                AddField(fields, "RiziaDLC.Resources_Authority", "RiziaDLC.Rizia_HUDStat_Authority_Max");
                AddField(fields, "RiziaDLC.Resources_Energy", "RiziaDLC.Rizia_HUDStat_Energy_Max");
                expectedCount = 3;
            }
            else
            {
                AddField(fields, TvBudget, TvBudget + "_Max", TvBudget + "_Min");
                AddField(fields, Wealth, Wealth + "_Max", Wealth + "_Min");
                AddField(fields, Stress, Stress + "_Max", Stress + "_Min");
                expectedCount = 3;
            }
            var data = persistence.activeSaveFile?.saveData;
            if (data == null || data.currentStoryPack != story)
                return new Snapshot("等待读取战役存档。 / Waiting for an active save.", story, turn, step, fields);

            string status = fields.Count == expectedCount ? "" :
                "部分数值尚未就绪。 / Some fields are unavailable.";
            return new Snapshot(status, story, turn, step, fields, data, currentStep,
                scene.handle, flow.GetInstanceID(), ReadPublicOpinion(story),
                story == NeutralLens ? ReadOptionalInteger(TvRating) : null,
                story == NeutralLens ? ReadOptionalInteger(MinimumAudienceTarget) : null);
        }
        catch (Exception)
        {
            return new Snapshot("游戏状态暂不可读。 / Game state unavailable.");
        }
    }

    private static void RefreshHudStat(string key)
    {
        // The game retains its own text, formatting and display limits on each HUD slot.
        // Some scenes have a live campaign but do not have a HUD.
        var panels = Panels.Instance;
        if (key == Stress && panels)
        {
            var bottom = panels.BottomLeftPanel;
            var portrait = bottom ? bottom.portraitStat : null;
            if (portrait && portrait.currentHUDPortraitStatData?.HUDPortraitStatProperties?.StatVariable == key)
                portrait.Setup();
            return;
        }
        var hud = panels ? panels.HUDPanel : null;
        var slots = hud ? hud.instantiatedHUDStats : null;
        if (slots == null) return;
        for (int i = 0; i < slots.Count; i++)
        {
            var slot = slots[i];
            if (slot && slot.currentHUDStatData?.HUDStatProperties?.StatVariable == key)
                slot.Setup();
        }
    }

    public static bool TrySet(Snapshot expected, string key, int value, out string message)
    {
        message = Stale;
        bool attempted = false;
        try
        {
            var current = Read();
            if (expected == null || !expected.SameSession(current)) return false;
            var previous = expected.Find(key);
            var field = current.Find(key);
            if (previous == null || field == null)
            {
                message = "此项目当前不可用。 / Field unavailable.";
                return false;
            }
            if (field.Value != previous.Value || field.Minimum != previous.Minimum || field.Cap != previous.Cap)
            {
                message = "原值或范围已变，请刷新。 / Value or range changed. Refresh.";
                return false;
            }
            if (!LiveAdjustment.InRange(field, value))
            {
                message = "数值超出当前范围。 / Value outside the current range.";
                return false;
            }
            if (field.Value == value)
            {
                message = "数值相同。 / Value unchanged.";
                return true;
            }
            attempted = true;
            VeinsRuntimeManager.SetInt(field.Key, value);
            var after = Read();
            if (!current.SameSession(after) || after.Find(key)?.Value != value)
            {
                message = "未确认写入结果，请刷新。 / Write unconfirmed. Refresh.";
                return false;
            }
            try
            {
                RefreshHudStat(key);
                message = "已写入并回读。 / Applied and verified.";
            }
            catch (Exception)
            {
                // A HUD being unloaded cannot invalidate a successful campaign readback.
                message = "已写入并回读，资源栏等待刷新。 / Applied and verified. HUD refresh pending.";
            }
            return true;
        }
        catch (Exception)
        {
            message = attempted
                ? "未确认写入结果，请刷新。 / Write unconfirmed. Refresh."
                : "未写入，游戏状态暂不可用。 / Game unavailable. No write.";
            return false;
        }
    }
}
