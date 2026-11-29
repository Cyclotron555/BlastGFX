namespace BlastGFX;
public abstract partial class EntityScript
{
    internal Func<string, EntityScript[]>? EntityLookup;
    internal Func<EntityScript[]>? AllEntityLookup;
    protected static EntityScript[] withTargets(EntityScript context,object? target) => target switch {
        null => Array.Empty<EntityScript>(),
        EntityScript entity => entity.isDestroyed?Array.Empty<EntityScript>():new[]{entity},
        string name => context.FindEntities(name),
        IEnumerable<EntityScript> entities => entities.Where(entity=>entity is not null&&!entity.isDestroyed).ToArray(),
        CollisionTarget.All => context.AllEntityLookup?.Invoke() ?? Array.Empty<EntityScript>(),
        CollisionTarget.Other => throw new InvalidOperationException("other requires a collision event context."),
        _ => throw new ArgumentException("with expects an entity reference, name, entity sequence, or all.",nameof(target))
    };
    public EntityScript[] entityReturnArray(string entity) => FindEntities(entity);
    public EntityScript[] entityReturnArray(EntityScript entity){ArgumentNullException.ThrowIfNull(entity);return FindEntities(entity.EntityName);}
    public EntityScript[] entityReturnArray(CollisionTarget target) => target==CollisionTarget.All ? AllEntityLookup?.Invoke() ?? Array.Empty<EntityScript>() : throw new InvalidOperationException("other requires a collision event context.");
    public int entityCount(CollisionTarget target) => target==CollisionTarget.All ? AllEntityLookup?.Invoke().Length ?? 0 : throw new InvalidOperationException("other requires a collision event context.");
    public int entityCount(string entity) => InstanceTotal(entity);
    public int entityCount(EntityScript entity) {ArgumentNullException.ThrowIfNull(entity);return InstanceTotal(entity.EntityName);}
    public EntityScript RandomEntity(params EntityScript[] entities)
    {
        ArgumentNullException.ThrowIfNull(entities);
        if(entities.Length==0 || entities.Any(entity=>entity is null))throw new ArgumentException("Supply one or more non-null entity references.",nameof(entities));
        return entities[System.Random.Shared.Next(entities.Length)];
    }
    public string EntityName { get; internal set; } = "";
    public EntityScript? FindEntity(string entity)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(entity);
        return EntityLookup?.Invoke(entity).FirstOrDefault();
    }
    public EntityScript[] FindEntities(string entity)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(entity);
        return EntityLookup?.Invoke(entity) ?? Array.Empty<EntityScript>();
    }
}
