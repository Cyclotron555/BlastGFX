namespace BlastGFX;
public abstract partial class EntityScript
{
    internal Func<EntityScript,string,EntityScript>? ChangeEntityQuery;
    public EntityScript entityChange(EntityScript oldEntity,string newEntity) {
        ArgumentNullException.ThrowIfNull(oldEntity);ArgumentException.ThrowIfNullOrWhiteSpace(newEntity);
        if(oldEntity.isDestroyed)throw new InvalidOperationException("Cannot replace a destroyed entity.");
        if(newEntity.StartsWith('.')||newEntity.IndexOfAny(new[]{'/','\\','\r','\n','\t'})>=0)throw new ArgumentException("Use an Entity resource name.",nameof(newEntity));
        return ChangeEntityQuery?.Invoke(oldEntity,newEntity) ?? throw new InvalidOperationException("Entity replacement requires a running Level.");
    }
    public EntityScript entityChange(string oldEntity,string newEntity) => entityChange(FindEntity(oldEntity) ?? throw new ArgumentException("No matching entity instance.",nameof(oldEntity)),newEntity);
    public bool isDestroyed { get; private set; }
    public void entityDestroy() { if(isDestroyed)return;Stop();isDestroyed=true; }
}
