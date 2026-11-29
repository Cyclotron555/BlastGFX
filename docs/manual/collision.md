# Collisions and physics

<pre class="reference">Collision masks and Entity physics
---------------------------------
Entity settings: Collision = None, Solid or Trigger; Physics = None, Static or
Dynamic; Collision mask = Alpha (default) or Rectangle. The mask preview shows
the regular collision boundary in cyan and the simplified physics hull in orange.
Alpha includes pixels with alpha &gt;= 128; transparent backgrounds are excluded.
Rectangle uses the full frame. Masks currently use the first selected frame and
stay fixed throughout animation. No custom mask editing or rotation is supported.
Regular Solid entities without physics move in pixel-sized axis steps and slide
along other Solid masks. Transparency is respected, including holes. Motion is
limited to 2048 substeps per game frame; large teleports may tunnel. Starting
inside another mask is not automatically repaired. Trigger is nonblocking; trigger
callbacks and script collision-query commands are not implemented yet.
Physics uses a convex polygon with at most eight support vertices, approximating
the selected mask. Concavities and holes are not represented. Rotation is locked
to keep the sprite aligned. The native world uses 100 pixels per meter, downward
gravity 9.81 m/s^2, a fixed 60 Hz step and four Box2D substeps. Dynamic bodies fall
and collide with other physics bodies. Static bodies stay at their positions.
Script movement of a Dynamic body is interpreted as desired velocity; native
resolved positions are sent back to scripts before the next Game Loop. Entity
Speed does not currently report the velocity caused by gravity. Regular collision
blocking and physics contacts use different shapes; mixed physics/nonphysics
interactions and script-driven teleports require further work. Collision events,
custom forces, restitution/friction controls and 3D physics are not exposed yet.
CollisionTest demonstrates the imported strawberry: use WASD to move mask_player
into the regular strawberry. A dynamic strawberry falls onto a static strawberry
and a flat floor. The floor is enabled by Physics floor=true in that demo Level&#x27;s
INI and is drawn along its bottom edge; it is not yet an editor control.
The source PNG is copied into Assets/Sprites/strawberry.png; the original is kept.

Sprite(string sprite) -&gt; void
ChangeBackground(string background) -&gt; void
Use resource names, not filenames. Both are available in Entity events. Example:
if KeyDown(Key.D) : Sprite(&quot;walk_right&quot;);
if t.JustFinished : ChangeBackground(&quot;night&quot;);
Sprite changes preserve entity position and velocity, restart the new animation,
and refresh the first-frame collision mask and convex physics shape. Repeating
the same name does not reload it or restart animation. A sprite change persists
until another call; leaving a condition does not restore the old sprite. Sprite
reports the last requested name (null before any request), not a verified asset.
Background changes replace all current layers with the selected Background, using
its display/transparency settings and the Level&#x27;s existing parallax settings.
Repeated identical requests from an entity do not reload the image. If several
entities request changes in one frame, the last changed request in creation order
wins. Background reports the last requested name, not a verified global state.
Missing resources leave the previous visible asset intact and log an error.
Loading is synchronous; these commands are not an asynchronous asset streamer.
The short if form supports a single boolean call with an identifier argument,
such as KeyDown(Key.D). Use standard C# syntax for more complex conditions.

InstanceTotal(string entity) -&gt; int
Returns the count of instances with this exact, case-sensitive Entity resource
name. Missing names return 0; empty names are rejected. Example in Game Loop:
var totalItems = InstanceTotal(&quot;strawberry&quot;);
Entity events count all Level-created instances, including ones without scripts,
and include the current instance when its resource name matches. Only this running
Level is counted, at the moment the call executes in the current frame. The
returned int is a snapshot, not a live binding. Call in Game Loop to refresh it
each frame. In Level creation code,
only CreateEntity requests already made so far are counted. Gameplay creation and
destruction are not implemented yet, so the running Level&#x27;s population is fixed.

Variable declaration and assignment
-----------------------------------
var totalItems = InstanceTotal(&quot;entity&quot;);
totalItems = 5;
var infers the type from the initial value. Later assignments must use a compatible
type. A declaration without an initial value needs an explicit type: int count;
count = 5;. Local variables belong to the current event call and are recreated
on the next call; arbitrary variables are not yet shared across events. The
special top-level Timer declaration is the documented persistent exception.</pre>
