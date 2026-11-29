namespace BlastGFX;

public abstract partial class EntityScript
{
    private float lastDirection;
    public float direction { get => Direction; set => Direction=value; }
    public float speed { get => Speed; set => Speed=value; }
    /// <summary>Total velocity, in pixels per second. Setting it preserves Direction.</summary>
    public float Speed
    {
        get => (float)double.Hypot(speedX, speedY);
        set { var target = movementTarget; var route=activePath;var name=activePathName; SetMotion(Direction, value); movementTarget = target; activePath=route;activePathName=name; }
    }
    /// <summary>Degrees: 0 right, 90 up, 180 left, 270 down. Retained while stopped.</summary>
    public float Direction
    {
        get { RememberDirection(); return lastDirection; }
        set => SetMotion(value, Speed);
    }
    private void RememberDirection()
    {
        if (speedX != 0 || speedY != 0)
            lastDirection = NormalizeDegrees((float)(Math.Atan2(-(double)speedY, speedX) * 180 / Math.PI));
    }
    private static float NormalizeDegrees(float degrees) => (degrees % 360 + 360) % 360;
    private static (float X, float Y) VectorAt(float degrees, float length)
    {
        double angle = NormalizeDegrees(Finite(degrees)) * Math.PI / 180;
        return ((float)(Math.Cos(angle) * Finite(length)), (float)(-Math.Sin(angle) * length));
    }
    /// <summary>Set persistent velocity from a direction and nonnegative speed.</summary>
    public void SetMotion(float direction, float speed)
    {
        Finite(direction); Finite(speed);
        if (speed < 0) throw new ArgumentOutOfRangeException(nameof(speed));
        var v = VectorAt(direction, speed);
        SetVelocity(v.X, v.Y);
        lastDirection = NormalizeDegrees(direction);
    }
    /// <summary>Add velocity in a direction. Useful for impulses such as knockback.</summary>
    public void AddMotion(float direction, float speed)
    {
        Finite(speed);
        if (speed < 0) throw new ArgumentOutOfRangeException(nameof(speed));
        var v = VectorAt(direction, speed);
        SetVelocity(SpeedX + v.X, SpeedY + v.Y);
    }
    /// <summary>Move immediately by distance pixels in a direction. Velocity is unchanged.</summary>
    public void MoveTowardsDirection(float direction, float distance)
    {
        var v = VectorAt(direction, distance);
        Move(v.X, v.Y);
    }
    /// <summary>Direction from this origin to a point, in degrees. At the same point, returns Direction.</summary>
    public float DirectionTo(float x, float y)
    {
        double dx = (double)Finite(x) - X, dy = (double)Finite(y) - Y;
        return dx == 0 && dy == 0 ? Direction : NormalizeDegrees((float)(Math.Atan2(-dy, dx) * 180 / Math.PI));
    }
    /// <summary>Snap position to the nearest grid point. Halfway values round away from zero.</summary>
    public void SnapToGrid(float cellWidth, float cellHeight)
    {
        Finite(cellWidth); Finite(cellHeight);
        if (cellWidth <= 0 || cellHeight <= 0) throw new ArgumentOutOfRangeException(nameof(cellWidth), "Grid sizes must be positive.");
        SetPosition((float)(Math.Round((double)X / cellWidth, MidpointRounding.AwayFromZero) * cellWidth),
                    (float)(Math.Round((double)Y / cellHeight, MidpointRounding.AwayFromZero) * cellHeight));
    }
    /// <summary>Wrap the origin inside [left,right) and [top,bottom), preserving overshoot.</summary>
    public void WrapPosition(float left, float top, float right, float bottom)
    {
        Finite(left); Finite(top); Finite(right); Finite(bottom);
        if (right <= left || bottom <= top) throw new ArgumentOutOfRangeException(nameof(right), "Right and bottom must exceed left and top.");
        static float Wrap(float value, float min, float max)
        {
            double span = (double)max - min;
            return (float)(min + (((double)value - min) % span + span) % span);
        }
        SetPosition(Wrap(X, left, right), Wrap(Y, top, bottom));
    }
}
