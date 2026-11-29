namespace BlastGFX;
public enum GamepadButton { A, B, X, Y, Back, Guide, Start, LeftStick, RightStick, LeftShoulder, RightShoulder, DpadUp, DpadDown, DpadLeft, DpadRight, Misc1, RightPaddle1, LeftPaddle1, RightPaddle2, LeftPaddle2, Touchpad, Misc2, Misc3, Misc4, Misc5, Misc6 }
public enum GamepadAxis { LeftX, LeftY, RightX, RightY, LeftTrigger, RightTrigger }
public sealed record GamepadDevice(uint Id,string Name,uint Buttons,float[] Axes);
public readonly record struct GamepadTransition(uint Id,GamepadButton Button,bool Down,double TimeSeconds);
internal sealed class GamepadState {
    internal GamepadDevice[] Devices=Array.Empty<GamepadDevice>();
    internal readonly HashSet<(uint,GamepadButton)> Down=new(),Pressed=new(),Released=new(),Tapped=new();
    private readonly Dictionary<(uint,GamepadButton),double> started=new();
    internal void Update(IEnumerable<GamepadDevice>? devices,IEnumerable<GamepadTransition>? events,bool reset){
        Pressed.Clear();Released.Clear();Tapped.Clear();if(devices is not null)Devices=devices.ToArray();
        var ids=Devices.Select(d=>d.Id).ToHashSet();Down.RemoveWhere(key=>!ids.Contains(key.Item1));foreach(var key in started.Keys.Where(k=>!ids.Contains(k.Item1)).ToArray())started.Remove(key);
        if(reset){Down.Clear();started.Clear();return;}
        foreach(var t in events??Array.Empty<GamepadTransition>()) {if(!ids.Contains(t.Id)||!Enum.IsDefined(t.Button)||!double.IsFinite(t.TimeSeconds))continue;var key=(t.Id,t.Button);if(t.Down){if(Down.Add(key)){Pressed.Add(key);started[key]=t.TimeSeconds;}}else if(Down.Remove(key)){Released.Add(key);if(started.Remove(key,out var time)&&t.TimeSeconds>=time&&t.TimeSeconds-time<=.2500001)Tapped.Add(key);}}
        foreach(var device in Devices)for(int button=0;button<26;button++){var key=(device.Id,(GamepadButton)button);if((device.Buttons&(1u<<button))!=0)Down.Add(key);else Down.Remove(key);}
    }
}
public abstract partial class EntityScript {
    internal GamepadState GamepadInput {get;set;}=new();
    private static float padDeadzone=.15f;
    public int gamepadCount=>GamepadInput.Devices.Length;
    public float gamepadDeadzone {get=>padDeadzone;set{Finite(value);if(value<0||value>=1)throw new ArgumentOutOfRangeException(nameof(value));padDeadzone=value;}}
    private GamepadDevice? Pad(int id){if(id<1)throw new ArgumentOutOfRangeException(nameof(id),"Gamepads start at 1.");return id<=gamepadCount?GamepadInput.Devices[id-1]:null;}
    public bool gamepadExists(int id=1)=>Pad(id) is not null;
    public string gamepadName(int id=1)=>Pad(id)?.Name??"";
    private bool PadButton(int id,GamepadButton button,HashSet<(uint,GamepadButton)> state){if(!Enum.IsDefined(button))throw new ArgumentOutOfRangeException(nameof(button));return Pad(id) is {} pad&&state.Contains((pad.Id,button));}
    public bool gamepadButtonDown(int id,GamepadButton button)=>PadButton(id,button,GamepadInput.Down);
    public bool gamepadButtonHeld(int id,GamepadButton button)=>gamepadButtonDown(id,button);
    public bool gamepadButtonPressed(int id,GamepadButton button)=>PadButton(id,button,GamepadInput.Pressed);
    public bool gamepadButtonReleased(int id,GamepadButton button)=>PadButton(id,button,GamepadInput.Released);
    public bool gamepadButtonTapped(int id,GamepadButton button)=>PadButton(id,button,GamepadInput.Tapped);
    public float gamepadAxis(int id,GamepadAxis axis){if(!Enum.IsDefined(axis))throw new ArgumentOutOfRangeException(nameof(axis));var pad=Pad(id);if(pad is null||(int)axis>=pad.Axes.Length)return 0;float value=pad.Axes[(int)axis];if(axis>=GamepadAxis.LeftTrigger)return Math.Clamp(value,0,1);float magnitude=Math.Abs(value);return magnitude<=padDeadzone?0:MathF.CopySign((magnitude-padDeadzone)/(1-padDeadzone),value);}
}
