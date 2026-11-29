namespace BlastGFX;
internal static class RandomNumbers
{
    internal static T Choice<T>(T[] numbers) where T : System.Numerics.INumber<T>
    {
        ArgumentNullException.ThrowIfNull(numbers);
        if(numbers.Length==0)throw new ArgumentException("Supply at least one number.",nameof(numbers));
        return numbers[System.Random.Shared.Next(numbers.Length)];
    }
    internal static double Between(double min, double max)
    {
        if (!double.IsFinite(min) || !double.IsFinite(max) || min > max)
            throw new ArgumentOutOfRangeException(nameof(max), "Use finite limits with minimum no greater than maximum.");
        if (min == max) return min;
        double t = System.Random.Shared.NextDouble();
        // A weighted average avoids overflow when opposite limits are very large.
        return Math.Clamp(min * (1 - t) + max * t, min, Math.BitDecrement(max));
    }
    internal static float Between(float min, float max)
    {
        if (!float.IsFinite(min) || !float.IsFinite(max) || min > max)
            throw new ArgumentOutOfRangeException(nameof(max), "Use finite limits with minimum no greater than maximum.");
        if (min == max) return min;
        return Math.Clamp((float)Between((double)min, (double)max), min, MathF.BitDecrement(max));
    }
    internal static int Between(int min, int max)
    {
        if (min > max) throw new ArgumentOutOfRangeException(nameof(max), "Maximum must be at least minimum.");
        return (int)System.Random.Shared.NextInt64(min, (long)max + 1);
    }
}
public abstract partial class EntityScript
{
    public int randomChoiceInt(params int[] numbers) => RandomNumbers.Choice(numbers);
    /// <summary>Random integer with both limits included.</summary>
    public float RandomRange(double min, double max)
    {
        if (!double.IsFinite(min) || !double.IsFinite(max) || min > max || min < -float.MaxValue || max > float.MaxValue)
            throw new ArgumentOutOfRangeException(nameof(max), "Use ordered finite limits within the float range.");
        return RandomNumbers.Between((float)min, (float)max);
    }
    public float RandomRange(float min, float max) => RandomNumbers.Between(min, max);
    public int IRandomRange(int min, int max) => RandomNumbers.Between(min, max);
}
