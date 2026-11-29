using System.Globalization;
namespace BlastGFX;
public static class RuntimeWindow
{
    public static Func<string,string,string>? Query {get;set;}
    internal static string Call(string op,string args="")=>Query?.Invoke(op,args)??throw new InvalidOperationException("Window commands require the native Level runner.");
}
public abstract partial class ValueCommands
{
    private static string Wn(double n)=>n.ToString("R",CultureInfo.InvariantCulture);
    private static bool Wset(string op,string args="")=>RuntimeWindow.Call(op,args)=="1";
    private static double Wget(string op)=>double.Parse(RuntimeWindow.Call(op),CultureInfo.InvariantCulture);
    public bool backgroundSetAlpha(float alpha)=>backgroundSetAlpha("*",alpha);
    public bool backgroundSetAlpha(string background,float alpha)
    {
        if(!float.IsFinite(alpha)||alpha<0||alpha>1)throw new ArgumentOutOfRangeException(nameof(alpha),"Use an opacity from 0 through 1.");
        if(background!="*"&&!backgroundExists(background))return false;
        return Wset("backgroundAlpha",Convert.ToBase64String(System.Text.Encoding.UTF8.GetBytes(background))+" "+Wn(alpha));
    }
    public bool windowSetVisible(bool visible)=>Wset("visibleSet",visible?"1":"0");
    public bool windowGetVisible()=>Wget("visibleGet")!=0;
    public bool windowSetFullscreen(bool full)=>Wset("fullSet",full?"1":"0");
    public bool windowGetFullscreen()=>Wget("fullGet")!=0;
    public bool windowSetShowBorder(bool show)=>Wset("borderSet",show?"1":"0");
    public bool windowGetShowBorder()=>Wget("borderGet")!=0;
    public bool windowSetShowIcons(bool show)=>Wset("iconsSet",show?"1":"0");
    public bool windowGetShowIcons()=>Wget("iconsGet")!=0;
    public bool windowSetStayOnTop(bool stay)=>Wset("topSet",stay?"1":"0");
    public bool windowGetStayOnTop()=>Wget("topGet")!=0;
    public bool windowSetSizeable(bool sizeable)=>Wset("resizeSet",sizeable?"1":"0");
    public bool windowGetSizeable()=>Wget("resizeGet")!=0;
    public bool windowSetCaption(string caption){ArgumentNullException.ThrowIfNull(caption);if(caption.Contains('\0')||caption.Length>4096)throw new ArgumentException("Use a caption up to 4096 characters without nulls.");return Wset("captionSet",Convert.ToBase64String(System.Text.Encoding.UTF8.GetBytes(caption)));}
    public string windowGetCaption()=>System.Text.Encoding.UTF8.GetString(Convert.FromBase64String(RuntimeWindow.Call("captionGet")));
    public bool windowSetCursor(int cursor){if(cursor<0||cursor>19)throw new ArgumentOutOfRangeException(nameof(cursor));return Wset("cursorSet",cursor.ToString(CultureInfo.InvariantCulture));}
    public int windowGetCursor()=>(int)Wget("cursorGet");
    public bool windowSetColor(uint color)=>Wset("colorSet",color.ToString(CultureInfo.InvariantCulture));
    public uint windowGetColor()=>uint.Parse(RuntimeWindow.Call("colorGet"),CultureInfo.InvariantCulture);
    public bool windowSetRegionScale(float scale,bool adaptWindow=false){if(!float.IsFinite(scale)||Math.Abs(scale)>100)throw new ArgumentOutOfRangeException(nameof(scale));return Wset("scaleSet",Wn(scale)+" "+(adaptWindow?"1":"0"));}
    public float windowGetRegionScale()=>(float)Wget("scaleGet");
    public bool windowSetPosition(int x,int y)=>Wset("positionSet",$"{x} {y}");
    private static void WindowSize(int w,int h){if(w<1||h<1||w>32768||h>32768)throw new ArgumentOutOfRangeException(nameof(w));}
    public bool windowSetSize(int w,int h){WindowSize(w,h);return Wset("sizeSet",$"{w} {h}");}
    public bool windowSetRectangle(int x,int y,int w,int h){WindowSize(w,h);return Wset("rectangleSet",$"{x} {y} {w} {h}");}
    public bool windowCenter()=>Wset("center");
    public bool windowDefault()=>Wset("default");
    public float windowMouseGetX()=>(float)Wget("mouseX");
    public float windowMouseGetY()=>(float)Wget("mouseY");
    public bool windowMouseSet(float x,float y){if(!float.IsFinite(x)||!float.IsFinite(y))throw new ArgumentOutOfRangeException(nameof(x));return Wset("mouseSet",Wn(x)+" "+Wn(y));}
    public int windowGetX()=>(int)Wget("x");
    public int windowGetY()=>(int)Wget("y");
    public int windowGetWidth()=>(int)Wget("width");
    public int windowGetHeight()=>(int)Wget("height");
}
