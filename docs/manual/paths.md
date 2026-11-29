# Paths and sprite facing

<pre class="reference">Paths
-----
Use Path in CREATE NEW to open the grid editor. Saved resources appear under Paths
on the left; select one to reopen it. Choose a Level to use its actual width and
height in pixels. Click to append points, drag to move one, or select a point in
the list and edit X/Y. Right-click a nearby point or use Delete to remove it. Add
appends the coordinates in the X/Y controls. Undo removes the last point (not a
full edit history). Snap uses the grid size in Level pixels. Closed joins the last
point to the first. Smooth uses a sampled Catmull-Rom curve with 16 subdivisions
per segment, clamped to Level bounds. The preview and runtime use the same curve.
Save requires at least two distinct points inside the selected Level. Files are
Resources/Paths/&lt;name&gt;.ini. Points are absolute Level coordinates, not sprite
centers; they place the entity origin. Changing Level dimensions does not stretch
paths. Out-of-bounds points must be corrected before running or saving. A path is
bound to its selected Level and cannot be assigned from another Level.
AssignPath(string path, float speed, int startPoint = 0) -&gt; void
Assign the saved path to the current entity. Speed is pixels per second (not per
frame). startPoint is the control point number shown in the editor, starting at 1.
0 automatically selects the first point for positive speed or last for negative.
Negative speed travels backwards. Assignment immediately places the entity at
that starting point and restarts path progress. Call in On Spawn or a one-shot
condition, not every frame unless you intend to restart it every frame. Example:
AssignPath(&quot;patrol&quot;, 180, 1);
PathSpeed (float): signed path speed in pixels/second. 0 pauses; a nonzero value
resumes. Changing sign reverses toward the previous point. Ordinary Speed is
ignored while following a path, and its velocity is reset to zero.
PathEnd (PathEndAction): Stop (default), Restart (jump to start), Continue (repeat
the same shape offset from the last endpoint), or Reverse (travel back and forth).
Example: PathEnd = PathEndAction.Reverse;
PathRunning (bool, read-only) indicates an assigned active path, including pause.
PathFinished (bool, read-only) stays true after natural completion until a new
assignment. It is not a one-frame event. Closed completes one circuit unless an
end action repeats it. Continue can move beyond Level bounds after the first run.
PathExit(string path) -&gt; void
Stop only if this exact path name is currently assigned. Leaves the entity at its
current position, clears normal velocity, and does not mark natural completion.
if KeyPressed(Key.Space) : PathExit(&quot;patrol&quot;);
A different name or inactive path is a no-op. Names are case-sensitive.
Saved paths provide prescribed movement, not obstacle avoidance or navigation.
Regular Solid masks can block progress. Dynamic physics bodies are not suitable
for exact path following: the physics solver can deflect their motion. Choose
Physics=None for deterministic path movement. No per-point speed multipliers,
path-end callback, relative starting mode, zoom/pan or full undo history yet.
PathTest and patrol provide an example; Space exits the path.

PathTravelPause() -&gt; void
Pause the current path without changing progress or PathSpeed. PathRunning remains
true and PathPaused becomes true. Example: if KeyPressed(Key.P) : PathTravelPause();
PathTravelContinue() -&gt; void
Resume the paused path from the same position and waypoint, using its retained
PathSpeed. Example: if KeyPressed(Key.C) : PathTravelContinue();
Both commands are no-ops without an assigned path. Continue does not restart an
exited or completed path. A new AssignPath clears pause. If PathSpeed is explicitly
0, Continue leaves that speed at 0; assign a nonzero PathSpeed to move again.
PathPaused is a read-only bool for the explicit paused state.

Path movement updates Direction to the current segment angle, including smooth
curve samples. Sprite facing can follow this heading with the per-Entity Path facing setting.

Path facing
-----------
Entity &gt; Path facing: Keep preserves the image; Rotate turns the entire image
around its center to follow the path; Walking rows selects Down/Left/Right/Up
animation rows. Row numbers start at 1 and are configurable on the Entity. The
default mapping is Down 1, Left 2, Right 3, Up 4, matching our astronaut sheet.
Facing offset (degrees) adjusts artwork whose default direction is not right.
Offset is added to the counterclockwise travel angle before SDL visual rotation.
Facing is retained after pausing, completing or exiting a path. Invalid walking
row numbers fall back to the Sprite&#x27;s selected row.
PathFacing (nullable PathFacingMode) lets code override the saved Entity choice:
PathFacing = PathFacingMode.Rotate;
PathFacing = PathFacingMode.WalkingRows;
PathFacing = PathFacingMode.Keep;
PathFacing = null; restores the saved Path/Entity setting. Path movement updates its
heading along curve samples; reverse travel turns facing to the travel direction.
This is visual facing only: collision masks and physics shapes do not rotate or
change with walking rows. Use a stable body mask for characters; rotated Solid
images can therefore differ from their unrotated collision boundary.

Path grid — Sprite Facing panel
The panel to the right of the grid saves facing options with the Path. Use entity
setting is the default and preserves existing Entity settings. Keep facing leaves
the image unchanged. Rotate sprite follows travel heading, with Rotation offset
in degrees counterclockwise. Flip left / right mirrors an originally right-facing
sprite when travelling left. Directional rows selects Down, Left, Right and Up
animation rows (1-based) from the entity sprite sheet; invalid rows retain its
normal row. These options do not assume a top-down game. Example: choose Flip left
/ right for a side-view patrol, then Save. No command or return value is needed.
Code PathFacing overrides the path choice; null restores the path choice, or the
Entity choice when the path uses entity settings. PathFacingMode.FlipHorizontal
selects horizontal mirroring. PathFacingResource is the read-only name of the
last assigned path used for these settings. Facing persists after exiting a path.
Rotation and directional rows affect rendering only, not collision geometry.

Strawberry physics demo
CollisionTest contains three dynamic strawberries with gravity and solid convex
colliders, one fixed strawberry obstacle, and a static floor. Run CollisionTest
to see the fruit fall and collide. Dynamic fruit uses the alpha silhouette
approximated by a convex polygon; rotation remains locked. The ordinary
strawberry Entity now also uses Dynamic physics. No new commands are required.

Mouse input and dragging
MouseDown(MouseButton button) returns bool while held, including the press frame.
MousePressed(MouseButton button) returns bool on the initial press frame.
MouseReleased(MouseButton button) returns bool on the release frame.
MouseTapped(MouseButton button) returns bool on release after a press of at most
250 milliseconds. These queries are shared across entities for the current frame.
Buttons: MouseButton.Left, Middle, Right, X1 and X2. MouseX and MouseY are read-only
Level pixel coordinates, adjusted for game scaling; outside the displayed Level
coordinates can be outside its bounds. Focus loss cancels held input without a tap.
Example in Game Loop:
if (MousePressed(MouseButton.Left)) { MoveTowardsPoint(MouseX, MouseY, 200); }
Entity &gt; Mouse draggable enables left-button picking for Dynamic physics bodies.
CollisionTest strawberries enable it: click an opaque area, hold and drag, release
to drop. The topmost draggable body is chosen. A damped physics joint pulls the
clicked point toward the mouse, preserving collisions and gravity. It is not a
teleport and may lag behind fast mouse movements. Static bodies cannot be grabbed.
Focus loss releases the grab. There are no new grab/release script commands yet.

CollisionTest now uses four draggable dynamic strawberries; the old fixed
strawberry obstacle is no longer spawned. Mouse grab survives focus being gained
on the initial click and captures the pointer while dragging. Embedded previews
read pointer position relative to their actual child window.

CollisionTest player controls
Left and Right arrows move the player at 240 pixels/second. Up arrow or Space
jumps at 480 pixels/second upward while Grounded. Release movement keys to stop
horizontal movement. Gravity and strawberry/floor collisions use Dynamic physics.
Grounded is a read-only bool: true when a non-sensor physics contact supports this
body from below (normal within 60 degrees of vertical). It is the previous physics
step&#x27;s contact state; false for entities without Dynamic physics. Example:
if (Grounded &amp;&amp; KeyPressed(Key.Up)) { SpeedY = -480; }
Physics velocity is synchronized before Game Loop so SpeedX changes preserve fall
velocity and SpeedY can initiate a jump. The demo selects left/right walking rows
from the existing sheet, pauses on the first frame when idle, and uses that frame
in the air because the sheet contains no dedicated jump animation. No new movement
commands are introduced; Sprite, SpeedX and SpeedY handle the controls.</pre>
