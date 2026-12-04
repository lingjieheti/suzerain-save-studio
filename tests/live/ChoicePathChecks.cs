using System;
using System.Collections.Generic;
using SuzerainSaveStudio.Live;

internal static class ChoicePathChecks
{
    internal static void Run()
    {
        const string prologue = "0x010000C800003F0D";
        const string budget = "MediaStory.TV_Budget += 2;";
        var nodes = VeinsRuntimeManager.AllNodes = new();
        var pending = new FlowRunner.GatheredChoices();
        VeinsRuntimeManager._runner = new FlowRunner { _pendingChoices = pending };
        var option = new FlowDialogueFragmentData { Id = "option", Parent = prologue };
        nodes.Add(option.Id, option);
        void Link(FlowNodeData source, FlowNodeData target)
        {
            target.Parent = source.Parent;
            source.OutputPins = new() { new() { NextNodeIds = new() { target.Id } } };
            nodes[target.Id] = target;
        }
        int count = 0;
        void Check(string expectedScript, string reason)
        {
            foreach (bool chinese in new[] { false, true })
            {
                var expected = ChoiceEffects.Preview(expectedScript, chinese, true);
                if (ChoicePath.Preview(option.Id, chinese) != expected) throw new Exception(reason);
                count++;
            }
        }

        var apply = new FlowInstructionData { Id = "apply", Expression = budget };
        Link(option, apply);
        Check(null, "A node outside the currently offered choices is stale");
        pending.Choices.Add(new Choice { NodeId = "other" });
        pending.InstructionPaths.Add(new() { "MediaStory.TV_Budget += 7;" });
        pending.Choices.Add(new Choice { NodeId = option.Id });
        pending.InstructionPaths.Add(new());
        Check(budget, "One deterministic instruction after the bound response");
        var ownPath = pending.InstructionPaths[1];
        ownPath.Add("MediaStory.TV_Budget += 1; // before this response");
        Check("MediaStory.TV_Budget += 3;", "Include only the selected option's pending instruction path");
        ownPath.Clear();
        var prefix = new FlowInstructionData { Id = "prefix", Parent = option.Parent, Expression = "MediaStory.TV_Budget = 3;" };
        nodes.Add(prefix.Id, prefix);
        ownPath.Add(prefix.Id);
        Check("MediaStory.TV_Budget = 5;", "Pending instruction node IDs resolve within the same dialogue");
        ownPath[0] = "unresolved";
        Check(null, "An unresolved pending instruction makes the result uncertain");
        ownPath.Clear();
        var hub = new FlowHubData { Id = "hub" };
        var connector = new FlowConnectorData { Id = "edge" };
        Link(option, hub); Link(hub, connector); Link(connector, apply);
        Check(budget, "Unambiguous connectors preserve a direct effect");
        hub.OutputPins[0].NextNodeIds.Add("alternative");
        Check(null, "Multiple outgoing targets are alternatives");
        hub.OutputPins[0].NextNodeIds.RemoveAt(1);
        hub.OutputPins.Add(new());
        Check(null, "Even an empty second output pin can be a condition");
        hub.OutputPins.RemoveAt(1);
        Link(connector, hub);
        Check(null, "An automatic cycle is not bounded");
        Link(connector, apply);
        apply.Parent = "another";
        Check(null, "Stay inside the bound dialogue");
        apply.Parent = prologue;
        var guard = new FlowConditionData { Id = "guard" };
        Link(option, guard); Link(guard, apply);
        Check(null, "Never evaluate conditions to manufacture a direct effect");
        var image = new FlowInstructionData { Id = "image", Expression = "PrologueImage(\"Prologue/pe_test\");" };
        var narrator = new FlowDialogueFragmentData { Id = "narration", Speaker = "0x010000000000097D", Text = "A plain line." };
        Link(option, image); Link(image, narrator); Link(narrator, apply);
        Check(budget, "The game's illustrated reading prologue can lead directly to an instruction");
        narrator.Text = "[lua(sideEffect())]";
        Check(null, "A formatted narration can dispatch a callback");
        narrator.Text = "A plain line.";
        narrator.MenuText = "Choose again";
        Check(null, "Never cross another player choice");
        narrator.MenuText = "";
        narrator.Speaker = "someone else";
        Check(null, "Ordinary dialogue is a separate interaction");
        narrator.Speaker = "0x010000000000097D";
        image.Expression += "OtherAction();";
        Check(null, "Opaque gameplay calls cannot be treated as presentation");
        Link(option, apply);
        pending.Choices.Add(new Choice { NodeId = option.Id });
        pending.InstructionPaths.Add(new());
        Check(null, "Duplicate option IDs with distinct paths cannot be disambiguated");
        pending.Choices.RemoveAt(2);
        Check(null, "Mismatched pending arrays cannot resolve a binding");
        pending.InstructionPaths.RemoveAt(2);
        var tail = (FlowNodeData)apply;
        for (int i = 0; i < 10; i++)
        {
            var next = new FlowConnectorData { Id = "long" + i };
            Link(tail, next);
            tail = next;
        }
        Check(null, "Automatic traversal has a hard limit");
        VeinsRuntimeManager._runner = null;
        Check(null, "Closing the live menu clears the preview");
        Console.WriteLine($"{count} Veins choice path checks passed.");
    }
}

public class FlowNodeData
{
    public string Id, Parent, Text;
    public bool IsStartNode, IsExitNode;
    public List<FlowOutputPin> OutputPins = new();
    public class FlowOutputPin { public List<string> NextNodeIds = new(); }
    public T TryCast<T>() where T : FlowNodeData => this as T;
}
public class FlowDialogueFragmentData : FlowNodeData { public string Speaker, StageDirections, MenuText; }
public class FlowHubData : FlowNodeData { }
public class FlowConnectorData : FlowNodeData { }
public class FlowInstructionData : FlowNodeData { public string Expression; }
public class FlowConditionData : FlowNodeData { }
public struct Choice { public string NodeId; }
public class FlowRunner
{
    public GatheredChoices _pendingChoices;
    public class GatheredChoices
    {
        public IntPtr Pointer = new IntPtr(1);
        public List<Choice> Choices = new();
        public List<List<string>> InstructionPaths = new();
    }
}
public static partial class VeinsRuntimeManager
{
    public static FlowRunner _runner;
    public static Dictionary<string, FlowNodeData> AllNodes;
}
