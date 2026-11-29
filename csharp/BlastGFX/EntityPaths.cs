using System.Globalization;
namespace BlastGFX;

public readonly record struct PathPoint(float X, float Y, float Speed = 100);
public sealed class PathDefinition
{
    public IReadOnlyList<PathPoint> Points { get; }
    public bool Closed { get; }
    public bool Smooth { get; }
    public int Precision { get; }
    private readonly float width,height;
    public PathDefinition(IEnumerable<PathPoint> points, bool closed = false, bool smooth = false, float width = float.MaxValue, float height = float.MaxValue, int precision = 4, bool allowIncomplete = false)
    {
        var copy=points.ToArray();
        if((!allowIncomplete&&copy.Length<2) || copy.Length>4096 || copy.Any(p=>!float.IsFinite(p.X)||!float.IsFinite(p.Y)||!float.IsFinite(p.Speed)||p.Speed<0||p.X<0||p.Y<0||p.X>width||p.Y>height)) throw new ArgumentException("A path needs at least two finite points.");
        if(!allowIncomplete&&!copy.Skip(1).Any(p=>p.X!=copy[0].X||p.Y!=copy[0].Y)) throw new ArgumentException("A path needs distinct points.");
        if(precision<1||precision>8)throw new ArgumentOutOfRangeException(nameof(precision));Precision=precision;Points=Array.AsReadOnly(copy); Closed=closed;Smooth=smooth;this.width=width;this.height=height;
    }
    internal PathDefinition Copy(IEnumerable<PathPoint>? points=null,bool? closed=null,bool? smooth=null,int? precision=null)=>new(points??Points,closed??Closed,smooth??Smooth,width,height,precision??Precision,true);
    internal PathPoint[] Travel(int start, int direction) {
        if(Points.Count==0)return Array.Empty<PathPoint>();
        var result=new List<PathPoint>{Points[start]};int index=start;
        int segments=Closed?Points.Count:direction>0?Points.Count-1-start:start;
        for(int i=0;i<segments;i++) {
            int next=(index+direction+Points.Count)%Points.Count;
            if(Smooth && Points.Count>2) for(int j=1;j<=(1<<Precision);j++) result.Add(Sample(direction>0?index:next,direction>0?j/(float)(1<<Precision):1-j/(float)(1<<Precision)));
            else result.Add(Points[next]);
            index=next;
        }
        return result.ToArray();
    }
    private PathPoint Sample(int segment,float t) {
        int n=Points.Count;int Index(int i)=>Closed?(i+n)%n:Math.Clamp(i,0,n-1);
        var a=Points[Index(segment-1)];var b=Points[Index(segment)];var c=Points[Index(segment+1)];var d=Points[Index(segment+2)];
        float t2=t*t,t3=t2*t;
        float Value(float p0,float p1,float p2,float p3)=>.5f*(2*p1+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t2+(-p0+3*p1-3*p2+p3)*t3);
        return new(Math.Clamp(Value(a.X,b.X,c.X,d.X),0,width),Math.Clamp(Value(a.Y,b.Y,c.Y,d.Y),0,height),b.Speed+(c.Speed-b.Speed)*t);
    }
    public static PathDefinition Load(string project, string level, string name)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        if(name.StartsWith('.') || name.IndexOfAny(new[]{'/', '\\'})>=0) throw new ArgumentException("Use a Path resource name.");
        static Dictionary<string,string> Read(string file) {
            var values=new Dictionary<string,string>(StringComparer.Ordinal); string section="";
            foreach(var raw in File.ReadLines(file)) {
                var line=raw.Trim(); if(line.Length==0 || line.StartsWith(';') || line.StartsWith('#'))continue;
                if(line.StartsWith('[')&&line.EndsWith(']')) {section=line[1..^1];continue;}
                int equals=line.IndexOf('=');if(equals>0)values[section+"/"+line[..equals].Trim()]=line[(equals+1)..].Trim();
            }
            return values;
        }
        var data=Read(System.IO.Path.Combine(project,"Resources","Paths",name+".ini"));
        if(data.GetValueOrDefault("Settings/Level")!=level) throw new InvalidOperationException("This path belongs to a different Level.");
        var dimensions=Read(System.IO.Path.Combine(project,"Resources","Levels",level+".ini"));
        float width=float.Parse(dimensions["Settings/Width (pixels)"],CultureInfo.InvariantCulture),height=float.Parse(dimensions["Settings/Height (pixels)"],CultureInfo.InvariantCulture);
        if(!float.IsFinite(width)||!float.IsFinite(height)||width<=0||height<=0)throw new InvalidDataException("Invalid Level dimensions.");
        int count=int.Parse(data["Settings/Count"],CultureInfo.InvariantCulture);
        if(count<2 || count>4096)throw new InvalidDataException("Invalid path point count.");
        var points=new List<PathPoint>();
        for(int i=1;i<=count;i++) {
            float x=float.Parse(data[$"Point {i}/X"],CultureInfo.InvariantCulture),y=float.Parse(data[$"Point {i}/Y"],CultureInfo.InvariantCulture);
            if(!float.IsFinite(x)||!float.IsFinite(y)||x<0||y<0||x>width||y>height)throw new InvalidDataException("Path point is outside the current Level.");
            float speed=float.Parse(data.GetValueOrDefault($"Point {i}/Speed","100"),CultureInfo.InvariantCulture);points.Add(new(x,y,speed));
        }
        return new(points,bool.Parse(data.GetValueOrDefault("Settings/Closed","false")),bool.Parse(data.GetValueOrDefault("Settings/Smooth","false")),width,height,int.Parse(data.GetValueOrDefault("Settings/Precision","4"),CultureInfo.InvariantCulture));
    }
}
public enum PathFacingMode { Keep, Rotate, WalkingRows, FlipHorizontal }
public enum PathEndAction { Stop, Restart, Continue, Reverse }
public abstract partial class EntityScript
{
    internal Func<string,PathDefinition>? PathLookup;
    private PathDefinition? activePath;
    private string? activePathName;
    private PathPoint[] pathTravel=Array.Empty<PathPoint>();
    private int pathPoint;
    private float pathSpeed;
    public string PathFacingResource { get; private set; } = "";
    public PathFacingMode? PathFacing { get; set; }
    public bool PathRunning => activePath != null;
    public bool PathFinished { get; private set; }
    private bool pathPaused;
    public bool PathPaused => activePath!=null && pathPaused;
    public void PathTravelPause() { if(activePath!=null) pathPaused=true; }
    public void PathTravelContinue() { if(activePath!=null) pathPaused=false; }
    public PathEndAction PathEnd { get; set; } = PathEndAction.Stop;
    public float PathSpeed {
        get=>pathSpeed;
        set {
            Finite(value);
            if(value!=0 && pathSpeed!=0 && Math.Sign(value)!=Math.Sign(pathSpeed) && activePath!=null) {
                Array.Reverse(pathTravel);pathPoint=Math.Clamp(pathTravel.Length-pathPoint,1,pathTravel.Length-1);
            }
            pathSpeed=value;
        }
    }
    public void AssignPath(string path, float speed, int startPoint = 0)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);Finite(speed);
        var definition=PathLookup?.Invoke(path) ?? throw new InvalidOperationException("Paths require a running Level.");
        if(definition.Points.Count<2||!definition.Points.Skip(1).Any(p=>p.X!=definition.Points[0].X||p.Y!=definition.Points[0].Y))throw new InvalidOperationException("A travel path needs at least two distinct points.");
        int index=startPoint==0?(speed<0?definition.Points.Count-1:0):startPoint-1;
        if(index<0||index>=definition.Points.Count)throw new ArgumentOutOfRangeException(nameof(startPoint));
        var travel=definition.Travel(index,speed<0?-1:1);
        Stop();PathFacingResource=path;activePath=definition;activePathName=path;pathTravel=travel;pathPoint=1;pathSpeed=speed;PathFinished=false;pathPaused=false;
        SetPosition(travel[0].X,travel[0].Y);
        if(travel.Length<2){Stop();PathFinished=true;}
    }
    public void PathExit(string path)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(path);
        if(activePath!=null && string.Equals(activePathName,path,StringComparison.Ordinal)) Stop();
    }
    private void AdvancePath(float seconds)
    {
        speedX=0;speedY=0;
        if(pathPaused)return;
        double budget=(double)Math.Abs(pathSpeed)*seconds;
        if(budget<=0)return;
        // Guard pathological loops; ordinary movement consumes all crossed segments.
        int limit=pathTravel.Length*2+2;
        for(int visits=0;visits<limit;visits++) {
            var target=pathTravel[pathPoint];double dx=(double)target.X-X,dy=(double)target.Y-Y,distance=double.Hypot(dx,dy);
            if(distance>0)lastDirection=NormalizeDegrees((float)(Math.Atan2(-dy,dx)*180/Math.PI));
            double factor=target.Speed/100.0;if(factor<=0)return;
            if(distance>budget*factor) {
                if(distance>0){Move((float)(dx/distance*budget*factor),(float)(dy/distance*budget*factor));}
                return;
            }
            SetPosition(target.X,target.Y);budget-=distance/factor;pathPoint++;
            if(pathPoint==pathTravel.Length) {
                if(PathEnd==PathEndAction.Stop){Stop();PathFinished=true;return;}
                double length=0;for(int i=1;i<pathTravel.Length;i++)length+=pathTravel[i].Speed<=0?double.PositiveInfinity:double.Hypot(pathTravel[i].X-pathTravel[i-1].X,pathTravel[i].Y-pathTravel[i-1].Y)/(pathTravel[i].Speed/100.0);
                if(length<=0){Stop();PathFinished=true;return;}
                if(PathEnd!=PathEndAction.Continue && budget>=length) {
                    double cycles=Math.Floor(budget/length);budget%=length;
                    if(PathEnd==PathEndAction.Reverse && cycles%2!=0)Array.Reverse(pathTravel);
                }
                if(PathEnd==PathEndAction.Reverse)Array.Reverse(pathTravel);
                else if(PathEnd==PathEndAction.Continue){var first=pathTravel[0];var last=pathTravel[^1];for(int i=0;i<pathTravel.Length;i++)pathTravel[i]=new(pathTravel[i].X+last.X-first.X,pathTravel[i].Y+last.Y-first.Y);}
                SetPosition(pathTravel[0].X,pathTravel[0].Y);pathPoint=1;
            }
            if(budget<=0)return;
        }
    }
}
