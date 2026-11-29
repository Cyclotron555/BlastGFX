namespace BlastGFX;

/// <summary>Native display service; initialized by the running Level host.</summary>
public static class RuntimeDisplay
{
    public static Func<string,double,double,double,double,double>? Query {get;set;}
    internal static double Call(string operation,double a=0,double b=0,double c=0,double d=0)
        =>Query?.Invoke(operation,a,b,c,d)??throw new InvalidOperationException("Display commands require the native Level runner.");
}
public abstract partial class ValueCommands
{
    public int displayGetWidth()=>(int)RuntimeDisplay.Call("width");
    public int displayGetHeight()=>(int)RuntimeDisplay.Call("height");
    public int displayGetColorDepth()=>(int)RuntimeDisplay.Call("depth");
    public double displayGetFrequency()=>RuntimeDisplay.Call("frequency");
    private static void DisplaySetting(int value,string name){if(value!=-1&&value<=0)throw new ArgumentOutOfRangeException(name,"Use a positive value or -1 to keep the current setting.");}
    private static void DisplaySettings(int width,int height,double frequency,int coldepth){DisplaySetting(width,nameof(width));DisplaySetting(height,nameof(height));DisplaySetting(coldepth,nameof(coldepth));if(!double.IsFinite(frequency)||(frequency!=-1&&frequency<=0))throw new ArgumentOutOfRangeException(nameof(frequency));}
    public bool displaySetSize(int width,int height)=>displaySetAll(width,height,-1,-1);
    public bool displaySetColorDepth(int coldepth)=>displaySetAll(-1,-1,-1,coldepth);
    public bool displaySetFrequency(double frequency)=>displaySetAll(-1,-1,frequency,-1);
    public bool displaySetAll(int width,int height,double frequency,int coldepth){DisplaySettings(width,height,frequency,coldepth);return RuntimeDisplay.Call("set",width,height,frequency,coldepth)!=0;}
    public bool displayTestAll(int width,int height,double frequency,int coldepth){DisplaySettings(width,height,frequency,coldepth);return RuntimeDisplay.Call("test",width,height,frequency,coldepth)!=0;}
    public bool displayReset()=>RuntimeDisplay.Call("reset")!=0;
    public float displayMouseGetX()=>(float)RuntimeDisplay.Call("mouseX");
    public float displayMouseGetY()=>(float)RuntimeDisplay.Call("mouseY");
    public bool displayMouseSet(float x,float y){if(!float.IsFinite(x)||!float.IsFinite(y))throw new ArgumentOutOfRangeException(nameof(x));return RuntimeDisplay.Call("mouseSet",x,y)!=0;}
}
