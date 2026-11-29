namespace BlastGFX;
public abstract partial class EntityScript
{
    public double animationSpeed { get; private set; } = 1;
    public void AnimationSpeed(double multiplier)
    {
        if (!double.IsFinite(multiplier) || multiplier < 0 || multiplier > float.MaxValue)
            throw new ArgumentOutOfRangeException(nameof(multiplier), "Use a finite nonnegative animation multiplier that fits a float.");
        animationSpeed = multiplier;
    }
    private float scale = 1;
    public float spriteScale {
        get => scale;
        set { if (!float.IsFinite(value) || value < 0.05f) throw new ArgumentOutOfRangeException(nameof(value), "Use a finite scale of at least 0.05."); scale = value; bodyScale = value; }
    }
    private float bodyScale = 1;
    public float physicsScale {
        get => bodyScale;
        set { if (!float.IsFinite(value) || value < 0.05f) throw new ArgumentOutOfRangeException(nameof(value), "Use a finite physics scale of at least 0.05."); bodyScale = value; }
    }
    public void Scale(double size)
    {
        // Positive numbers are multipliers; negative numbers reduce original size.
        double multiplier = size < 0 ? 1 + size : size;
        if (!double.IsFinite(size) || multiplier < 0.05 - 1e-12 || multiplier > float.MaxValue)
            throw new ArgumentOutOfRangeException(nameof(size), "Use a finite positive multiplier of at least 0.05 that fits a float, or a reduction from -0.95 up to zero (exclusive).");
        spriteScale = (float)Math.Max(0.05, multiplier);
    }
    public void spriteSetScale(float scale) => spriteScale = scale;
    private float drawDepth;
    public float entityDepth {get=>drawDepth;set {if(!float.IsFinite(value))throw new ArgumentOutOfRangeException(nameof(value));drawDepth=value;}}
    public float spriteAlpha {get;private set;}=1;
    public void spriteSetAlpha(float alpha)
    {
        if(!float.IsFinite(alpha)||alpha<0||alpha>1)throw new ArgumentOutOfRangeException(nameof(alpha),"Use an opacity from 0 through 1.");
        spriteAlpha=alpha;
    }
}
