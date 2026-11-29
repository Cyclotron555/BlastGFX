namespace BlastGFX;
public abstract partial class EntityScript
{
    private float drawDepth;
    public float entityDepth {get=>drawDepth;set {if(!float.IsFinite(value))throw new ArgumentOutOfRangeException(nameof(value));drawDepth=value;}}
    public float spriteAlpha {get;private set;}=1;
    public void spriteSetAlpha(float alpha)
    {
        if(!float.IsFinite(alpha)||alpha<0||alpha>1)throw new ArgumentOutOfRangeException(nameof(alpha),"Use an opacity from 0 through 1.");
        spriteAlpha=alpha;
    }
}
