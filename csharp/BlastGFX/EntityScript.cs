namespace BlastGFX;

/// <summary>Per-instance game behavior. Coordinates are pixels; positive Y points down.</summary>
public abstract partial class EntityScript : MathCommands
{
    private float positionX, positionY, speedX, speedY;
    internal Func<string, int>? InstanceCounter;
    public int InstanceTotal(string entity)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(entity);
        return InstanceCounter?.Invoke(entity) ?? 0;
    }
    public string? CurrentSprite { get; private set; }
    public string? Background { get; private set; }
    public void ChangeBackground(string background)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(background);
        if (background.IndexOfAny(new[] {'/', '\\', '\r', '\n', '\t'}) >= 0 || background.StartsWith('.'))
            throw new ArgumentException("Use a Background resource name.", nameof(background));
        Background = background;
    }
    public int SpriteRow { get; private set; }
    public int SpriteFirstColumn { get; private set; }
    public int SpriteLastColumn { get; private set; }
    public void Sprite(string sprite)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(sprite);
        if (sprite.IndexOfAny(new[] {'/', '\\', '\r', '\n', '\t'}) >= 0 || sprite.StartsWith('.'))
            throw new ArgumentException("Use a Sprite resource name.", nameof(sprite));
        CurrentSprite = sprite;SpriteRow=0;SpriteFirstColumn=0;SpriteLastColumn=0;
    }
    public void Sprite(string sprite, int row, int firstColumn, int lastColumn = 0)
    {
        if(row<1 || firstColumn<1 || (lastColumn!=0 && lastColumn<firstColumn))throw new ArgumentOutOfRangeException(nameof(row), "Use a positive row and ordered positive columns.");
        Sprite(sprite);SpriteRow=row;SpriteFirstColumn=firstColumn;SpriteLastColumn=lastColumn==0?firstColumn:lastColumn;
    }
    private (float X, float Y)? movementTarget;
    internal KeyboardState Keyboard { get; set; } = new();
    public bool Grounded { get; internal set; }
    internal void SyncPhysics(float vx,float vy,bool grounded){speedX=Finite(vx);speedY=Finite(vy);Grounded=grounded;}
    public float x { get => X; set => X=value; }
    public float y { get => Y; set => Y=value; }
    public float X { get => positionX; set => positionX = Finite(value); }
    public float Y { get => positionY; set => positionY = Finite(value); }
    /// <summary>Automatic movement in pixels per second, applied after OnStep.</summary>
    public float SpeedX { get => speedX; set => SetVelocity(value, speedY); }
    public float SpeedY { get => speedY; set => SetVelocity(speedX, value); }
    /// <summary>Seconds elapsed since the last Step.</summary>
    public float DeltaTime { get; internal set; }
    public void Move(float dx, float dy) => SetPosition(X + Finite(dx), Y + Finite(dy));
    public void SetPosition(float x, float y) { var nx = Finite(x); var ny = Finite(y); X = nx; Y = ny; }
    public void SetVelocity(float x, float y) { var nx = Finite(x); var ny = Finite(y); movementTarget = null; activePath=null; activePathName=null; RememberDirection(); speedX = nx; speedY = ny; RememberDirection(); }
    public void Stop() => SetVelocity(0, 0);
    /// <summary>Distance from this instance's origin to a point, in pixels.</summary>
    public float DistanceTo(float x, float y) => (float)double.Hypot((double)Finite(x) - X, (double)Finite(y) - Y);
    /// <summary>Start moving toward a point at pixels per second. Later Speed assignments override speed.</summary>
    public void MoveTowardsPoint(float x, float y, float speed)
    {
        Finite(x); Finite(y); Finite(speed);
        if (speed < 0) throw new ArgumentOutOfRangeException(nameof(speed));
        if (X == x && Y == y) { Stop(); return; }
        SetMotion(DirectionTo(x, y), speed);
        movementTarget = (x, y);
    }
    internal void AdvanceMovement(float seconds)
    {
        if(activePath!=null) {AdvancePath(seconds);return;}
        if (movementTarget is { } target)
        {
            double dx = (double)target.X - X, dy = (double)target.Y - Y;
            double distance = double.Hypot(dx, dy), travel = (double)Speed * seconds;
            if (distance <= travel) { SetPosition(target.X, target.Y); Stop(); }
            else if (distance > 0) {
                float speed = Speed;
                SetMotion(DirectionTo(target.X, target.Y), speed);
                movementTarget = target;
                Move((float)(dx / distance * travel), (float)(dy / distance * travel));
            }
        }
        else Move(SpeedX * seconds, SpeedY * seconds);
    }
    public bool KeyDown(Key key) => Keyboard.Down.Contains(key);
    public bool KeyPressed(Key key) => Keyboard.Pressed.Contains(key);
    public bool KeyReleased(Key key) => Keyboard.Released.Contains(key);
    public bool KeyTapped(Key key) => Keyboard.Tapped.Contains(key);
    public virtual void OnCreate() { }
    public virtual void OnStep() { }
    public virtual void OnKeyPressed(Key key) { }
    /// <summary>Called once per Step for each down key, including its first Step.</summary>
    public virtual void OnKeyHeld(Key key) { }
    public virtual void OnKeyReleased(Key key) { }
    /// <summary>Called after release for a press lasting at most 250 milliseconds.</summary>
    public virtual void OnKeyTapped(Key key) { }
    private static float Finite(float value) => float.IsFinite(value) ? value : throw new ArgumentOutOfRangeException(nameof(value), "Movement values must be finite.");
}

public readonly record struct KeyTransition(Key Key, bool Down, double TimeSeconds);

internal sealed class KeyboardState
{
    public readonly HashSet<Key> Down = new(), Pressed = new(), Released = new(), Tapped = new();
    public readonly Dictionary<Key, double> Started = new();
}

/// <summary>Shared keyboard frame and per-instance event dispatch for the preview runtime.</summary>
public sealed class ScriptRuntime
{
    private readonly KeyboardState keyboard = new();
    private readonly MouseState mouse = new();
    private readonly GamepadState gamepads = new();
    private readonly List<EntityScript> entities = new();
    private readonly HashSet<EntityScript> initialized = new();
    private readonly Func<string,int>? instanceCounter;
    private readonly Dictionary<string,int> instanceCounts = new(StringComparer.Ordinal);
    public Func<EntityScript,string,EntityScript>? ChangeEntityQuery { get; set; }
    public Func<EntityScript,string,float,float,float,float,object?,double[]>? CollisionQuery { get; set; }
    public Func<EntityScript,float,float,bool>? PlaceFreeQuery { get; set; }
    public Func<string,PathDefinition>? PathResolver { get; set; }
    public ScriptRuntime(Func<string,int>? instanceCounter = null) => this.instanceCounter = instanceCounter;
    public void SynchronizePhysics(EntityScript entity,float velocityX,float velocityY,bool grounded) => entity.SyncPhysics(velocityX,velocityY,grounded);
    public void Add(EntityScript entity, float x, float y, string? entityName = null, bool initialize = true)
    {
        ArgumentNullException.ThrowIfNull(entity);
        if (entities.Contains(entity)) throw new InvalidOperationException("This instance is already running.");
        entityName ??= entity.GetType().Name;
        ArgumentException.ThrowIfNullOrWhiteSpace(entityName);
        instanceCounts[entityName] = instanceCounts.GetValueOrDefault(entityName) + 1;
        entity.ChangeEntityQuery=(oldEntity,name)=>ChangeEntityQuery?.Invoke(oldEntity,name) ?? throw new InvalidOperationException("No Entity replacement factory configured.");
        entity.CollisionQuery=(op,a,b,c,d,target)=>CollisionQuery?.Invoke(entity,op,a,b,c,d,target) ?? throw new InvalidOperationException("No collision world is configured.");
        entity.PlaceFreeQuery=(x,y)=>PlaceFreeQuery?.Invoke(entity,x,y) ?? throw new InvalidOperationException("No collision world is configured.");
        entity.AllEntityLookup=()=>entities.Where(e=>!e.isDestroyed).ToArray();
        entity.EntityName=entityName;entity.EntityLookup=name=>entities.Where(e=>!e.isDestroyed&&e.EntityName==name).ToArray();
        entity.InstanceCounter = instanceCounter ?? (name => entities.Count(e=>!e.isDestroyed&&e.EntityName==name));
        entity.PathLookup = name => PathResolver?.Invoke(name) ?? throw new InvalidOperationException("No Path resolver is configured.");
        entity.Keyboard = keyboard;entity.MouseInput=mouse;entity.GamepadInput=gamepads;
        entity.SetPosition(x, y);
        entities.Add(entity);
        if(initialize) InitializeEntity(entity);
    }
    public void InitializeEntity(EntityScript entity){if(!RuntimeClock.Ended&&!entity.isDestroyed&&initialized.Add(entity))entity.OnCreate();}
    public void InitializeAll(){foreach(var entity in entities.ToArray())InitializeEntity(entity);}
    public void Tick(float deltaTime, IEnumerable<KeyTransition> transitions, bool resetKeyboard = false, MouseFrame? mouseFrame = null, IEnumerable<GamepadDevice>? gamepadDevices = null, IEnumerable<GamepadTransition>? gamepadTransitions = null)
    {
        if (!float.IsFinite(deltaTime) || deltaTime < 0) throw new ArgumentOutOfRangeException(nameof(deltaTime));
        mouse.Update(mouseFrame,resetKeyboard);gamepads.Update(gamepadDevices,gamepadTransitions,resetKeyboard);
        keyboard.Pressed.Clear(); keyboard.Released.Clear(); keyboard.Tapped.Clear();
        if (resetKeyboard) { keyboard.Down.Clear(); keyboard.Started.Clear(); }
        var callbacks = new List<(Key Key, int Kind)>();
        foreach (var transition in transitions)
        {
            if (!Enum.IsDefined(transition.Key) || transition.Key == Key.Unknown || !double.IsFinite(transition.TimeSeconds)) continue;
            var key = transition.Key;
            if (transition.Down)
            {
                if (!keyboard.Down.Add(key)) continue; // OS repeat is not a fresh press.
                keyboard.Started[key] = transition.TimeSeconds;
                keyboard.Pressed.Add(key); callbacks.Add((key, 0));
            }
            else if (keyboard.Down.Remove(key))
            {
                keyboard.Released.Add(key); callbacks.Add((key, 1));
                if (keyboard.Started.Remove(key, out var start) && transition.TimeSeconds >= start && transition.TimeSeconds - start <= 0.2500001)
                { keyboard.Tapped.Add(key); callbacks.Add((key, 2)); }
            }
        }
        foreach (var entity in entities.ToArray())
        {
            if(RuntimeClock.Ended)break;
            if(entity.isDestroyed)continue;
            entity.DeltaTime = deltaTime;
            entity.AdvanceTimerTime(deltaTime);
            foreach (var (key, kind) in callbacks)
            {
                if(RuntimeClock.Ended||entity.isDestroyed)break;
                if (kind == 0) entity.OnKeyPressed(key);
                else if (kind == 1) entity.OnKeyReleased(key);
                else entity.OnKeyTapped(key);
            }
            foreach (var key in keyboard.Down.OrderBy(k => (int)k)){if(RuntimeClock.Ended||entity.isDestroyed)break;entity.OnKeyHeld(key);}
            if(RuntimeClock.Ended)break;
            if(entity.isDestroyed)continue;
            entity.DispatchTimers();
            if(RuntimeClock.Ended)break;
            if(entity.isDestroyed)continue;
            entity.OnStep();
            if(!RuntimeClock.Ended&&!entity.isDestroyed)entity.AdvanceMovement(deltaTime);
        }
    }
}
