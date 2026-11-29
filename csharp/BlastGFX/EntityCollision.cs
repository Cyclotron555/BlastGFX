namespace BlastGFX;
public enum CollisionTarget { All, Other }
public abstract partial class EntityScript
{
    internal Func<string,float,float,float,float,object?,double[]>? CollisionQuery;
    internal Func<float,float,bool>? PlaceFreeQuery;
    public CollisionTarget all => CollisionTarget.All;
    public EntityScript self => this;
    public CollisionTarget other => CollisionTarget.Other;
    private double[] Query(string command,float a=0,float b=0,float c=0,float d=0,object? target=null) {
        if(isDestroyed)throw new InvalidOperationException("This entity is destroyed.");
        Finite(a);Finite(b);Finite(c);Finite(d);
        if(Math.Abs((double)a)>100000000||Math.Abs((double)b)>100000000)throw new ArgumentOutOfRangeException(nameof(a));
        return CollisionQuery?.Invoke(command,a,b,c,d,target) ?? throw new InvalidOperationException("Collision commands require a running Level after startup.");
    }
    public bool placeFree(float x,float y)=>Query("free",x,y)[0]!=0;
    public bool placeEmpty(float x,float y)=>Query("empty",x,y)[0]!=0;
    public bool placeMeeting(float x,float y,object target)=>Query("meeting",x,y,target:target)[0]!=0;
    public bool placeSnapped(float horizontal,float vertical) {
        GridSize(horizontal,vertical);return Math.Abs(X/horizontal-Math.Round(X/horizontal))<.00001&&Math.Abs(Y/vertical-Math.Round(Y/vertical))<.00001;
    }
    private static void GridSize(float horizontal,float vertical){Finite(horizontal);Finite(vertical);if(horizontal<=0||vertical<=0)throw new ArgumentOutOfRangeException(nameof(horizontal));}
    public bool moveRandom(float horizontal,float vertical){GridSize(horizontal,vertical);var r=Query("random",X,Y,horizontal,vertical);if(r[2]!=0)SetPosition((float)r[0],(float)r[1]);return r[2]!=0;}
    public void moveSnap(float horizontal,float vertical)=>SnapToGrid(horizontal,vertical);
    public void moveWrap(bool horizontal,bool vertical,float margin=0){Finite(margin);if(margin<0)throw new ArgumentOutOfRangeException(nameof(margin));var r=Query(horizontal?(vertical?"wrapBoth":"wrapX"):vertical?"wrapY":"wrapNone",X,Y,margin);SetPosition((float)r[0],(float)r[1]);}
    public void moveTowardsPoint(float x,float y,float speed)=>MoveTowardsPoint(x,y,speed);
    private void Bounce(bool solid,bool advanced){var r=Query(solid?(advanced?"bounceSolidAdvanced":"bounceSolid"):(advanced?"bounceAllAdvanced":"bounceAll"),X,Y,SpeedX,SpeedY);if(r[2]!=0)SetVelocity((float)r[0],(float)r[1]);}
    public void moveBounceSolid(bool advanced=false)=>Bounce(true,advanced);
    public void moveBounceAll(bool advanced=false)=>Bounce(false,advanced);
    private void Contact(string operation,float direction,float maxDistance){var r=Query(operation,X,Y,direction,maxDistance);SetPosition((float)r[0],(float)r[1]);}
    public void moveContactSolid(float direction,float maxDistance=-1)=>Contact("contactSolid",direction,maxDistance);
    public void moveContactAll(float direction,float maxDistance=-1)=>Contact("contactAll",direction,maxDistance);
    public void moveOutsideSolid(float direction,float maxDistance=-1)=>Contact("outsideSolid",direction,maxDistance);
    public void moveOutsideAll(float direction,float maxDistance=-1)=>Contact("outsideAll",direction,maxDistance);
    public double distanceToPoint(float x,float y)=>Query("distancePoint",x,y)[0];
    public double distanceToObject(object target)=>Query("distanceObject",target:target)[0];
    public bool positionEmpty(float x,float y)=>Query("positionEmpty",x,y)[0]!=0;
    public bool positionMeeting(float x,float y,object target)=>Query("positionMeeting",x,y,target:target)[0]!=0;
}
