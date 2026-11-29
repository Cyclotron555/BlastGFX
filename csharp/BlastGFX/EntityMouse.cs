namespace BlastGFX;
public enum MouseButton { None=0, Left=1, Middle=2, Right=3, X1=4, X2=5 }
public readonly record struct MouseTransition(MouseButton Button, bool Down, double TimeSeconds, int Clicks = 1);
public sealed record MouseFrame(float X, float Y, IEnumerable<MouseTransition> Transitions, float WheelX = 0, float WheelY = 0);
internal sealed class MouseState {
    public float X,Y,WheelX,WheelY;
    public readonly HashSet<MouseButton> Down=new(),Pressed=new(),Released=new(),Tapped=new(),Clicked=new(),DoubleClicked=new();
    public readonly Dictionary<MouseButton,double> Started=new();
    public void Update(MouseFrame? frame,bool reset) {
        Pressed.Clear();Released.Clear();Tapped.Clear();Clicked.Clear();DoubleClicked.Clear();WheelX=0;WheelY=0;
        if(reset){Down.Clear();Started.Clear();}
        if(frame is null)return;
        if(!float.IsFinite(frame.X)||!float.IsFinite(frame.Y)||!float.IsFinite(frame.WheelX)||!float.IsFinite(frame.WheelY))throw new ArgumentOutOfRangeException(nameof(frame));
        X=frame.X;Y=frame.Y;WheelX=frame.WheelX;WheelY=frame.WheelY;
        foreach(var t in frame.Transitions){
            if(t.Button==MouseButton.None||!Enum.IsDefined(t.Button)||!double.IsFinite(t.TimeSeconds))continue;
            if(t.Down){if(Down.Add(t.Button)){Pressed.Add(t.Button);if(t.Clicks==2)DoubleClicked.Add(t.Button);Started[t.Button]=t.TimeSeconds;}}
            else if(Down.Remove(t.Button)){Released.Add(t.Button);Clicked.Add(t.Button);if(Started.Remove(t.Button,out var time)&&t.TimeSeconds>=time&&t.TimeSeconds-time<=.2500001)Tapped.Add(t.Button);}
        }
    }
}
public abstract partial class EntityScript {
    internal MouseState MouseInput {get;set;}=new();
    public float mouseWheel=>MouseInput.WheelY;
    public float mouseWheelX=>MouseInput.WheelX;
    public float mouseWheelY=>MouseInput.WheelY;
    public bool mouseDown(MouseButton button=MouseButton.Left)=>MouseInput.Down.Contains(button);
    public bool mouseHeld(MouseButton button=MouseButton.Left)=>mouseDown(button);
    public bool mousePressed(MouseButton button=MouseButton.Left)=>MouseInput.Pressed.Contains(button);
    public bool mouseReleased(MouseButton button=MouseButton.Left)=>MouseInput.Released.Contains(button);
    public bool mouseClicked(MouseButton button=MouseButton.Left)=>MouseInput.Clicked.Contains(button);
    public bool mouseTapped(MouseButton button=MouseButton.Left)=>MouseInput.Tapped.Contains(button);
    public bool mouseDoubleClicked(MouseButton button=MouseButton.Left)=>MouseInput.DoubleClicked.Contains(button);
    public bool mouseWheelUp()=>mouseWheelY>0;
    public bool mouseWheelDown()=>mouseWheelY<0;
    public bool mouseWheelLeft()=>mouseWheelX<0;
    public bool mouseWheelRight()=>mouseWheelX>0;
    public MouseButton mouseButton=>MouseInput.Down.OrderBy(button=>(int)button).FirstOrDefault();
    public float mouseX=>MouseInput.X;
    public float mouseY=>MouseInput.Y;
    public float MouseX=>MouseInput.X;
    public float MouseY=>MouseInput.Y;
    public bool MouseDown(MouseButton button)=>MouseInput.Down.Contains(button);
    public bool MousePressed(MouseButton button)=>MouseInput.Pressed.Contains(button);
    public bool MouseReleased(MouseButton button)=>MouseInput.Released.Contains(button);
    public bool MouseTapped(MouseButton button)=>MouseInput.Tapped.Contains(button);
}
