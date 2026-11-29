namespace BlastGFX;

/// <summary>A countdown in seconds. Use t-- in Game Loop to subtract DeltaTime.</summary>
public sealed class Timer
{
    private double remaining;
    internal float FrameSeconds;
    public double Remaining => remaining;
    public bool Finished => remaining <= 0;
    public bool JustFinished { get; private set; }
    internal void BeginFrame(float seconds) { FrameSeconds=seconds; JustFinished=false; }
    public Timer(double seconds)
    {
        if (!double.IsFinite(seconds) || seconds < 0) throw new ArgumentOutOfRangeException(nameof(seconds));
        remaining = seconds;
    }
    public static implicit operator Timer(double seconds) => new(seconds);
    public static implicit operator double(Timer timer) => timer.remaining;
    public static Timer operator --(Timer timer)
    {
        ArgumentNullException.ThrowIfNull(timer);
        double before = timer.remaining;
        timer.remaining = Math.Max(0, timer.remaining - timer.FrameSeconds);
        if (before > 0 && timer.remaining == 0) timer.JustFinished=true;
        return timer;
    }
}
