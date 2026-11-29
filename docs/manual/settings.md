# Sprites, game settings and timers

<pre class="reference">Sprite sheet frame detection
---------------------------
Detect Frames analyzes the selected image in the background. For transparent sheets,
it looks for repeating full cells, allowing different walking silhouettes and small
spacing variations. Alpha below 128 is ignored during detection, so faint fringes
do not join neighboring sprites. The image itself is never changed. Regular tightly
cropped bands and opaque separator grids are also supported as fallback layouts.
A successful detection sets frame width/height in pixels, starting position and gaps,
then selects row 1 and all columns. Example: the BattleDroids blue spacesuit sheet
is detected as 6 columns by 5 rows with 137 by 136 pixel cells. The sheet preview
is anchored at the left so a wide settings panel does not hide it offscreen.
Detection is an estimate: inspect the overlaid grid before Save. Irregular atlases,
touching poses, blank cells and opaque backgrounds without separators may require
manual frame size, offsets and gaps. Detection does not select walking directions
or change the player script.

Game &gt; Game Settings
--------------------
Save project-wide display settings in Game.ini. Applies on the next Run Level.
Game title: title bar text (nonempty). Defaults to the project folder name,
for example BattleDroids. A title saved in Game Settings overrides that default.
Window width/height: starting window resolution in pixels; defaults 1280 x 720,
allowed width 320–8192 and height 240–8192. Fullscreen uses the desktop display.
Frame limit: maximum game loop/render frames per second (0 = unlimited, up to
1000; default 60). DeltaTime still measures elapsed time; this is not a fixed
physics timestep. Sprite animation FPS remains separate on each Sprite.
VSync: synchronize presentation to the display (default on). The actual FPS may
be lower than the frame limit depending on refresh rate and processing speed.
Start fullscreen: launch on the desktop display (default off).
Allow window resizing: permit dragging window edges (default on).
Level display: Keep aspect ratio adds bars; Stretch fills the window; Whole-pixel
scaling uses integer scaling for pixel art. These affect presentation, not Level
coordinates or object positions. Example: a 1280 x 720 Level shown in a 1920 x
1080 window retains its 1280 x 720 game coordinates.
Missing or invalid individual settings fall back to defaults. These settings
apply to the native Level runner, not standalone Engine examples. Audio settings,
export settings and fixed physics update rates are not implemented here.

Embedded game preview
---------------------
Run and Game &gt; Run Level render the native Vulkan game inside the center workspace.
The runner and scripts remain separate processes. Click the game to use keyboard
input. Resize the editor to resize the preview; the Level display scaling setting
still controls aspect ratio. Stop restores the panel you were editing. Resource
editing and project switching require stopping first. Closing the editor stops
the runner. Window resolution, fullscreen and window resizing settings apply only
to standalone runs; the embedded preview follows the editor panel dimensions.
This Linux embedding currently requires X11 or XWayland; the editor selects X11.
A pure Wayland session without XWayland is not supported.

The workspace corner has a 2D / 3D switch. 2D returns to your previous editing
panel. 3D currently shows a clearly labeled placeholder, not a 3D renderer.
Stop a running preview before switching modes. Run selects 2D automatically.

Editor appearance: Edit &gt; Settings contains Light and Dark theme choices.
Changes apply immediately for the current editor session. The toolbar keeps the
2D / 3D workspace switch; game display options remain in Game &gt; Game Settings.

The editor keeps controls and labels concise. Instructional captions are omitted
from resource panels, previews and Settings. Help is the reference for explanations;
status messages, validation errors and unavailable-feature labels remain visible.

MoveTowardsPoint(float x, float y, float speed) returns void. Coordinates
are target Level pixels; speed is pixels per second. Call once to start, for example
MoveTowardsPoint(500, 300, 200);. Movement occurs after Game Loop using DeltaTime and clamps at
the destination. Speed = 12 overrides the previous speed while preserving the target;
Speed = 0 pauses and a later positive Speed resumes. The latest movement/speed
assignment wins. Calling MoveTowardsPoint again supplies a new speed and target.
Stop, SetVelocity, SetMotion or a Direction assignment cancels the point target. It does not perform collision checks or pathfinding. Replaces the
previous names MoveTowards and MoveTowardPosition; update old scripts to MoveTowardsPoint.

VS Code command suggestions
---------------------------
The local BlastGFX Code extension provides .code event-file command completion,
property completion, Key. enum suggestions, hover reference and parameter hints.
Ctrl+Space opens suggestions; Tab advances through inserted arguments. Level files
offer CreateEntity; Entity files offer movement, input, timers and properties.
Reload the VS Code window after first installing the extension. It is installed
locally for VS Code Insiders. This is BlastGFX API assistance, not a complete C#
language server: arbitrary user variables, C# type checking and compile errors are
not analyzed by this extension. Run still compiles the generated game code.
Speed currently persists until reassigned; automatic normal-speed resets are not
implemented. The extension source lives in tools/vscode-blastgfx.

Countdown variables
-------------------
In Entity On Spawn or Game Loop code, declare a countdown on its own line:
Timer t = 100;
The initial value is seconds. The event editor turns a top-level declaration with
an unsigned numeric literal into a persistent field, so it initializes once per
entity and remains available across all its events. Declare each name only once.
Inside Game Loop:
t--;
if t == 0 : Stop();
Each decrement subtracts the current DeltaTime and returns the same Timer; it
clamps at zero. No decrement means no countdown, and two decrements subtract twice.
The comparison is true on every frame at zero. For a single expiry action:
if t.JustFinished : Stop();
Remaining (double, seconds), Finished (bool), and JustFinished (bool for the current
frame) are read-only. Numeric conversion allows t == 0 and t &gt; 5. Assign t = 10;
to replace/reset it; the new countdown receives DeltaTime on the following frame.
Negative or non-finite initial values are rejected. Timers use game simulation
DeltaTime, not real wall time while the game is stopped.
The colon shorthand currently supports a single variable/property boolean or a
comparison to a nonnegative number, with the action on the same line. Write normal
C# braces for more complex conditions. Actions still require C# semicolons.
Persistent declarations must be top-level, standalone lines with literal numbers,
not nested in conditions, strings or comments. Level timers and arbitrary local
Timer variables are not automatically connected to the Entity runtime. Advanced
full C# scripts should declare BlastGFX.Timer as an instance field. Do not share a
mutable Timer object between entities. Named SetTimer/OnTimer remains supported.</pre>
