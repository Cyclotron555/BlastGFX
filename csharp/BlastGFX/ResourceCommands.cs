namespace BlastGFX;
public static class RuntimeResources
{
    public static Func<string,string,string,string>? Setting {get;set;}
    public static Func<string,PathDefinition>? PathLookup {get;set;}
    public static Func<string,bool>? SpriteExists {get;set;}
    public static Func<string,string,bool>? Exists {get;set;}
    public static Func<string,(int width,int height)>? BackgroundSize {get;set;}
}
public abstract partial class ValueCommands
{
    private static bool ResourceName(string? name)=>!string.IsNullOrWhiteSpace(name)&&name[0]!='.'&&name.IndexOfAny(new[]{'/', '\\', '\0'})<0;
    public bool spriteExists(string sprite)
    {
        if(!ResourceName(sprite))return false;
        return RuntimeResources.SpriteExists?.Invoke(sprite)??throw new InvalidOperationException("Resource queries require a running game.");
    }
    private static bool ResourceExists(string kind,string name)=>ResourceName(name)&&(RuntimeResources.Exists?.Invoke(kind,name)??throw new InvalidOperationException("Resource queries require a running game."));
    private static string ResourceSetting(string kind,string name,string key)=>ResourceExists(kind,name)?RuntimeResources.Setting?.Invoke(kind,name,key)??throw new InvalidOperationException("Resource settings require a running game."):"";
    public bool levelExists(string level)=>ResourceExists("Levels",level);
    public string levelGetName(string level)=>levelExists(level)?level:"";
    public bool fontExists(string font)=>ResourceExists("Fonts",font);
    public string fontGetName(string font)=>fontExists(font)?font:"";
    public string fontGetFontName(string font)=>ResourceSetting("Fonts",font,"Font");
    public bool fontGetBold(string font)=>fontGetFontName(font).Split(' ',StringSplitOptions.RemoveEmptyEntries).Any(word=>word.Equals("Bold",StringComparison.OrdinalIgnoreCase)||word.Equals("BoldItalic",StringComparison.OrdinalIgnoreCase));
    public bool fontGetItalic(string font)=>fontGetFontName(font).Split(' ',StringSplitOptions.RemoveEmptyEntries).Any(word=>word.Equals("Italic",StringComparison.OrdinalIgnoreCase)||word.Equals("Oblique",StringComparison.OrdinalIgnoreCase)||word.Equals("BoldItalic",StringComparison.OrdinalIgnoreCase));
    public bool entityExists(string entity)=>ResourceExists("Entities",entity);
    public string entityGetName(string entity)=>entityExists(entity)?entity:"";
    public string entityGetSprite(string entity)=>ResourceSetting("Entities",entity,"Sprite");
    public bool entityGetSolid(string entity)=>ResourceSetting("Entities",entity,"Collision")=="Solid";
    public bool pathExists(string path)=>ResourceName(path)&&RuntimePaths.Exists(path);
    public string pathGetName(string path)=>pathExists(path)?path:"";
    private static PathDefinition ReadPath(string path){if(!pathExistsStatic(path))throw new ArgumentException("Path resource does not exist.",nameof(path));return RuntimePaths.Read(path);}
    private static bool pathExistsStatic(string path)=>ResourceName(path)&&RuntimePaths.Exists(path);
    public int pathGetKind(string path)=>ReadPath(path).Smooth?1:0;
    public bool pathGetClosed(string path)=>ReadPath(path).Closed;
    public int pathGetPrecision(string path)=>ReadPath(path).Precision;
    public int pathGetNumber(string path)=>ReadPath(path).Points.Count;
    private static PathPoint ReadPathPoint(string path,int n){var p=ReadPath(path);if(n<0||n>=p.Points.Count)throw new ArgumentOutOfRangeException(nameof(n));return p.Points[n];}
    public float pathGetPointX(string path,int n)=>ReadPathPoint(path,n).X;
    public float pathGetPointY(string path,int n)=>ReadPathPoint(path,n).Y;
    public float pathGetPointSpeed(string path,int n){return ReadPathPoint(path,n).Speed;}
    private static double SegmentLength(PathPoint a,PathPoint b)=>double.Hypot((double)b.X-a.X,(double)b.Y-a.Y);
    public double pathGetLength(string path){var points=ReadPath(path).Travel(0,1);double length=0;for(int i=1;i<points.Length;i++)length+=SegmentLength(points[i-1],points[i]);return length;}
    private static PathPoint ReadPathPosition(string path,double pos){if(!double.IsFinite(pos)||pos<0||pos>1)throw new ArgumentOutOfRangeException(nameof(pos));var points=ReadPath(path).Travel(0,1);if(points.Length==0)throw new InvalidOperationException("The path is empty.");double length=0;for(int i=1;i<points.Length;i++)length+=SegmentLength(points[i-1],points[i]);double remaining=pos*length;for(int i=1;i<points.Length;i++){double segment=SegmentLength(points[i-1],points[i]);if(segment>0&&remaining<=segment){double t=remaining/segment;return new((float)(points[i-1].X+((double)points[i].X-points[i-1].X)*t),(float)(points[i-1].Y+((double)points[i].Y-points[i-1].Y)*t),points[i].Speed);}remaining-=segment;}return points[^1];}
    public float pathGetX(string path,double pos)=>ReadPathPosition(path,pos).X;
    public float pathGetY(string path,double pos)=>ReadPathPosition(path,pos).Y;
    public float pathGetSpeed(string path,double pos){return ReadPathPosition(path,pos).Speed;}
    public bool soundExists(string sound)=>ResourceExists("Sounds",sound);
    public bool backgroundExists(string background)=>ResourceExists("Backgrounds",background);
    public string backgroundGetName(string background)=>backgroundExists(background)?background:"";
    private static (int width,int height) BackgroundSize(string background)
    {
        if(!ResourceExists("Backgrounds",background))return(0,0);
        return RuntimeResources.BackgroundSize?.Invoke(background)??throw new InvalidOperationException("Background dimensions require the native Level runner.");
    }
    public int backgroundGetWidth(string background)=>BackgroundSize(background).width;
    public int backgroundGetHeight(string background)=>BackgroundSize(background).height;
}
