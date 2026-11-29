using System.Globalization;
namespace BlastGFX;
/// <summary>Text and number conversions shared by Entity and Level code.</summary>
public abstract partial class ValueCommands : ArrayCommands
{
    public string Chr(int value)
    {
        if(value<0 || value>127)throw new ArgumentOutOfRangeException(nameof(value),"Use an ASCII code from 0 through 127.");
        return ((char)value).ToString();
    }
    public int Ord(string text)
    {
        ArgumentException.ThrowIfNullOrEmpty(text);
        if(text[0]>127)throw new ArgumentException("The first character must be ASCII.",nameof(text));
        return text[0];
    }
    public double Real(string text)
    {
        ArgumentNullException.ThrowIfNull(text);
        double result=double.Parse(text,NumberStyles.Float,CultureInfo.InvariantCulture);
        if(!double.IsFinite(result))throw new FormatException("Use a finite number.");
        return result;
    }
    public string String(double value)
    {
        if(!double.IsFinite(value))throw new ArgumentOutOfRangeException(nameof(value),"Use a finite number.");
        return value.ToString(value==Math.Truncate(value)?"F0":"F2",CultureInfo.InvariantCulture);
    }
    public string StringFormat(double value,int total,int decimals)
    {
        if(!double.IsFinite(value))throw new ArgumentOutOfRangeException(nameof(value),"Use a finite number.");
        if(total<0 || total>4096)throw new ArgumentOutOfRangeException(nameof(total),"Width must be from 0 through 4096.");
        if(decimals<0 || decimals>99)throw new ArgumentOutOfRangeException(nameof(decimals),"Decimal places must be from 0 through 99.");
        return value.ToString("F"+decimals,CultureInfo.InvariantCulture).PadLeft(total);
    }
}
