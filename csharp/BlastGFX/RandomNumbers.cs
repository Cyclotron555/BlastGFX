namespace BlastGFX;
internal static class RandomNumbers
{
    internal static T Choice<T>(T[] numbers) where T : System.Numerics.INumber<T>
    {
        ArgumentNullException.ThrowIfNull(numbers);
        if(numbers.Length==0)throw new ArgumentException("Supply at least one number.",nameof(numbers));
        return numbers[System.Random.Shared.Next(numbers.Length)];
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
    public int RandomRange(int min, int max) => RandomNumbers.Between(min, max);
}
