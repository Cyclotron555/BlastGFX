namespace BlastGFX;

/// <summary>Math commands shared by Entity and Level event code.</summary>
public abstract class MathCommands : ValueCommands
{
    /// <summary>Straight-line distance between two points in the same coordinate units.</summary>
    public double PointDistance(double x1, double y1, double x2, double y2) => double.Hypot(x2-x1, y2-y1);
    /// <summary>Absolute value.</summary>
    public double Abs(double x) => Math.Abs(x);
    /// <summary>Returns -1, 0 or 1; NaN raises an error.</summary>
    public int Sign(double x) => Math.Sign(x);
    /// <summary>Nearest whole number; exact halves round to even.</summary>
    public double Round(double x) => Math.Round(x, MidpointRounding.ToEven);
    /// <summary>Round down toward negative infinity.</summary>
    public double Floor(double x) => Math.Floor(x);
    /// <summary>Round up toward positive infinity.</summary>
    public double Ceil(double x) => Math.Ceiling(x);
    /// <summary>Fractional part, preserving the sign: Frac(-2.75) = -0.75.</summary>
    public double Frac(double x) => x - Math.Truncate(x);
    /// <summary>Square root; negative inputs return NaN.</summary>
    public double Sqrt(double x) => Math.Sqrt(x);
    /// <summary>Square: x multiplied by itself.</summary>
    public double Sqr(double x) => x * x;
    /// <summary>x raised to power n.</summary>
    public double Power(double x, double n) => Math.Pow(x, n);
    /// <summary>e raised to power x.</summary>
    public double Exp(double x) => Math.Exp(x);
    /// <summary>Natural logarithm, base e.</summary>
    public double Ln(double x) => Math.Log(x);
    /// <summary>Base-2 logarithm.</summary>
    public double Log2(double x) => Math.Log2(x);
    /// <summary>Base-10 logarithm.</summary>
    public double Log10(double x) => Math.Log10(x);
    /// <summary>Logarithm of x in base n; base comes first.</summary>
    public double LogN(double n, double x) => Math.Log(x, n);
    /// <summary>Sine; input in radians.</summary>
    public double Sin(double x) => Math.Sin(x);
    /// <summary>Cosine; input in radians.</summary>
    public double Cos(double x) => Math.Cos(x);
    /// <summary>Tangent; input in radians.</summary>
    public double Tan(double x) => Math.Tan(x);
    /// <summary>Inverse sine, radians; input must be from -1 through 1.</summary>
    public double ArcSin(double x) => Math.Asin(x);
    /// <summary>Inverse cosine, radians; input must be from -1 through 1.</summary>
    public double ArcCos(double x) => Math.Acos(x);
    /// <summary>Inverse tangent, radians.</summary>
    public double ArcTan(double x) => Math.Atan(x);
    /// <summary>Quadrant-aware angle in radians; y comes first.</summary>
    public double ArcTan2(double y, double x) => Math.Atan2(y, x);
    /// <summary>Convert degrees to radians.</summary>
    public double DegToRad(double x) => x * (Math.PI / 180.0);
    /// <summary>Convert radians to degrees.</summary>
    public double RadToDeg(double x) => x * (180.0 / Math.PI);
}
