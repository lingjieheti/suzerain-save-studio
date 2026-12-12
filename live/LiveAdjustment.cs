namespace SuzerainSaveStudio.Live;

internal static class LiveAdjustment
{
    internal static bool InRange(LiveField field, long value)
    {
        return value >= field.Minimum && value <= (field.Cap ?? int.MaxValue);
    }

    // The active campaign supplies both limits. Do not imply a maximum for an uncapped slot.
    internal static bool TryFraction(LiveField field, out float fraction)
    {
        fraction = 0;
        if (field.Cap is not int max || max <= field.Minimum || !InRange(field, field.Value)) return false;
        fraction = (float)(((double)field.Value - field.Minimum) / ((double)max - field.Minimum));
        return true;
    }

    internal static bool TryStep(LiveField field, int start, int delta, out int result)
    {
        long next = (long)start + delta;
        result = start;
        if (!InRange(field, next)) return false;
        result = (int)next;
        return true;
    }
}
