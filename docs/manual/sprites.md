# Sprite assignment and random values

<pre class="reference">Random integers
RandomRange(int min, int max) returns an int chosen randomly between min and max,
including both limits. Available in Entity events and Level creation code.
Example: var number = RandomRange(0, 10); // any whole number from 0 through 10
Example: var spawnX = RandomRange(0, 900); CreateEntity(&quot;strawberry&quot;, spawnX, 20);
Equal limits return that value. Negative limits are supported. min &gt; max raises
an error. Limits must be integers; decimal random values are not supported by
this command. Each call draws a new value; repeats are possible. Random values
are not reproducible across runs and are not intended for cryptographic use.
A var declared in Game Loop is local and gets a fresh value each time that line
runs; use a condition when a new draw should happen only on a particular event.

Selecting exact sprite-sheet rows and columns
Sprite(string sprite, int row, int firstColumn, int lastColumn = 0)
Assigns a saved Sprite and selects frames using 1-based row and column numbers.
Omit lastColumn (or use 0) to display only firstColumn. Supply lastColumn to
animate the inclusive column range at the Sprite&#x27;s saved FPS and loop setting.
Examples: Sprite(&quot;s1&quot;, 2, 1); displays row 2, column 1.
Sprite(&quot;s1&quot;, 3, 1, 6); animates row 3, columns 1 through 6.
The Sprite&#x27;s frame size, starting pixel offsets and gaps define the exact crop;
this command does not guess or resize frames. Returns nothing. Nonpositive row
or firstColumn and reversed column ranges raise an error. Out-of-sheet selections
log an unavailable-selection error and retain the current sprite. Repeating an
identical selection preserves animation progress; a changed selection restarts.
The one-argument Sprite(sprite) restores the resource&#x27;s saved selection.
SpriteRow, SpriteFirstColumn and SpriteLastColumn report the requested selection;
0 means use the saved resource selection. Code example: if (KeyDown(Key.Left)) {
Sprite(&quot;s1&quot;, 2, 1, 6); } Collision geometry uses the first selected frame and
is rebuilt with a changed selection, preserving position and physics velocity.
Path directional-facing settings can override the displayed row; use Keep facing
for an entity whose code directly selects its direction. No dedicated jump frames
are invented; the CollisionTest player uses a single facing frame while airborne.

Sprite is the public sprite assignment command; the former ChangeSprite name is
replaced. CurrentSprite is the read-only resource name (string or null), distinct
from the Sprite(...) command. No new decimal/frame sizing behavior is implied.

Entity references and this
this is normal C#: it refers to the instance executing the current event. Example:
this.Sprite(&quot;s1&quot;, 3, 1, 6); No special declaration or command is required. Bare
Sprite(...) remains valid C#; examples may use this to make the target explicit.
FindEntity(string entity) returns EntityScript? — the first matching instance in
this running Level, in creation order, or null when none exists. Names match the
Entity resource exactly, including case. Includes this when its name matches.
FindEntities(string entity) returns EntityScript[] — a snapshot of references to
all matching instances, or an empty array. The array is a copy, not copied entities.
EntityName is a read-only string giving the instance&#x27;s Entity resource name.
Example inside Game Loop:
var enemy = this.FindEntity(&quot;enemy&quot;);
if (enemy != null) { enemy.Sprite(&quot;enemySheet&quot;, 2, 1, 6); }
Other public properties/commands work on the reference: enemy.X, enemy.SpeedX,
enemy.SetPosition(200, 100). These affect that instance. Calling enemy.KeyDown(...)
queries shared input; it does not simulate a key or run an event. References expose
the base Entity API, not arbitrary fields of a derived gameplay class.
All initial instances register before On Spawn callbacks, including entities with
no custom script. An On Spawn lookup can find later-created Level instances, but
those instances&#x27; own On Spawn callbacks may not have run yet. Commands execute in
creation/event order; a target&#x27;s later code can overwrite an earlier assignment.
A local var lasts only within that event invocation. Look up again in another
Game Loop frame. No runtime spawning/destruction or cross-Level references are
introduced by this feature. Null must be checked before dereferencing a missing
instance. C# does not require this; it is our explicit targeting style.

RandomRange(min, max) replaces the former Random command name. Both integer
limits are included. Example: var number = this.RandomRange(5, 20);

randomChoiceInt
randomChoiceInt(params int[] numbers) -&gt; int.
Picks one supplied whole number. Pass one or more integers, separated by commas;
there is no fixed argument count. Available in Entity events and Level creation.
Example: var number = this.randomChoiceInt(5, 20, 80, 100);
An int array can also be supplied. Each position is equally likely: repeated
values increase that value&#x27;s chance. One input returns itself; repeats across
calls are allowed. Empty or null inputs raise an error. Decimal inputs are not
accepted. This chooses an existing value; RandomRange chooses within an inclusive
integer interval. Renamed from RandomChoice; use the exact lowercase spelling
randomChoiceInt. No seed or reproducible random sequence is exposed.

RandomEntity — choose an entity
RandomEntity(params EntityScript[] entities) -&gt; EntityScript.
Chooses one existing entity reference from one or more supplied references. It
returns the same instance, not a copy or a newly created entity. Each supplied
position is equally likely; repeating a reference increases its chance.
Example in an Entity event:
var enemies = this.FindEntities(&quot;enemy&quot;);
if (enemies.Length &gt; 0) {
    var chosen = this.RandomEntity(enemies);
    chosen.Sprite(&quot;enemySheet&quot;, 2, 1, 6);
}
With separately obtained, non-null references:
var chosen = this.RandomEntity(enemy1, enemy2, enemy3);
An array from FindEntities can be passed directly. Empty lists, null arrays, or
any null reference raise an error; check FindEntity results before passing them.
The result supports public Entity commands/properties. The function accepts
entity instances, not resource-name strings, integers or other object types.
Local variables last within the current event invocation. No entity spawning,
cloning or cross-Level search is performed. Available in Entity events.</pre>
