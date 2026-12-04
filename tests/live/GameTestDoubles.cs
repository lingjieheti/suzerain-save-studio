// In-memory stand-ins for the narrow API surface used by LiveGame.cs.
// No game binaries, process or game data are needed to run these checks.
using System;
using System.Collections.Generic;
using MoonSharp.Interpreter;

public class EngineObject
{
    public static implicit operator bool(EngineObject instance) => instance != null;
}

public class Managers : EngineObject
{
    public static Managers Instance;
    public GameFlowManager GameFlowManager;
}

public class Panels : EngineObject
{
    public static Panels Instance;
    public HUDPanel HUDPanel;
    public BottomLeftPanel BottomLeftPanel;
}

public class HUDPanel : EngineObject
{
    public List<TemplateHUDStat> instantiatedHUDStats = new();
}

public class HUDStatProperties { public string StatVariable; }
public class HUDStatData { public HUDStatProperties HUDStatProperties; }
public class TemplateHUDStat : EngineObject
{
    public HUDStatData currentHUDStatData;
    public Action OnSetup;
    public void Setup() => OnSetup();
}

public class BottomLeftPanel : EngineObject { public TemplateHUDPortraitStat portraitStat; }
public class HUDPortraitStatData { public HUDStatProperties HUDPortraitStatProperties; }
public class TemplateHUDPortraitStat : EngineObject
{
    public HUDPortraitStatData currentHUDPortraitStatData;
    public Action OnSetup;
    public void Setup() => OnSetup();
}

public class GameFlowManager : EngineObject
{
    public TurnEntry Turn = new();
    public TurnEntry GetCurrentTurn() => Turn;
    public int CurrentTurnNo = 2;
    public int CurrentStepNo = 3;
    public int Id = 1;
    public bool isActiveAndEnabled = true;
    public int GetInstanceID() => Id;
}

public class TurnEntry { public List<StepEntry> Steps = new() { new(), new(), new(), new() }; }
public class StepEntry { }
public class SaveData { public string currentStoryPack; }
public class SaveFile { public SaveData saveData; }
public class PersistenceManager : EngineObject
{
    public static PersistenceManager Instance;
    public string Story;
    public string GetCurrentStoryPack() => Story;
    public SaveFile activeSaveFile;
}

namespace Il2CppSystem
{
    public static class Object
    {
        public static new bool ReferenceEquals(object a, object b) => object.ReferenceEquals(a, b);
    }
}

namespace UnityEngine.SceneManagement
{
    public struct Scene
    {
        public int handle;
        public bool isLoaded;
        public bool IsValid() => handle != 0;
    }
    public static class SceneManager
    {
        public static int Handle;
        public static bool Loaded;
        public static Scene GetActiveScene() => new() { handle = Handle, isLoaded = Loaded };
    }
}

namespace MoonSharp.Interpreter
{
    public enum DataType { Nil, Number, String }
    public class DynValue
    {
        public DataType Type;
        public double Number;
    }
}

public class LuaEngine
{
    public DynValue GetVariable(string key)
    {
        if (VeinsRuntimeManager.ThrowOnRead || key == VeinsRuntimeManager.UnreadableKey)
            throw new InvalidOperationException("Unavailable");
        return VeinsRuntimeManager.Variables.TryGetValue(key, out var value) ? value : new DynValue();
    }
}

public static partial class VeinsRuntimeManager
{
    public static bool IsLoaded = true;
    public static LuaEngine Lua = new();
    public static readonly Dictionary<string, DynValue> Variables = new();
    public static readonly List<string> Writes = new();
    public static Action<string, int> OnSet;
    public static bool ThrowOnRead;
    public static string UnreadableKey;
    public static void Put(string key, double number) =>
        Variables[key] = new DynValue { Type = DataType.Number, Number = number };
    public static void SetInt(string key, int value)
    {
        Writes.Add(key);
        if (OnSet == null) Put(key, value);
        else OnSet(key, value);
    }
}
