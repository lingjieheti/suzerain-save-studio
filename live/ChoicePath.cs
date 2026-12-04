using System;
using System.Collections.Generic;
using System.Text.RegularExpressions;

namespace SuzerainSaveStudio.Live;

internal static class ChoicePath
{
    private const int MaxInstructions = 8;
    private const string Narrator = "0x010000000000097D";
    private static readonly Regex Illustration = new(
        @"\A\s*PrologueImage\s*\(\s*""(?:Prologue/)?pe_[A-Za-z0-9_]{1,100}""\s*\)\s*;?\s*\z",
        RegexOptions.CultureInvariant);

    internal static IntPtr CurrentMenu => VeinsRuntimeManager._runner?._pendingChoices?.Pointer ?? IntPtr.Zero;

    internal static string Preview(string nodeId, bool chinese)
    {
        // The menu may close or change its native backing objects between pointer events.
        try { return ChoiceEffects.Preview(ReadImmediateScript(nodeId), chinese, true); }
        catch (Exception) { return ChoiceEffects.Preview(null, chinese, true); }
    }

    private static string ReadImmediateScript(string nodeId)
    {
        var pending = VeinsRuntimeManager._runner?._pendingChoices;
        var choices = pending?.Choices;
        var nodes = VeinsRuntimeManager.AllNodes;
        if (choices == null || nodes == null || string.IsNullOrEmpty(nodeId) ||
            !nodes.TryGetValue(nodeId, out var option) || option?.Id != nodeId ||
            option.TryCast<FlowDialogueFragmentData>() == null || string.IsNullOrEmpty(option.Parent)) return null;

        // The runner may gather instructions on the way to a choice. They belong only
        // to that choice, and precede any instructions after the selected line.
        int selected = -1;
        for (int i = 0; i < choices.Count; i++)
        {
            if (choices[i].NodeId != nodeId) continue;
            if (selected >= 0) return null;
            selected = i;
        }
        var paths = pending.InstructionPaths;
        if (selected < 0 || paths == null || paths.Count != choices.Count) return null;
        var before = paths[selected];
        if (before == null || before.Count > MaxInstructions) return null;
        var scripts = new List<string>();
        for (int i = 0; i < before.Count; i++)
        {
            var item = before[i];
            if (string.IsNullOrWhiteSpace(item)) continue;
            if (nodes.TryGetValue(item, out var node))
            {
                var instruction = node?.TryCast<FlowInstructionData>();
                if (instruction == null || node.Id != item || node.Parent != option.Parent) return null;
                scripts.Add(instruction.Expression);
            }
            else scripts.Add(item);
        }

        var current = option;
        var visited = new HashSet<string> { nodeId };
        bool illustration = false;
        bool prologue = option.Parent is "0x0100000000006702" or "0x0100005200000A0D" or "0x010000C800003F0D";
        while (!current.IsExitNode && current.OutputPins?.Count == 1)
        {
            var ids = current.OutputPins[0]?.NextNodeIds;
            if (ids?.Count != 1) break;
            var id = ids[0];
            if (string.IsNullOrEmpty(id) || !nodes.TryGetValue(id, out var next) || next?.Id != id) return null;
            if (next.Parent != option.Parent || next.IsStartNode) break;
            if (!visited.Add(id) || visited.Count > MaxInstructions + 1) return null;
            var instruction = next.TryCast<FlowInstructionData>();
            if (instruction != null)
            {
                var script = instruction.Expression;
                illustration = prologue && script != null && script.Length <= 200 && Illustration.IsMatch(script);
                if (!illustration && !string.IsNullOrWhiteSpace(script)) scripts.Add(script);
            }
            else if (next.TryCast<FlowHubData>() == null && next.TryCast<FlowConnectorData>() == null)
            {
                var line = next.TryCast<FlowDialogueFragmentData>();
                if (!illustration || line == null || line.Speaker != Narrator ||
                    !string.IsNullOrWhiteSpace(line.MenuText) || !string.IsNullOrWhiteSpace(line.StageDirections) ||
                    string.IsNullOrWhiteSpace(line.Text) || line.Text.Contains('[') || line.Text.Contains('<')) break;
                illustration = false;
            }
            current = next;
        }
        return string.Join("\n;\n", scripts);
    }
}
