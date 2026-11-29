namespace BlastGFX;

// Packed colors are unsigned 0xRRGGBBAA; named colors use the same format.
public abstract partial class ValueCommands
{
    public const uint colorWhite=0xFFFFFFFF, colorBlack=0x000000FF,
        colorRed=0xFF0000FF, colorGreen=0x00FF00FF, colorBlue=0x0000FFFF,
        colorYellow=0xFFFF00FF, colorCyan=0x00FFFFFF, colorMagenta=0xFF00FFFF,
        colorGray=0x808080FF, colorOrange=0xFFA500FF, colorTransparent=0;
    private static uint Channel(int value,string name)
    { if(value<0||value>255)throw new ArgumentOutOfRangeException(name,"Use 0 through 255.");return (uint)value; }
    public uint makeColorRgb(int red,int green,int blue)=>makeColorRgba(red,green,blue,255);
    public uint makeColorRgba(int red,int green,int blue,int alpha)=>(Channel(red,nameof(red))<<24)|(Channel(green,nameof(green))<<16)|(Channel(blue,nameof(blue))<<8)|Channel(alpha,nameof(alpha));
    public int colorGetRed(uint color)=>(int)(color>>24);
    public int colorGetGreen(uint color)=>(int)((color>>16)&255);
    public int colorGetBlue(uint color)=>(int)((color>>8)&255);
    public int colorGetAlpha(uint color)=>(int)(color&255);
    public uint makeColorHsv(int hue,int saturation,int value)
    {
        Channel(hue,nameof(hue));Channel(saturation,nameof(saturation));Channel(value,nameof(value));
        double h=hue/255.0*6,s=saturation/255.0,v=value/255.0,c=v*s,x=c*(1-Math.Abs(h%2-1)),m=v-c;
        var (r,g,b)=h switch {<1=>(c,x,0d),<2=>(x,c,0d),<3=>(0d,c,x),<4=>(0d,x,c),<5=>(x,0d,c),_=>(c,0d,x)};
        return makeColorRgb((int)Math.Round((r+m)*255),(int)Math.Round((g+m)*255),(int)Math.Round((b+m)*255));
    }
    private (double h,double s,double v) Hsv(uint color)
    {
        double r=colorGetRed(color)/255d,g=colorGetGreen(color)/255d,b=colorGetBlue(color)/255d;
        double max=Math.Max(r,Math.Max(g,b)),min=Math.Min(r,Math.Min(g,b)),d=max-min,h=0;
        if(d>0)h=(max==r?(g-b)/d:max==g?(b-r)/d+2:(r-g)/d+4)/6;
        if(h<0)h+=1;return(h,max==0?0:d/max,max);
    }
    public int colorGetHue(uint color)=>(int)Math.Round(Hsv(color).h*255);
    public int colorGetSaturation(uint color)=>(int)Math.Round(Hsv(color).s*255);
    public int colorGetValue(uint color)=>(int)Math.Round(Hsv(color).v*255);
    public uint mergeColor(uint color1,uint color2,double amount)
    {
        if(!double.IsFinite(amount)||amount<0||amount>1)throw new ArgumentOutOfRangeException(nameof(amount));
        int Mix(int a,int b)=>(int)Math.Round(a+(b-a)*amount,MidpointRounding.AwayFromZero);
        return makeColorRgba(Mix(colorGetRed(color1),colorGetRed(color2)),Mix(colorGetGreen(color1),colorGetGreen(color2)),Mix(colorGetBlue(color1),colorGetBlue(color2)),Mix(colorGetAlpha(color1),colorGetAlpha(color2)));
    }
}
