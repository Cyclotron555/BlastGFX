# Engine and project basics

<pre class="reference">CONTENTS
1. How the engine works
2. Starting and using the editor
3. Game resources and script structure
4. Entity events, keyboard input and movement reference
5. Timers
6. Lower-level window and physics APIs
7. Troubleshooting and current limits

1. HOW THE ENGINE WORKS

BlastGFX is a desktop game-engine prototype. Its native engine and Level runner
are written in C17. The Level runner uses SDL3&#x27;s GPU renderer with Vulkan selected.
The current Linux editor uses GTK3. Game behavior is written in C# (.NET 10).

The native runner owns the window, input collection, sprite drawing and backgrounds.
A persistent C# host loads the game&#x27;s assembly, runs Level creation code, creates
one script object for each scripted Entity instance, and executes its events.
Each update, C sends keyboard transitions to the host and receives Entity positions.
C# movement helpers currently calculate scripted motion on that side of this bridge.
The renderer then draws the sprites at their updated positions.

A resource is a reusable definition: for example, a player Entity with a Sprite.
An instance is one occurrence of that Entity inside a Level. Two instances have
separate positions, velocities, script variables and timers, even when they use
exactly the same Entity code.

A Step is a simulation update. It currently follows the preview loop; there is no
guaranteed fixed 60-Step clock. DeltaTime provides elapsed simulation seconds.
Use pixels per second for speed rather than assuming a particular frame rate.

During creation:
- The Level constructor runs and records CreateEntity requests.
- Each Entity&#x27;s C# constructor initializes its script object.
- The Level&#x27;s starting X and Y are assigned.
- OnCreate runs once for that Entity instance.

During each Entity update:
- DeltaTime is assigned and its timer clock advances.
- Pressed, Released and Tapped events run in queued transition order.
- Held runs once for every key still down.
- Due OnTimer events run.
- OnStep runs.
- SpeedX and SpeedY move the Entity automatically using DeltaTime.

Constructors and OnCreate are different: use OnCreate when you need the Level&#x27;s
assigned starting position. A class must inherit EntityScript to receive these
events. Collision and physics are not yet part of this Entity update pipeline.

2. STARTING AND USING THE EDITOR

The engine folder is /home/claudebutnaru/Dropbox/C/BlastGFX.
Open a terminal there and run:

    ./build/blastgfx_editor Games/BattleDroids

To rebuild the editor and game runner after engine changes:

    cmake -S . -B build
    cmake --build build --target blastgfx_editor -j 4

Requirements: C17 compiler, CMake, SDL3, GTK3 development libraries for this Linux
editor, Vulkan support, and .NET SDK 10. CMake can download its pinned SDL3 and
Box2D dependencies when needed. Desktop Windows/macOS portability is intended;
those platforms and the GTK editor workflow have not been verified.

Use File &gt; New Project to create a project, or use File &gt; Open Project to open an existing project. The toolbar
and welcome screen use New Project / Create New Project; the creation dialog
asks for a Project name and confirms with Create Project. Save resources
before running. Select a saved Level and choose Run; a single Level can be selected
automatically. Stop ends the preview. Run displays the game in the editor center panel. Click inside to focus keyboard
input. Stop restores the previous editor panel. Closing the editor also ends its game.
Escape belongs to your game scripts and no longer automatically stops the preview.
On Spawn, Game Loop and Timer each have Add Code buttons that open VS Code.
Save event code there, then stop and run again to rebuild it. Live code reload is not
implemented.

3. RESOURCES AND SCRIPT STRUCTURE

Sprite: an image or sprite sheet with frame sizes, animation speed and Repeat/Loop.
The editor accepts PNG, WebP and GIF and warns if no transparent pixels exist.
A checkerboard painted into an image is not real transparency. Saved Sprite
animation plays at its configured frame rate even while the Entity is stationary.

Entity: a reusable game object definition referring to a Sprite and a C# script.
Collision Solid uses the selected mask to block ordinary movement. Physics Static
and Dynamic connect the entity to the native Box2D simulation; see Collision masks.

Background: an image with display and transparency settings.

Level: dimensions, background layers and Level creation code. Background scrolling
and basic movement-linked parallax are supported; independent camera/layer controls
are not yet exposed to game scripts.

Project files:
- Game.csproj: builds the C# game.
- Resources/: saved Sprite, Entity, Background and Level settings.
- Assets/: project image assets.
- Scripts/Entities/player.cs: example Entity behavior.
- Scripts/Levels/l1.cs: example Level creation behavior.

Level creation example:

    using BlastGFX;
    namespace Game.Levels;

    public class Level_l1 : LevelScript
    {
        public Level_l1()
        {
            CreateEntity(&quot;player&quot;, 100, 250);
        }
    }

CreateEntity(string entity, float x, float y)
Records a request to create the named saved Entity at a position in pixels.
Call it from a LevelScript constructor. You may create more than one instance.
It currently returns no handle. Runtime spawning from Entity events is not connected.
Names must not be blank; coordinates must be finite. Resource names must match
saved resources. Class names are generated by the editor; avoid hand-renaming only
one side of a resource/script pair.

LevelScript.Creations
Read-only list of EntityCreation requests used by the Level host. Each request
contains Entity (name), X and Y. Ordinary game code should use CreateEntity.

4–5. ENTITY SCRIPT REFERENCE

The following reference covers all current Entity commands, properties and events.

# BlastGFX C# scripting

Entity scripts live in `Scripts/Entities/&lt;name&gt;.cs`. The engine generates a class derived from `EntityScript` from saved event bodies. The Level creates an instance with `CreateEntity(&quot;player&quot;, 100, 250)`. Each instance gets its own script object. Existing classes that do not inherit `EntityScript` still load as sprites, but must be migrated to receive events.

```csharp
using BlastGFX;
namespace Game.Entities;

public class Entity_player : EntityScript
{
    public override void OnCreate() { }

    public override void OnKeyPressed(Key key)
    {
        if (key == Key.Q)
            SetPosition(100, 250);
    }

    public override void OnKeyHeld(Key key)
    {
        if (key == Key.Right)
            Move(200 * DeltaTime, 0);
    }

    public override void OnKeyReleased(Key key) { }
    public override void OnKeyTapped(Key key) { }
    public override void OnStep() { }
}
```

## Events

- The C# constructor initializes the script object. `OnCreate()` runs once after the Level&#x27;s starting X and Y are assigned. Use OnCreate when you need position or engine properties.
- `OnKeyPressed(Key key)`: once when the key goes down; operating-system repeat is ignored.
- `OnKeyHeld(Key key)`: once per Step for each key still down, including the first Step.
- `OnKeyReleased(Key key)`: once when the key goes up.
- `OnKeyTapped(Key key)`: after release when the press lasted at most 250 milliseconds. A long hold does not tap.
- `OnStep()`: once per game update.

Each frame consumes queued transitions in order, including quick down/up pairs between updates. For each instance, press/release/tap callbacks run first, Held callbacks next, due OnTimer callbacks next, then OnStep, then automatic velocity movement. `KeyDown`, `KeyPressed`, `KeyReleased`, and `KeyTapped` can also be queried from a Step or callback; transition queries describe the whole current frame. Losing or regaining focus clears keyboard state without synthesizing taps or releases. Keys already held while focus returns need a new press; release them first.

## Movement

The origin is the top left of the Level. Positive X goes right; positive Y goes down. Solid entities resolve movement against other Solid entities using their masks.

| API | Meaning |
| --- | --- |
| `X`, `Y` | Read or set position in pixels |
| `Move(dx, dy)` | Add a displacement immediately, in pixels |
| `SetPosition(x, y)` | Set position immediately |
| `SpeedX`, `SpeedY` | Persistent automatic velocity in pixels per second |
| `SetVelocity(x, y)` | Set both velocity components |
| `Stop()` | Clear both velocity components |
| `DistanceTo(x, y)` | Distance from this instance&#x27;s origin to a point |
| `MoveTowardsPoint(x, y, speed)` | Start moving toward a point at pixels per second; continues until arrival and stops exactly at the target. Later Speed assignments override its speed. |
| `DeltaTime` | Elapsed seconds for this update; preview caps long pauses at 0.1 seconds |

For time-based relative movement use `Move(200 * DeltaTime, 0)`. Do not combine it with a nonzero SpeedX unless the two movements are intentional. The BattleDroids example uses velocity for arrows/WASD and normalizes diagonal movement.

## Keyboard keys

`Key` includes all named keys in the bundled SDL3 scancode catalogue: A–Z, D0–D9, arrows, punctuation, F1–F24, left/right modifiers, navigation, keypad, international and media keys. Examples: `Key.Q`, `Key.Space`, `Key.LeftShift`, `Key.Keypad1`, `Key.MediaPlayPause`. These represent physical positions using US keyboard labels, not text characters; keyboard text input is a separate future feature. The OS may intercept some system/media shortcuts before the game receives them. Escape is available to scripts; use the window close button or editor Stop to end the preview.

## Preview implementation and limits

The native SDL3/Vulkan runner keeps one C# host process alive, feeds it keyboard transitions each update, and receives instance positions. Script logging goes to stderr. Script exceptions are reported in the preview; a host that does not respond within 10 seconds stops the preview with an error. The fallback arrow/A-D movement remains only for the first entity without a connected EntityScript.

Collision/Hit, Destroy, mouse/controller events, runtime entity spawning from Entity scripts, and animation/audio commands are not implemented. Level creation via CreateEntity remains supported. This is a prototype process bridge; it is not yet an in-process production scripting host.

## Tests

```sh
cmake -S . -B build
cmake --build build --target blastgfx_editor blastgfx_script_bridge_test -j 4
ctest --test-dir build -R blastgfx_script_ --output-on-failure
```

References used to design this C# API:
- GameMaker keyboard input: https://manual.gamemaker.io/lts/en/GameMaker_Language/GML_Reference/Game_Input/Keyboard_Input/Keyboard_Input.htm
- GameMaker movement: https://manual.gamemaker.io/lts/en/GameMaker_Language/GML_Reference/Movement_And_Collisions/Movement/Movement.htm
- GameMaker move_towards_point: https://manual.gamemaker.io/monthly/en/GameMaker_Language/GML_Reference/Movement_And_Collisions/Movement/move_towards_point.htm

BlastGFX uses seconds for velocity and a target-clamped MoveTowardsPoint, so it intentionally differs from GameMaker&#x27;s per-Step speed and unclamped move_towards_point velocity.

## Direction, steering, grids and wrapping

Angles follow the familiar GameMaker screen convention: **0° right, 90° up, 180° left, 270° down**. Angles normalize into 0–360 degrees.

| API | Meaning | Example |
| --- | --- | --- |
| `Speed` | Read or set total velocity magnitude in pixels per second; nonnegative; preserves direction when changed. | `Speed = 200;` |
| `Direction` | Read or set movement direction in degrees; preserves speed. The last direction remains available while stopped. | `Direction = 90;` |
| `SetMotion(direction, speed)` | Set persistent movement using an angle and speed. | `SetMotion(45, 200);` |
| `AddMotion(direction, speed)` | Add a velocity vector once; useful for knockback. Calling every Step keeps accelerating. | `AddMotion(180, 80);` |
| `MoveTowardsDirection(direction, distance)` | Move by a distance in pixels immediately, leaving velocity unchanged. Multiply by DeltaTime for a speed-based displacement. | `MoveTowardsDirection(90, 100 * DeltaTime);` |
| `DirectionTo(x, y)` | Return the angle from this entity&#x27;s origin to a point. Returns current Direction when both points coincide. | `SetMotion(DirectionTo(500, 200), 120);` |
| `SnapToGrid(cellWidth, cellHeight)` | Snap the origin to the nearest grid point. Halfway coordinates round away from zero. Sizes must be positive. | `SnapToGrid(32, 32);` |
| `WrapPosition(left, top, right, bottom)` | Wrap the origin inside the rectangle, retaining overshoot even across multiple widths. Right/bottom are exclusive: x=800 wraps to x=0 for bounds 0..800. | `WrapPosition(0, 0, 800, 600);` |

Wrapping and snapping affect the entity origin, not its whole sprite. SetMotion and AddMotion do not rotate the sprite image. These helpers do not resolve collisions. WrapPosition runs immediately; if you call it in OnStep, automatic velocity is still applied afterward, so a boundary crossing caused by velocity wraps on the next Step.

## Timers

Timers are one-shot named events owned by each Entity instance. Delays use **game-time seconds**, not Step counts. Names are case-sensitive. A timer is removed before its callback runs, so it can safely be restarted there.

| Command/event | Explanation |
| --- | --- |
| `SetTimer(name, seconds)` | Start a timer, replacing any pending timer with the same name. Delay must be finite and greater than zero. |
| `CancelTimer(name)` | Cancel a timer. Returns true if a pending timer was removed. |
| `IsTimerActive(name)` | Return whether the named timer is pending. |
| `GetTimerRemaining(name)` | Return remaining seconds, or zero if inactive or already due. |
| `OnTimer(string name)` | Override this event to handle a timer finishing. |

```csharp
public override void OnCreate()
{
    SetTimer(&quot;patrol&quot;, 2.0);
}

public override void OnTimer(string name)
{
    if (name == &quot;patrol&quot;)
    {
        SetMotion(Direction + 180, 100);
        SetTimer(&quot;patrol&quot;, 2.0);
    }
}
```

Timers advance once at the start of their Entity&#x27;s update, before keyboard callbacks. Due timer callbacks run after keyboard callbacks and before OnStep. A new timer does not consume the time elapsed before it was created. Due timers run in deadline order, with ordinal name order breaking ties. A callback can cancel or replace another due timer. Restarting a timer inside its callback schedules it for a later update; long updates do not produce catch-up bursts. Timers continue during loss of keyboard focus because the game simulation continues. Preview game time caps long updates at 0.1 seconds, so these are not wall-clock reminders.

Design reference: GameMaker&#x27;s scheduled-event mechanism, adapted to named C# timers in seconds: https://manual.gamemaker.io/lts/en/GameMaker_Language/GML_Reference/Asset_Management/Instances/alarm_set.htm</pre>
