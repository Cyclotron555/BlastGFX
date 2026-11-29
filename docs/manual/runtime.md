# Runtime, input and game state

<pre class="reference">Runtime timing and calendar properties — camelCase
Shared across Entity and Level scripts in one game process. Properties are read
without parentheses, and can use this. prefix. Units and access rules:
levelSpeed: Read/write int: shared configured Game Loop/frame cap, 0 unlimited, 1–1000 per second. Does not change movement units or physics timestep.
fps: Read-only double: measured drawn frames per second, refreshed about every half second; initially zero.
currentTime: Read-only long: monotonic milliseconds since system startup, not wall-clock time.
currentYear: Read-only local calendar year.
currentMonth: Read-only local month, 1–12.
currentDay: Read-only local day of month, 1–31.
currentWeekday: Read-only local weekday: 1 Sunday through 7 Saturday.
currentHour: Read-only local hour, 0–23.
currentMinute: Read-only local minute, 0–59.
currentSecond: Read-only local second, 0–59.
Example: this.levelSpeed = 60;
var drawingRate = this.fps;
var bootMilliseconds = this.currentTime;
var year = this.currentYear;
levelSpeed starts from the saved Game FPS setting. A script change affects the
running preview after synchronization, not the saved settings. All instances
share it; later assignments win. Game Loop and drawing currently run together,
so this is a target maximum rather than a separately scheduled fixed-rate update.
VSync, slow code or rendering can reduce the achieved rate. Physics remains fixed
at 60 Hz and movement speeds remain pixels/second. 0 means no explicit cap.
fps is calculated from completed native draws using unclamped real elapsed time,
not the capped DeltaTime value. It is 0 until the first sample. Headless/unit
runtimes have no drawn frames unless their host supplies telemetry. currentTime
uses a 64-bit system uptime counter; use DeltaTime/Timer for normal gameplay.
Local calendar reads are independent and can cross a second/date boundary; use
one dateCurrentDatetime() snapshot when components must describe one instant.
currentWeekday is 1..7, whereas dateGetWeekday intentionally remains 0..6.

Current level/background and gameEnd
level -&gt; string (read-only): current Level resource name. Example:
if (this.level == &quot;CollisionTest&quot;) { this.speed = 100; }
background -&gt; string (read-only): first successfully loaded Background layer&#x27;s
resource name, or empty string when none is displayed. Native rendering reports
changes on the next script frame. During Level construction, it is the first
configured background name, before image loading is validated. Multiple layers
still draw; this scalar identifies the primary layer, not every layer.
Example: if (this.background == &quot;b1&quot;) { this.speed = 50; }
Names are case-sensitive strings, not filenames or numeric IDs. Reading these
properties does not change levels/backgrounds. Available in Entity and Level code.
gameEnd() -&gt; void: request that the entire running game stop. In the editor this
closes the native game runner and script host and returns to editing; it does not
close BlastGFX or delete/save assets. In a standalone runner the game process
exits. Example: if (this.KeyPressed(Key.Escape)) { this.gameEnd(); return; }
The current block&#x27;s remaining C# statements still run unless it returns. Further
Entity callbacks, movement and drawing stop at the next synchronization. Repeated
calls are harmless. No process-killing command or operating-system shutdown is
performed. The request is shared by the whole game, not just this entity.

Planned save/load names (not implemented)
gameSave() is reserved for saving game state; gameLoad() for restoring it.
Save format, slots, state coverage and failure behavior will be designed later.
No working signatures or fake save/load stubs are published in Commands.txt or
IntelliSense until persistence is implemented. gameEnd does not auto-save.

lives — global game variable
lives -&gt; int (read/write). Shared by all Entity and Level scripts, not a separate
per-instance health value. Starts at 3 in a new game process. Example:
this.lives -= 1;
if (this.lives &lt;= 0) { this.gameEnd(); return; }
Assignments persist for the running game and are visible to every script. Zero
or negative values are allowed and do not automatically stop/restart the game.
No sprite collision deducts lives unless gameplay code does so. No save-state
persistence is implied; restarting the game process starts at 3 again. Reading
lives through an entity reference accesses this same global value, not its own
personal lives counter. Use a custom entity field for individual health.

score and health — global game variables
score -&gt; int (read/write), starts at 0 in a new game process.
health -&gt; int (read/write), starts at 100 in a new game process.
Like lives, each is shared across all Entity and Level scripts. Example:
this.score += 100;
this.health -= 10;
if (this.health &lt;= 0) { this.lives -= 1; this.health = 100; }
No automatic damage, health/life reset, score award or game ending is implied.
Values are not clamped and may be negative or exceed their starting values. The
example must run only on the intended event/condition to avoid repeating every
frame. No save-state persistence is implemented. enemy.health and this.health
both access the same global health; define a separate custom instance variable
(e.g. hitPoints) for independent enemy health. Restarting the game process resets
score to 0 and health to 100. level changes do not reset these shared values.

mouseX and mouseY
Read-only float properties giving the shared mouse position in Level pixels.
mouseX increases rightward; mouseY increases downward. Both use the same values
as the compatible MouseX/MouseY names. Example:
var targetX = this.mouseX;
var targetY = this.mouseY;
this.moveTowardsPoint(targetX, targetY, 200);
Native display scaling and letterboxing are accounted for. Pointer positions
outside the displayed Level may be negative or exceed its dimensions. Every
Entity sees the same mouse position; these are input coordinates, not offsets
relative to this entity. Updated before Game Loop in the native input frame.

mouseButton
Read-only MouseButton property: the currently held button, or MouseButton.None.
Example: if (this.mouseButton == MouseButton.Left) { this.speed = 100; }
Supported values: None, Left, Middle, Right, X1, X2. The value stays held across
frames until release; it is not a pressed-once event. Use MousePressed for that.
When several buttons are held, priority is Left, Middle, Right, X1, X2. Use
MouseDown(button) to test simultaneous buttons independently. All entities read
the same shared mouse state. Focus loss clears held state to None. No position,
click simulation or button reassignment occurs when reading this property.

Mouse button states and wheel — camelCase
All Entity commands return bool, default to Left when button is omitted, and
observe shared input for the current frame. Repeated polling does not consume it.
mouseDown(MouseButton button = MouseButton.Left) -&gt; bool: True while the button is held, including its first frame.
mouseHeld(MouseButton button = MouseButton.Left) -&gt; bool: Same held-state check as mouseDown.
mousePressed(MouseButton button = MouseButton.Left) -&gt; bool: True on the initial press frame.
mouseReleased(MouseButton button = MouseButton.Left) -&gt; bool: True on release of a tracked press.
mouseClicked(MouseButton button = MouseButton.Left) -&gt; bool: True when a tracked press is released, regardless of hold duration.
mouseTapped(MouseButton button = MouseButton.Left) -&gt; bool: True on release after at most 250 milliseconds.
mouseDoubleClicked(MouseButton button = MouseButton.Left) -&gt; bool: True on the second press of an SDL-recognized double-click.
mouseWheelUp() -&gt; bool: True when the net vertical wheel movement this frame is positive.
mouseWheelDown() -&gt; bool: True when the net vertical wheel movement this frame is negative.
mouseWheelLeft() -&gt; bool: True when the net horizontal wheel movement this frame is negative.
mouseWheelRight() -&gt; bool: True when the net horizontal wheel movement this frame is positive.
mouseWheel / mouseWheelY -&gt; float (read-only): signed vertical wheel delta.
mouseWheelX -&gt; float (read-only): signed horizontal wheel delta. Positive Y is
up, negative Y down; positive X right, negative X left. Deltas reset each frame
and sum all wheel events in that frame; opposite directions can cancel. Fractional
trackpad/high-resolution scrolling is preserved. These are scroll units, not
mouse coordinates, degrees or a cumulative wheel position. SDL flipped-direction
events are normalized to the signs above. Physical settings/device sensitivity
may affect the reported unit size.
Example: if (this.mousePressed(MouseButton.Left)) { this.score += 1; }
Example: if (this.mouseWheelUp()) { this.speed += 10; }
Example: var scroll = this.mouseWheel;
Clicked means a completed press/release, including a long hold or drag; it does
not guarantee release over the original sprite. Tapped adds the short-duration
limit. DoubleClicked uses SDL&#x27;s system/configured click interval and distance,
not a separate game timer. The second click still generates normal pressed and
clicked checks. None is not a real input button; checks for it return false.
Focus loss clears held buttons without generating a click/tap. Uppercase older
MouseDown/Pressed/Released/Tapped commands remain compatible; use camelCase for
new code. The wheel is independent of middle-button clicks (MouseButton.Middle).</pre>
