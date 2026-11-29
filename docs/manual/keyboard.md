# Keyboard and native APIs

<pre class="reference">KEYBOARD CHECK COMMANDS

KeyDown(Key key): true while the key is held down.
KeyPressed(Key key): true if a down transition occurred during this Step.
KeyReleased(Key key): true if an up transition occurred during this Step.
KeyTapped(Key key): true if a short press ended during this Step.
All return bool. A quick down/up pair can make both Pressed and Released true
in the same Step. Unknown keys are ignored. Key.Unknown is not a usable input.

Complete Key enum names (write Key. before each name):
Unknown, A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z, D1, D2,
D3, D4, D5, D6, D7, D8, D9, D0, Enter, Escape, Backspace, Tab, Space, Minus, Equals,
LeftBracket, RightBracket, Backslash, NonUSHash, Semicolon, Apostrophe, Grave, Comma, Period,
Slash, CapsLock, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, PrintScreen, ScrollLock,
Pause, Insert, Home, PageUp, Delete, End, PageDown, Right, Left, Down, Up, NumLock,
KeypadDivide, KeypadMultiply, KeypadMinus, KeypadPlus, KeypadEnter, Keypad1, Keypad2, Keypad3,
Keypad4, Keypad5, Keypad6, Keypad7, Keypad8, Keypad9, Keypad0, KeypadPeriod, NonUSBackslash,
Application, Power, KeypadEquals, F13, F14, F15, F16, F17, F18, F19, F20, F21, F22, F23, F24,
Execute, Help, Menu, Select, Stop, Again, Undo, Cut, Copy, Paste, Find, Mute, VolumeUp,
VolumeDown, KeypadComma, KeypadEqualsas400, International1, International2, International3,
International4, International5, International6, International7, International8, International9,
Lang1, Lang2, Lang3, Lang4, Lang5, Lang6, Lang7, Lang8, Lang9, Alterase, Sysreq, Cancel, Clear,
Prior, Return2, Separator, Out, Oper, Clearagain, Crsel, Exsel, Keypad00, Keypad000,
Thousandsseparator, Decimalseparator, Currencyunit, Currencysubunit, KeypadLeftparen,
KeypadRightparen, KeypadLeftbrace, KeypadRightbrace, KeypadTab, KeypadBackspace, KeypadA,
KeypadB, KeypadC, KeypadD, KeypadE, KeypadF, KeypadXor, KeypadPower, KeypadPercent, KeypadLess,
KeypadGreater, KeypadAmpersand, KeypadDblampersand, KeypadVerticalbar, KeypadDblverticalbar,
KeypadColon, KeypadHash, KeypadSpace, KeypadAt, KeypadExclam, KeypadMemstore, KeypadMemrecall,
KeypadMemclear, KeypadMemadd, KeypadMemsubtract, KeypadMemmultiply, KeypadMemdivide,
KeypadPlusminus, KeypadClear, KeypadClearentry, KeypadBinary, KeypadOctal, KeypadDecimal,
KeypadHexadecimal, LeftControl, LeftShift, LeftAlt, LeftSuper, RightControl, RightShift,
RightAlt, RightSuper, Mode, Sleep, Wake, ChannelIncrement, ChannelDecrement, MediaPlay,
MediaPause, MediaRecord, MediaFastForward, MediaRewind, MediaNextTrack, MediaPreviousTrack,
MediaStop, MediaEject, MediaPlayPause, MediaSelect, AcNew, AcOpen, AcClose, AcExit, AcSave,
AcPrint, AcProperties, AcSearch, AcHome, AcBack, AcForward, AcStop, AcRefresh, AcBookmarks,
Softleft, Softright, Call, Endcall

6. LOWER-LEVEL WINDOW AND PHYSICS APIs

These APIs predate the Level scripting host. They are for standalone C# programs
using the native blastgfx_core library, not commands to open extra windows inside
an Entity event. They are separate from the editor&#x27;s Vulkan Level preview.

Engine(string title, int width, int height)
Creates the basic native window bridge. Use on the main thread; only one window
is supported by this bridge at a time. Native window creation errors throw an
exception. Example: using var engine = new Engine(&quot;Example&quot;, 800, 600);

Engine.Update()
Processes window events. Call repeatedly on the main thread; returns false when
the window closes. This is not the Entity OnStep event and does not automatically
run the Level scripting system.

Engine.Dispose()
Closes the basic window and releases its native resources. A C# using statement
calls it automatically. Calling Update after disposal throws an exception.

PhysicsWorld2D(float gravityX = 0, float gravityY = -9.81f)
Creates a Box2D world through the native C API. Unlike Level sprite coordinates,
this separate API uses meters. Gravity is acceleration in meters per second squared.
Its default gravity points toward negative Y. It is not automatically connected
to Entity sprites or their pixel positions.

PhysicsWorld2D.AddBox(x, y, width, height, dynamic = true)
Creates a rectangular physics body and returns Body2D. Coordinates describe the
box center; dimensions use meters and must be positive. Dynamic boxes respond to
physics; dynamic=false creates a stationary body. Values must be finite.

PhysicsWorld2D.Step(seconds)
Advances the separate physics simulation. Use a consistent fixed interval, for
example world.Step(1f / 60f). This is a method on a physics world, not OnStep.
Invalid intervals are rejected by the native layer.

Body2D.Position
Returns a tuple (X, Y) with the body&#x27;s simulated center position in meters.
Bodies belong to their world and cannot be accessed after it is disposed.

PhysicsWorld2D.Dispose()
Releases the world and all of its bodies. Use a using statement where possible.

Physics example (standalone program):

    using BlastGFX;
    using var world = new PhysicsWorld2D();
    var ground = world.AddBox(0, -1, 20, 1, dynamic: false);
    var box = world.AddBox(0, 5, 1, 1);
    for (int i = 0; i &lt; 120; i++)
        world.Step(1f / 60f);
    Console.WriteLine(box.Position);

Advanced host support types:
ScriptRuntime.Add(entity, x, y) attaches an EntityScript, assigns its position and
calls OnCreate once. ScriptRuntime.Tick(deltaTime, transitions, resetKeyboard)
advances its Entity instances and dispatches events. These are host facilities;
game authors normally override EntityScript events instead of calling them.
KeyTransition contains Key, Down and TimeSeconds for one physical key transition.

7. TROUBLESHOOTING AND CURRENT LIMITS

Gray sprites/models or missing images: check the saved Sprite path and settings.
This engine currently draws 2D sprites; importing the Tripo GLB models is not yet
implemented. Blender artifacts created elsewhere are not game-engine resources.

No keyboard behavior: verify that the class inherits EntityScript, overrides the
correct method, is named consistently with the Entity, and that the game window
has focus. Save code and run again. OS-reserved shortcuts might never reach SDL.

Movement too fast: Move uses pixels per call, while velocity uses pixels per second.
Use Move(speed * DeltaTime, 0) or SetVelocity(speed, 0). Avoid accidentally applying
both velocity and relative movement to the same axis.

Timer never finishes: calling SetTimer with the same name every Step continually
restarts it. Start it once in OnCreate, on a key press, or after checking
!IsTimerActive(&quot;name&quot;). Timer names are case-sensitive; times use simulation seconds.

An error window reports a script exception: inspect the message and correct the
C# code. The host routes Console.WriteLine output to stderr so logging does not
corrupt its communication with the native runner. Do not block inside events;
a nonresponding script host times out after ten seconds.

Not yet implemented in the Entity runtime: Collision/Hit and Destroy events,
physics-driven Entities, Entity-event spawning/removal, animation selection,
audio commands, mouse/controller event commands, 3D model rendering, game export
and live code reload. Planned functions must not be treated as working commands.

Existing legacy classes that do not inherit EntityScript have no event callbacks.
The first unscripted sprite retains the earlier horizontal arrows/A-D fallback.
Migrate its code to EntityScript to use the new controls and events.

Documentation maintenance rule:
Whenever a command, function, event, property or behavior changes, update this Help
file in the same change. Include its signature, meaning, units, return value,
example, and any important limitations. Also list new public commands in chat.</pre>
