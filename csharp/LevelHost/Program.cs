using System.Globalization;
using System.Reflection;
using System.Text;
using BlastGFX;

var output = Console.Out;
Console.SetOut(Console.Error); // Keep game logging out of the runtime protocol.
string Encode(string value) => Convert.ToBase64String(Encoding.UTF8.GetBytes(value));
string ClassName(string name) => "Entity_" + string.Concat(name.EnumerateRunes().Select(r => r.Value < 128 && char.IsAsciiLetterOrDigit((char)r.Value) ? r.ToString() : $"_u{r.Value:X4}_"));
string Number(double value) => value.ToString("R", CultureInfo.InvariantCulture);
float Parse(string value) => float.Parse(value, CultureInfo.InvariantCulture);
try
{
    if (args.Length is < 2 or > 5) throw new ArgumentException("Expected a game assembly and Level class name.");
    bool live = args.Length >= 3 && args[2] == "--live";
    static string IniValue(string path,string section,string key){if(!File.Exists(path))return "";string current="";foreach(var raw in File.ReadLines(path)){var line=raw.Trim();if(line.StartsWith('[')&&line.EndsWith(']')){current=line[1..^1];continue;}int equals=line.IndexOf('=');if(current==section&&equals>0&&line[..equals].Trim()==key)return line[(equals+1)..].Trim();}return "";}
    RuntimePaths.Reset();
    var currentLevel=args.Length==5?args[4]:args[1].StartsWith("Level_")?args[1][6..]:args[1];
    RuntimeClock.BeginLevel(currentLevel,args.Length==5?IniValue(Path.Combine(args[3],"Resources","Levels",currentLevel+".ini"),"Background 1","Name"):"");
    if(args.Length==5){var settings=Path.Combine(args[3],"Game.ini");if(File.Exists(settings)){bool game=false;foreach(var raw in File.ReadLines(settings)){var setting=raw.Trim();if(setting.StartsWith('[')){game=setting=="[Game]";continue;}if(game&&setting.StartsWith("FPS=")&&int.TryParse(setting[4..],out var limit))RuntimeClock.LevelSpeed=limit;}}}
    if(args.Length==5)RuntimeResources.SpriteExists=name=>File.Exists(Path.Combine(args[3],"Resources","Sprites",name+".ini"));
    if(args.Length==5)RuntimeResources.Exists=(kind,name)=>File.Exists(Path.Combine(args[3],"Resources",kind,name+".ini"));
    if(args.Length==5){RuntimeResources.Setting=(kind,name,key)=>IniValue(Path.Combine(args[3],"Resources",kind,name+".ini"),"Settings",key);RuntimeResources.PathLookup=name=>PathDefinition.Load(args[3],args[4],name);}
    RuntimeResources.BackgroundSize=name=>{
        output.WriteLine("RESOURCE "+Encode(name));output.Flush();var reply=Console.ReadLine()?.Split(' ');
        if(reply is null||reply.Length!=3||reply[0]!="RESOURCE"||!int.TryParse(reply[1],out var w)||!int.TryParse(reply[2],out var h)||w<0||h<0)throw new InvalidOperationException("Invalid native background metadata response.");
        return(w,h);
    };
    RuntimeWindow.Query=(operation,arguments)=>{
        output.WriteLine("WINDOW "+operation+" "+arguments);output.Flush();
        var reply=Console.ReadLine();
        if(reply is null||!reply.StartsWith("WINDOW "))throw new InvalidOperationException("Invalid native window response.");
        return reply[7..];
    };
    RuntimeDisplay.Query=(operation,a,b,c,d)=>{
        string D(double value)=>value.ToString("R",CultureInfo.InvariantCulture);
        output.WriteLine($"DISPLAY {operation} {D(a)} {D(b)} {D(c)} {D(d)}");output.Flush();
        var reply=Console.ReadLine()?.Split(' ');
        if(reply is null||reply.Length!=2||reply[0]!="DISPLAY"||!double.TryParse(reply[1],NumberStyles.Float,CultureInfo.InvariantCulture,out var result)||!double.IsFinite(result))throw new InvalidOperationException("Invalid native display response.");
        return result;
    };
    var assembly = Assembly.LoadFrom(Path.GetFullPath(args[0]));
    var type = assembly.GetType("Game.Levels." + args[1], throwOnError: true)!;
    if (!typeof(LevelScript).IsAssignableFrom(type)) throw new InvalidOperationException("The Level class must inherit from LevelScript.");
    var level = (LevelScript)(Activator.CreateInstance(type) ?? throw new InvalidOperationException("Could not create the Level."));
    var instances = new List<(EntityCreation Spawn, EntityScript? Script)>();
    var runtime = new ScriptRuntime(name => instances.Count(pair=>pair.Spawn.Entity==name&&pair.Script?.isDestroyed!=true));
    if(args.Length==5) runtime.PathResolver = name => RuntimePaths.Resolve(name);
    runtime.ChangeEntityQuery=(oldEntity,newName)=>{
        int index=instances.FindIndex(pair=>ReferenceEquals(pair.Script,oldEntity));if(index<0)throw new ArgumentException("Entity is not in this Level.");
        if(args.Length!=5 || !File.Exists(Path.Combine(args[3],"Resources","Entities",newName+".ini")))throw new ArgumentException("Entity resource does not exist: "+newName);
        var newType=assembly.GetType("Game.Entities."+ClassName(newName));
        if(newType is not null&&!typeof(EntityScript).IsAssignableFrom(newType))throw new InvalidOperationException("Entity script must inherit EntityScript.");
        var replacement=newType is null?new PassiveEntity():(EntityScript)Activator.CreateInstance(newType)!;
        float x=oldEntity.X,y=oldEntity.Y,vx=oldEntity.SpeedX,vy=oldEntity.SpeedY;
        runtime.Add(replacement,x,y,newName,initialize:false);replacement.SetVelocity(vx,vy);oldEntity.entityDestroy();
        instances[index]=(new EntityCreation(newName,x,y),replacement);runtime.InitializeEntity(replacement);return replacement;
    };
    runtime.CollisionQuery=(entity,operation,a,b,c,d,target)=>{
        int index=instances.FindIndex(pair=>ReferenceEquals(pair.Script,entity));
        string targetCode=target switch {null when operation is "meeting" or "positionMeeting" or "distanceObject" => throw new ArgumentNullException(nameof(target)),null=>"A",string name when !string.IsNullOrWhiteSpace(name)=>"N:"+Encode(name),EntityScript reference=>"I:"+instances.FindIndex(pair=>ReferenceEquals(pair.Script,reference)),CollisionTarget.All=>"A",CollisionTarget.Other=>throw new InvalidOperationException("other requires a collision event context, which is not available yet."),_=>throw new ArgumentException("Use an entity name, reference or all.")};
        output.WriteLine($"QUERY {index} {operation} {Number(a)} {Number(b)} {Number(c)} {Number(d)} {targetCode}");output.Flush();
        var reply=Console.ReadLine()?.Split(' ');
        if(reply is null || reply.Length!=5 || reply[0]!="RESULT")throw new InvalidOperationException("Collision masks are unavailable. Use collision commands in Game Loop after Level startup.");
        return reply.Skip(1).Select(value=>double.Parse(value,CultureInfo.InvariantCulture)).ToArray();
    };
    runtime.PlaceFreeQuery=(entity,x,y)=>{
        int index=instances.FindIndex(pair=>ReferenceEquals(pair.Script,entity));
        if(index<0)throw new InvalidOperationException("Unknown entity collision query.");
        output.WriteLine($"PLACE {index} {Number(x)} {Number(y)}");output.Flush();
        return Console.ReadLine() switch {"PLACE 1"=>true,"PLACE 0"=>false,_=>throw new InvalidOperationException("Collision masks are unavailable. Use placeFree in Game Loop after Level startup.")};
    };
    foreach (var request in level.Creations)
    {
        EntityScript? script = null;
        if (live)
        {
            var entityType = assembly.GetType("Game.Entities." + ClassName(request.Entity));
            if (entityType != null && typeof(EntityScript).IsAssignableFrom(entityType))
            {
                script = (EntityScript)Activator.CreateInstance(entityType)!;
                runtime.Add(script, request.X, request.Y, request.Entity, initialize:false);
            }
            else if (entityType != null)
                throw new InvalidOperationException($"Entity {request.Entity} must inherit EntityScript.");
            else {
                script=new PassiveEntity();runtime.Add(script,request.X,request.Y,request.Entity,initialize:false);
            }
        }
        instances.Add((request, script));
    }
    if(live)runtime.InitializeAll();
    foreach(var (request,script) in instances){
        output.WriteLine($"{Encode(request.Entity)}\t{Number(script?.X ?? request.X)}\t{Number(script?.Y ?? request.Y)}" + (live ? $"\t{(script != null ? 1 : 0)}" : ""));
    }
    if (!live) return 0;
    output.WriteLine("READY"); output.Flush();
    while (Console.ReadLine() is { } line)
    {
        if (line == "QUIT") break;
        var parts = line.Split(' ', StringSplitOptions.RemoveEmptyEntries);
        if (parts.Length < 3 || parts[0] != "FRAME") throw new InvalidDataException("Invalid keyboard frame.");
        var transitions = new List<KeyTransition>();
        var pads=new List<GamepadDevice>();var padTransitions=new List<GamepadTransition>();
        var mouseTransitions=new List<MouseTransition>();float mouseX=0,mouseY=0,wheelX=0,wheelY=0;
        foreach (var token in parts.Skip(3))
        {
            if(token.StartsWith("G:")){RuntimeClock.UpdateBackground(Encoding.UTF8.GetString(Convert.FromBase64String(token[2..])));continue;}
            if(token.StartsWith("T:")){RuntimeClock.UpdateFps(double.Parse(token[2..],CultureInfo.InvariantCulture));continue;}
            var fields = token.Split(':');
            if(fields.Length==10 && fields[0]=="GP"){pads.Add(new(uint.Parse(fields[1],CultureInfo.InvariantCulture),Encoding.UTF8.GetString(Convert.FromBase64String(fields[2])),uint.Parse(fields[3],CultureInfo.InvariantCulture),fields.Skip(4).Select(Parse).ToArray()));continue;}
            if(fields.Length==5 && fields[0]=="GB"){padTransitions.Add(new(uint.Parse(fields[1],CultureInfo.InvariantCulture),(GamepadButton)int.Parse(fields[2],CultureInfo.InvariantCulture),fields[3]=="1",double.Parse(fields[4],CultureInfo.InvariantCulture)));continue;}
            if(fields.Length==3 && fields[0]=="W"){wheelX+=Parse(fields[1]);wheelY+=Parse(fields[2]);continue;}
            if(fields.Length==3 && fields[0]=="M"){mouseX=Parse(fields[1]);mouseY=Parse(fields[2]);continue;}
            if((fields.Length==4||fields.Length==5) && fields[0]=="B"){mouseTransitions.Add(new((MouseButton)int.Parse(fields[1],CultureInfo.InvariantCulture),fields[2]=="1",double.Parse(fields[3],CultureInfo.InvariantCulture),fields.Length==5?int.Parse(fields[4],CultureInfo.InvariantCulture):1));continue;}
            if((fields.Length==4 || fields.Length==7) && fields[0]=="P") {
                int index=int.Parse(fields[1],CultureInfo.InvariantCulture);
                if(index<0 || index>=instances.Count) throw new InvalidDataException("Invalid entity pose.");
                instances[index].Script?.SetPosition(Parse(fields[2]),Parse(fields[3]));if(fields.Length==7 && instances[index].Script is {} physicsScript)runtime.SynchronizePhysics(physicsScript,Parse(fields[4]),Parse(fields[5]),fields[6]=="1"); continue;
            }
            if (fields.Length != 3 || fields[0] is not ("D" or "U")) throw new InvalidDataException("Invalid key transition.");
            transitions.Add(new((Key)int.Parse(fields[1], CultureInfo.InvariantCulture), fields[0] == "D", double.Parse(fields[2], CultureInfo.InvariantCulture)));
        }
        runtime.Tick(Parse(parts[1]), transitions, parts[2] == "1",new MouseFrame(mouseX,mouseY,mouseTransitions,wheelX,wheelY),pads,padTransitions);
        output.WriteLine($"STATE {instances.Count}");
        foreach (var (spawn, script) in instances)
            output.WriteLine($"{Number(script?.X ?? spawn.X)}\t{Number(script?.Y ?? spawn.Y)}\t{Encode(script?.CurrentSprite ?? "")}\t{Encode(script?.Background ?? "")}\t{Number(script?.Direction ?? 0)}\t{(script?.PathRunning == true || script?.PathFinished == true ? 1 : 0)}\t{(script?.PathFacing is {} facing ? (int)facing : -1)}\t{Encode(script?.PathFacingResource ?? "")}\t{script?.SpriteRow ?? 0}:{script?.SpriteFirstColumn ?? 0}:{script?.SpriteLastColumn ?? 0}\t{(script?.isDestroyed==true?1:0)}\t{Encode(script?.EntityName ?? spawn.Entity)}\t{Number(script?.spriteAlpha ?? 1)}\t{Number(script?.entityDepth ?? 0)}\t{Number(script?.spriteScale ?? 1)}\t{Number(script?.physicsScale ?? 1)}\t{Number(script?.animationSpeed ?? 1)}");
        output.WriteLine($"CLOCK {RuntimeClock.LevelSpeed}");
        output.WriteLine($"END {(RuntimeClock.Ended?1:0)}");
        output.WriteLine("READY"); output.Flush();
    }
    return 0;
}
catch (Exception ex)
{
    var cause = ex is TargetInvocationException { InnerException: not null } invocation ? invocation.InnerException! : ex;
    Console.Error.WriteLine(cause);
    output.WriteLine("ERROR " + Encode(cause.ToString())); output.Flush();
    return 1;
}

sealed class PassiveEntity : EntityScript { }
