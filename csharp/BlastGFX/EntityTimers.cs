namespace BlastGFX;

public abstract partial class EntityScript
{
    private sealed record NamedTimer(double Due);
    private readonly Dictionary<string, NamedTimer> timers = new(StringComparer.Ordinal);
    private double timerTime;
    /// <summary>Schedule a one-shot named timer in game-time seconds. Replaces the same name.</summary>
    public void SetTimer(string name, double seconds)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        if (!double.IsFinite(seconds) || seconds <= 0 || !double.IsFinite(timerTime + seconds))
            throw new ArgumentOutOfRangeException(nameof(seconds), "Timer delay must be finite and greater than zero.");
        timers[name] = new NamedTimer(timerTime + seconds);
    }
    /// <summary>Cancel a pending timer; returns true if one was removed.</summary>
    public bool CancelTimer(string name)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        return timers.Remove(name);
    }
    public bool IsTimerActive(string name)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        return timers.ContainsKey(name);
    }
    /// <summary>Seconds remaining, or zero if the timer is inactive or due.</summary>
    public double GetTimerRemaining(string name)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        return timers.TryGetValue(name, out var timer) ? Math.Max(0, timer.Due - timerTime) : 0;
    }
    public virtual void OnTimer(string name) { }
    private System.Reflection.FieldInfo[]? countdownFields;
    internal void AdvanceTimerTime(float deltaTime)
    {
        timerTime += deltaTime;
        if (countdownFields is null) {
            var fields = new List<System.Reflection.FieldInfo>();
            for (Type? type = GetType(); type != null && type != typeof(EntityScript); type = type.BaseType)
                fields.AddRange(type.GetFields(System.Reflection.BindingFlags.Instance | System.Reflection.BindingFlags.Public | System.Reflection.BindingFlags.NonPublic | System.Reflection.BindingFlags.DeclaredOnly).Where(f => f.FieldType == typeof(Timer)));
            countdownFields = fields.ToArray();
        }
        foreach (var field in countdownFields)
            if (field.GetValue(this) is Timer timer) timer.BeginFrame(deltaTime);
    }
    internal void DispatchTimers()
    {
        var due = timers.Where(pair => pair.Value.Due <= timerTime)
            .OrderBy(pair => pair.Value.Due).ThenBy(pair => pair.Key, StringComparer.Ordinal).ToArray();
        foreach (var (name, timer) in due)
        {
            if(RuntimeClock.Ended||isDestroyed)break;
            // Earlier callbacks can cancel or replace another due timer safely.
            if (!timers.TryGetValue(name, out var current) || !ReferenceEquals(current, timer)) continue;
            timers.Remove(name);
            OnTimer(name);
        }
    }
}
