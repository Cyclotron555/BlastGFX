# Movement, conditions and entity lifetime

<pre class="reference">Lowercase entity positions
x and y are readable/writable float properties in Level pixels, with positive X
rightward and positive Y downward. this.x and this.y target the current entity;
enemy.x and enemy.y target a referenced entity. Uppercase X/Y remain compatible
aliases of the same values. Example: this.x = 100; this.y += 20;
Assignments preserve velocity and require finite numbers. Dynamic physics still
resolves collisions; property assignment does not bypass physical constraints.
These are properties rather than commands, so they are not added as function
signatures to Commands.txt. They are documented here and in IntelliSense.

Lowercase movement properties
direction and speed are read/write float aliases of Direction and Speed.
this.direction uses degrees counterclockwise: 0 right, 90 up, 180 left, 270 down.
Angles wrap into [0,360); 360 is equivalent to 0. A stopped entity remembers its
heading. Setting direction preserves speed and replaces ordinary/path movement
with velocity movement. Example: this.direction = 90; this.speed = 120;
speed is a nonnegative magnitude in pixels per second (not pixels per step).
At speed 120, one second of movement covers 120 pixels regardless of frame rate.
Setting it preserves direction; 0 stops ordinary movement. Assignments persist
until changed. A path uses PathSpeed instead and overrides normal speed while
running. A referenced entity can be targeted with enemy.direction/enemy.speed.
The lowercase names share the exact existing uppercase values and validation.

placeFree(float x, float y) -&gt; bool
Returns true if this entity&#x27;s current collision mask, placed at Level coordinates
(x,y), overlaps no other Solid entity. Does not move anything. Excludes itself;
ignores None/Trigger entities. Uses the native alpha/rectangle masks, integer
pixel placement (floor), and includes the optional solid demo floor. Example:
if (this.placeFree(this.x + 4, this.y)) { this.x += 4; }
A reference can query its own mask: enemy.placeFree(200,100). Physics bodies are
checked using their sprite masks, not Box2D&#x27;s approximate convex polygon. Visual
rotation, flipping and directional-facing rows do not transform collision masks.
Checks the candidate destination only, not a swept path. Level edges are not
walls. Collision queries use the latest native physics positions and currently
loaded masks; sprite changes and other script changes pending in this frame
are applied afterward. Use in Game Loop; On Spawn queries are not supported
because native masks are not loaded yet and raise a clear error. Missing masks
also raise an error. Finite coordinates within +/-100,000,000 pixels are required.
Each call queries the native runner synchronously; avoid pixel-scanning loops.
New gameplay API names use camelCase from now on; existing names remain valid.

for statement
for (initialization; condition; increment) { statements }
Standard C# counted loop, available in every event body and full script. It is a
statement, not a function, and returns no value. Initialization runs once; the
condition is checked before each iteration; increment runs after each completed
iteration. Example in Level On Spawn:
for (var i = 0; i &lt; 5; i++) {
    this.CreateEntity(&quot;strawberry&quot;, 100 + i * 150, 20);
}
This creates five entities, with i taking values 0 through 4. The loop variable
is local to the loop. i++ adds one; i-- subtracts one. break exits the loop;
continue skips the remaining body and proceeds to the increment/next check.
Loops can contain conditions and other loops. Braces group multiple statements;
standard C# also permits a single following statement without braces. Colon-style
for shorthand is not implemented. No callbacks or functions must be declared by
the user. Every iteration runs in the same event/frame; a loop does not wait for
another frame. In Game Loop, the complete for statement repeats each frame.
Conditions must terminate: an endless/very large loop blocks the game event and
may hit the preview host response timeout. Use Timer for activity over time.

switch statement
switch (value) { case constant: statements; break; default: statements; break; }
Standard C# selection statement, available in every event body and full script.
Evaluates value once and executes the matching case; default runs if no case
matches. Without a matching case or default, nothing runs. Returns no value.
Example in Game Loop:
var action = this.randomChoiceInt(0, 1, 2);
switch (action) {
    case 0:
        this.direction = 0;
        break;
    case 1:
        this.direction = 90;
        break;
    default:
        this.speed = 0;
        break;
}
case labels may be integer/string constants or enum values. C# pattern cases
also work. Multiple case labels can share one body. A nonempty case must end
with break, return, throw, or explicit goto case/default; it cannot accidentally
fall through into the next case. break exits the switch, not a surrounding for
loop. default is optional. Matching strings is case-sensitive. Declare reusable
variables before the switch, or use case-local braces to avoid scope conflicts.
The entire switch runs in the current event; in Game Loop it runs each frame.
The example redraws a random action each frame; use an input/timer condition
when it should run only on a particular event. switch uses native C# syntax,
not the optional colon form used for simple if statements.

with statement
with (target) { this.command(...); }
BlastGFX event-body statement that runs a block for selected Entity instances.
Targets can be an Entity resource name (all instances of that name in this Level),
an entity reference, an array from FindEntities, or this.all. A missing name,
null reference or empty array runs zero times. Each selection is snapshotted
before the block. No entity copies are made; changing this.x affects the target.
Example in an Entity Game Loop:
with (&quot;enemy&quot;) {
    this.Sprite(&quot;enemySheet&quot;, 2, 1, 6);
}
Example: var enemy = this.FindEntity(&quot;enemy&quot;); with (enemy) { this.speed = 0; }
Inside the block use explicit this. for target commands/properties. Bare calls
still follow C# enclosing-entity resolution; they are not implicitly retargeted.
Outside, this again means the original entity. Locals from outside remain usable.
Nested with blocks retarget this to their own selected entity. break ends the
selection loop; continue skips to its next entity. return exits the entire event.
The helper expands this syntax into C# during event-wrapper generation. It is
supported in Entity .code event bodies, not full .cs scripts or Level creation
code. Full scripts can use foreach over FindEntities and explicit references.
All original instances are registered before On Spawn, though later targets may
not have run their own On Spawn callback. Changes still follow normal event order.
this.other is reserved but unavailable until collision events provide that context.
Quoted text/comments are preserved as literals; this inside interpolated strings
is not retargeted. Store target values in locals before interpolating, or concatenate
this.EntityName + &quot; text&quot;. For nested lambdas, captured this is the selected entity.
with itself does not remove or create entities; entityDestroy can be called inside it.

entityDestroy() -&gt; void
Removes the targeted instance from gameplay. this.entityDestroy() targets this
entity; enemy.entityDestroy() targets a reference. Example: with (&quot;enemy&quot;) {
this.entityDestroy(); } Repeated calls are harmless. isDestroyed is a read-only
bool for retained references. FindEntity/FindEntities, counts and future with
selections exclude destroyed entities immediately. Their later input/Game Loop
callbacks and movement stop. Current C# statements continue until their block
returns: use return after self-destruction to stop the rest of that event.
The native runner removes its physics body and hides it before the next physics
step/render. Any attached grab joint is invalidated with the body. Solid/point
queries ignore destroyed instances after synchronization. A target&#x27;s destruction
is applied to native collision queries on the next host/native synchronization.
References remain objects for safe isDestroyed checks; they do not become null.
No resource file, sprite asset or other instance is deleted. Per-instance runtime
slots remain reserved until Level exit to preserve stable reference identity.

entityChange(EntityScript oldEntity, string newEntity) -&gt; EntityScript
entityChange(string oldEntity, string newEntity) -&gt; EntityScript
Replace a selected instance with a new instance of an existing Entity resource.
The string oldEntity selects the first matching live instance in this Level;
the reference form selects exactly that instance. newEntity is a resource name.
Example: var ghost = this.entityChange(this, &quot;ghostEntity&quot;);
The replacement keeps X/Y and velocity, receives the new Entity&#x27;s sprite,
collision/physics settings and script, and runs On Spawn once. It starts its
Game Loop on the next frame. The return value is the new live reference; previous
references are destroyed and can be checked with isDestroyed. Custom fields,
timers and path progress are not transferred. Same-name replacement restarts an
instance rather than doing nothing. Missing resources/targets raise an error.
No disk resource is modified. The native sprite/body changes before the next
render after script synchronization; the in-progress physics step may still use
the previous body&#x27;s settings. If replacing this, return afterward to avoid
executing further statements on the old instance. No special entityDestroy
arguments are added: destruction remains this.entityDestroy() or enemy.entityDestroy().

entityCount — integer instance count
entityCount(string entity) -&gt; int
entityCount(EntityScript entity) -&gt; int
entityCount(CollisionTarget target) -&gt; int
Returns the number of live instances in this Level. A resource-name string counts
all instances of that exact Entity type. A reference counts all instances of its
EntityName/type. this.all counts every live instance, including this. Missing
names return 0, destroyed entities are excluded, and names are case sensitive.
Example: var total = this.entityCount(&quot;enemy&quot;);
Example: var everything = this.entityCount(this.all);
Null references/blank names raise an error; other has no context yet. Counts
reflect destruction/replacement immediately in Entity events. The string overload
also works in Level On Spawn, counting creation requests recorded so far.
The result is int, not an array. Use FindEntities(&quot;enemy&quot;) separately for an
array of references, or with (&quot;enemy&quot;) to apply code to every matching instance.
InstanceTotal remains a compatible numeric count. No entities are modified.</pre>
