# On Spawn and Game Loop explained

## Setup once, update repeatedly

In BlastGFX's beginner workflow, **On Spawn** is the setup event. It serves the purpose you mean by “constructor”: give a newly created instance its starting state. **Game Loop** is the repeating update event.

You do **not** write a C# constructor, class, or event function in the Add Code window. Write only the event body. The engine generates the surrounding C# code. Internally, On Spawn maps to `OnCreate()` and Game Loop maps to `OnStep()`. A literal C# constructor is a separate language feature; it is not the editor event.

![Lifecycle: create an instance, run On Spawn once, then repeat input, timers, Game Loop and movement](images/lifecycle.svg)

### What is an instance?

An Entity resource is a definition: its sprite, collision settings and behavior. Creating it in a level produces an **instance** with its own position, movement and event execution. Ten strawberries can share one Entity definition while occupying ten different positions.

`this` means the instance whose event is currently running. `this.Sprite(...)` changes that instance's sprite. It does not change every instance of the Entity definition.

## Example 1: initialize the player

Select a player Entity, click **On Spawn → Add Code**, and write:

```csharp
this.Stop();
this.Sprite("s1", 3, 1, 1);
this.spriteSetAlpha(1);
```

| Code | What it does |
| --- | --- |
| `this` | Refers to the current player instance. |
| `.` | Selects a command or property on that instance. |
| `Stop()` | Stops normal scripted movement. |
| `Sprite("s1", 3, 1, 1)` | Assigns sprite resource `s1`, row 3, first column 1, last column 1. This chooses a single frame. |
| `"s1"` | A string containing the name of an existing Sprite resource. Use your actual resource name. |
| `spriteSetAlpha(1)` | Makes the sprite fully opaque. `0` is transparent; `0.5f` is half opacity. |
| `;` | Ends a statement. |

This setup runs once per newly initialized instance. It is not repeated every update. A newly created replacement instance runs its own setup.

**Why not put this setup in Game Loop?** Setting the initial sprite there on every update can override an animation selected by another condition. A starting health value placed there would repeatedly reset health instead of allowing damage to accumulate.

## Example 2: walk left or right

For this example, use an Entity with **Physics = None** and no assigned path. It demonstrates ordinary scripted motion, not a physics platformer. In the sample sheet, row 2 faces left and row 3 faces right.

Open **Game Loop → Add Code**:

```csharp
this.SetVelocity(0, 0);

if (KeyDown(Key.Right))
{
    this.SetVelocity(200, 0);
    this.Sprite("s1", 3, 1, 6);
}
else if (KeyDown(Key.Left))
{
    this.SetVelocity(-200, 0);
    this.Sprite("s1", 2, 1, 6);
}
```

### Line by line

1. `this.SetVelocity(0, 0);` sets the default velocity for this update to zero. If neither condition matches, the player stops. This does not move the player back to its starting position.
2. `if` tests a condition. It does not wait for a key: the engine reaches this line again on the next update.
3. `KeyDown(Key.Right)` returns `true` while the right arrow is held. `Key` identifies the keyboard-key enum; `Right` selects the right arrow.
4. `{` and `}` group the statements belonging to the condition.
5. `SetVelocity(200, 0)` sets horizontal speed to **200 pixels per second** and vertical speed to zero. Positive X moves right; positive Y moves down in the 2D level.
6. `Sprite("s1", 3, 1, 6)` selects row 3, columns 1–6. The Sprite resource's animation speed controls frame playback.
7. `else if` checks the left arrow only if the right-arrow condition was false.
8. `SetVelocity(-200, 0)` moves left at the same speed. The minus sign changes direction.
9. `Sprite("s1", 2, 1, 6)` selects the left-facing row.

**If both arrows are held**, right wins in this example because it is tested first. If neither is held, velocity is zero but the last selected animation remains selected. To add idle animation, use an explicit idle condition and the appropriate frame for your artwork.

The default zero-velocity line is useful here because this example chooses movement afresh every update. Do not copy it blindly into a jumping or gravity-based controller: resetting vertical velocity can cancel a jump or interfere with falling.

### Braces or colon

The event-body editor also supports the simplified colon form for a single-line condition:

```csharp
if KeyPressed(Key.Q) : this.Stop();
```

The regular C# form is:

```csharp
if (KeyPressed(Key.Q))
{
    this.Stop();
}
```

Use braces for a clear group of multiple statements. The engine translates supported simplified event-body syntax before compiling C#. Full C# source files still follow C# syntax.

## What happens on each update?

For each active scripted instance, the current C# update sequence is:

1. Set `DeltaTime` for this update and advance timer time.
2. Dispatch keyboard event callbacks and held-key callbacks.
3. Dispatch due named timers.
4. Run **Game Loop**.
5. Apply automatic scripted movement or path travel.

Destroyed instances are skipped. A request to end the game stops further game work. The native runner collects input, exchanges state with the script host, handles native rendering and physics, and draws the resulting scene. The diagram describes this conceptual cycle; rendering frequency and game-update frequency are not necessarily identical.

### An example at 60 updates per second

| Update | Input | Result of Game Loop |
| --- | --- | --- |
| 1 | Nothing held | Velocity remains `(0, 0)`. |
| 2 | Right pressed | Velocity becomes `(200, 0)` and the right-walk row is selected. |
| 3 | Right still held | The same right-walk condition is true again. |
| 4 | Right released | Neither direction condition matches, so velocity remains `(0, 0)`. |

At 60 updates per second, `DeltaTime` is approximately `1 / 60`, or `0.0167` seconds. At 200 pixels per second, automatic movement advances about **3.33 pixels** in that update. At 30 updates per second, the interval is about `0.0333` seconds and the movement is about **6.67 pixels** per update. Both aim for 200 pixels over one second, before collision or other constraints.

**Do not multiply the arguments to SetVelocity by DeltaTime.** Velocity is already in pixels per second; the engine applies elapsed time during movement. Direct position changes are different: moving an immediate distance every update needs time scaling if you want a per-second rate.

## Pressed, held and released

![Keyboard timeline showing pressed on the first update, held across updates, and released on the final update](images/key-timeline.svg)

- `KeyPressed(Key.Space)` is true on the update that observes a new press. Use it for a one-time action such as starting a timer.
- `KeyDown(Key.Space)` is true while held, including the press update. Use it for continuous movement.
- `KeyReleased(Key.Space)` is true on the update that observes the release.
- `KeyTapped(Key.Space)` identifies a short completed press; it becomes true on release, not immediately on press.

Repeated polling does not consume these states. Two instances can both observe the same keyboard press; add game-specific control logic if only one should react.

## Example 3: a delayed action

In **On Spawn**:

```csharp
this.SetTimer("fade", 2);
```

In the **Timer** event:

```csharp
if (name == "fade")
{
    this.spriteSetAlpha(0.5f);
}
```

- `SetTimer` schedules a named, one-shot timer.
- `"fade"` is its name; `2` is a delay in game-time seconds.
- `name` is provided to the Timer event so the same body can handle different named timers.
- `==` compares values. It is different from `=`, which assigns a value.
- The condition prevents another timer's completion from triggering this action.
- `0.5f` is a C# floating-point number representing half opacity.
- The timer completes on the first update at or after its due time. It does not require the machine to hit an exact wall-clock instant.

Do not put `SetTimer("fade", 2)` unconditionally in Game Loop: each update would replace the timer and push its due time forward. Start it in On Spawn or behind a one-time condition such as `KeyPressed`.

Stopping the preview stops this game-time countdown. For persistent countdown-variable syntax (`Timer t = ...` and `t--`), see the separate timer reference; do not assume an ordinary local variable is automatically shared between events.

## Local variables and persistent properties

```csharp
var walkSpeed = 200;
this.SetVelocity(walkSpeed, 0);
```

`var` asks C# to infer the local variable's type. Here, `walkSpeed` is an integer containing 200. The second statement passes that value to SetVelocity, which accepts numeric velocity arguments.

An ordinary local declared in Game Loop is created again each time that event executes. A local declared in On Spawn is not automatically available in Game Loop. Existing instance properties such as position and velocity persist between updates; they are not the same thing as local variables. BlastGFX's special Timer declaration handling is a documented exception.

## Where errors appear

Save the event body in VS Code before Run. The engine generates wrappers and builds the C# project. A missing resource name, unsupported command, wrong argument type or syntax error must be corrected before the example can behave as intended. Do not edit generated wrappers; edit the event body you opened with Add Code.

The manual deliberately keeps existing supported uppercase command spellings in these examples. New APIs use camelCase; writing a different capitalization is not automatically a valid alias.

