namespace BlastGFX;

/// <summary>Creation instructions for a Level.</summary>
public abstract class LevelScript : MathCommands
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
    private readonly List<EntityCreation> creations = new();
    public int entityCount(string entity) => InstanceTotal(entity);
    public int InstanceTotal(string entity)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(entity);
        return creations.Count(request => string.Equals(request.Entity, entity, StringComparison.Ordinal));
    }

    /// <summary>Record a request to create a named Entity at the given position.</summary>
    protected void CreateEntity(string entity, float x, float y)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(entity);
        if (!float.IsFinite(x) || !float.IsFinite(y))
            throw new ArgumentOutOfRangeException(nameof(x), "Entity coordinates must be finite.");
        creations.Add(new EntityCreation(entity, x, y));
    }

    /// <summary>Creation requests processed by the Level runtime.</summary>
    public IReadOnlyList<EntityCreation> Creations => creations.AsReadOnly();
}

public readonly record struct EntityCreation(string Entity, float X, float Y);
