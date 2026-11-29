namespace BlastGFX;
public static class RuntimePaths
{
    private static readonly Dictionary<string,PathDefinition> paths=new(StringComparer.Ordinal);
    private static readonly HashSet<string> deleted=new(StringComparer.Ordinal);
    private static int next;
    public static void Reset(){paths.Clear();deleted.Clear();next=0;}
    internal static bool Exists(string name)=>!deleted.Contains(name)&&(paths.ContainsKey(name)||(RuntimeResources.Exists?.Invoke("Paths",name)??false));
    public static PathDefinition Resolve(string name)=>Read(name);
    internal static PathDefinition Read(string name){if(!Exists(name))throw new ArgumentException("Path does not exist: "+name);if(!paths.TryGetValue(name,out var path))paths[name]=path=RuntimeResources.PathLookup?.Invoke(name)??throw new InvalidOperationException("Paths require a running Level.");return path;}
    internal static void Put(string name,PathDefinition path){paths[name]=path;deleted.Remove(name);}
    internal static string Add(PathDefinition path){string name;do{name="runtimePath"+(++next);}while(Exists(name));Put(name,path);return name;}
    internal static void Delete(string name){Read(name);paths.Remove(name);deleted.Add(name);}
}
public abstract partial class ValueCommands
{
    public void pathSetKind(string path,int kind){if(kind is not 0 and not 1)throw new ArgumentOutOfRangeException(nameof(kind));RuntimePaths.Put(path,ReadPath(path).Copy(smooth:kind==1));}
    public void pathSetClosed(string path,bool closed)=>RuntimePaths.Put(path,ReadPath(path).Copy(closed:closed));
    public void pathSetPrecision(string path,int precision)=>RuntimePaths.Put(path,ReadPath(path).Copy(precision:precision));
    public string pathAdd()=>RuntimePaths.Add(new PathDefinition(Array.Empty<PathPoint>(),allowIncomplete:true));
    public void pathDelete(string path)=>RuntimePaths.Delete(path);
    public string pathDuplicate(string path)=>RuntimePaths.Add(ReadPath(path).Copy());
    public void pathAssign(string destination,string source){ReadPath(destination);RuntimePaths.Put(destination,ReadPath(source).Copy());}
    public void pathAppend(string destination,string source){var dest=ReadPath(destination);RuntimePaths.Put(destination,dest.Copy(dest.Points.Concat(ReadPath(source).Points)));}
    public void pathAddPoint(string path,float x,float y,float speed=100){var p=ReadPath(path);RuntimePaths.Put(path,p.Copy(p.Points.Append(new(x,y,speed))));}
    private static int PointIndex(PathDefinition p,int n,bool insert=false){if(n<0||n>p.Points.Count||(n==p.Points.Count&&!insert))throw new ArgumentOutOfRangeException(nameof(n));return n;}
    public void pathInsertPoint(string path,int n,float x,float y,float speed=100){var p=ReadPath(path);var points=p.Points.ToList();points.Insert(PointIndex(p,n,true),new(x,y,speed));RuntimePaths.Put(path,p.Copy(points));}
    public void pathChangePoint(string path,int n,float x,float y,float speed=100){var p=ReadPath(path);var points=p.Points.ToArray();points[PointIndex(p,n)]=new(x,y,speed);RuntimePaths.Put(path,p.Copy(points));}
    public void pathDeletePoint(string path,int n){var p=ReadPath(path);var points=p.Points.ToList();points.RemoveAt(PointIndex(p,n));RuntimePaths.Put(path,p.Copy(points));}
    public void pathClearPoints(string path){var p=ReadPath(path);RuntimePaths.Put(path,p.Copy(Array.Empty<PathPoint>()));}
    public void pathReverse(string path){var p=ReadPath(path);RuntimePaths.Put(path,p.Copy(p.Points.Reverse()));}
    private static void TransformPath(string name,Func<PathPoint,double,double,PathPoint> transform){var p=ReadPath(name);if(p.Points.Count==0)return;double cx=((double)p.Points.Min(v=>v.X)+p.Points.Max(v=>v.X))/2,cy=((double)p.Points.Min(v=>v.Y)+p.Points.Max(v=>v.Y))/2;RuntimePaths.Put(name,p.Copy(p.Points.Select(point=>transform(point,cx,cy))));}
    public void pathMirror(string path)=>TransformPath(path,(p,cx,cy)=>p with {X=(float)(2*cx-p.X)});
    public void pathFlip(string path)=>TransformPath(path,(p,cx,cy)=>p with {Y=(float)(2*cy-p.Y)});
    public void pathRotate(string path,float angle){FinitePath(angle);double radians=angle*Math.PI/180,cos=Math.Cos(radians),sin=Math.Sin(radians);TransformPath(path,(p,cx,cy)=>p with {X=(float)(cx+(p.X-cx)*cos+(p.Y-cy)*sin),Y=(float)(cy-(p.X-cx)*sin+(p.Y-cy)*cos)});}
    private static void FinitePath(float value){if(!float.IsFinite(value))throw new ArgumentOutOfRangeException(nameof(value));}
    public void pathScale(string path,float xscale,float yscale){FinitePath(xscale);FinitePath(yscale);TransformPath(path,(p,cx,cy)=>p with {X=(float)(cx+(p.X-cx)*xscale),Y=(float)(cy+(p.Y-cy)*yscale)});}
    public void pathShift(string path,float xshift,float yshift){FinitePath(xshift);FinitePath(yshift);TransformPath(path,(p,cx,cy)=>p with {X=p.X+xshift,Y=p.Y+yshift});}
}
