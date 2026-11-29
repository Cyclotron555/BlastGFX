# Colors, windows and resource APIs

<pre class="reference">Colors (camelCase)
Colors are uint numbers packed as 0xRRGGBBAA, including alpha. For example,
0xFF0000FF is opaque red; 0xFF000080 is half-transparent red. Decimal uint
numbers work too. Channel order is RGBA, not ARGB or GameMaker&#x27;s packed BGR.
Named constants: colorWhite, colorBlack, colorRed, colorGreen, colorBlue,
colorYellow, colorCyan, colorMagenta, colorGray, colorOrange, colorTransparent.
makeColorRgb(int red, int green, int blue) -&gt; uint: opaque color, alpha 255.
makeColorRgba(int red, int green, int blue, int alpha) -&gt; uint: RGBA color.
All input channels are integers 0–255; out-of-range values throw.
makeColorHsv(int hue, int saturation, int value) -&gt; uint: opaque HSV color.
All HSV channels use 0–255. Hue 0 and 255 are red; 85 green; 170 blue.
colorGetRed/Green/Blue/Alpha(uint color) -&gt; int: extract a channel, 0–255.
colorGetHue/Saturation/Value(uint color) -&gt; int: convert RGB to HSV, 0–255.
Hue is 0 for gray; HSV conversion ignores alpha and rounds channels.
mergeColor(uint color1, uint color2, double amount) -&gt; uint: interpolate all
four RGBA channels. Amount must be finite and 0–1; 0 returns color1, 1 color2.
Interpolation uses encoded RGB channel values, not linear-light color space.
Example: var tint = makeColorRgba(30, 180, 240, 128);
Example: var mixed = mergeColor(colorRed, colorBlue, 0.5);
These color helpers work in both Entity and Level code. Drawing commands,
text rendering and drawGetPixel are still pending native rendering integration;
the helpers alone do not draw anything.

Display commands (camelCase)
These run through SDL on the native game thread. They are available in both
Level and Entity scripts. Queries can run in On Spawn: before the game window
exists they refer to the primary monitor. Once open they use the game&#x27;s monitor.
displayGetWidth() / displayGetHeight() -&gt; int: current monitor mode in pixels,
not the Level size or the embedded preview size.
displayGetColorDepth() -&gt; int: storage bits per pixel of the SDL display format (including padding).
displayGetFrequency() -&gt; double: refresh rate in Hz; preserves fractional rates.
displaySetSize(int width, int height) -&gt; bool: select a matching fullscreen mode.
displaySetColorDepth(int coldepth) -&gt; bool: select a matching pixel format.
displaySetFrequency(double frequency) -&gt; bool: select a matching refresh rate.
displaySetAll(int width, int height, double frequency, int coldepth) -&gt; bool:
select an exact supported fullscreen mode; -1 keeps each current setting.
displayTestAll(int width, int height, double frequency, int coldepth) -&gt; bool:
check the supported mode list without changing anything. Refresh tolerance .01Hz.
displayReset() -&gt; bool: restore the window&#x27;s original fullscreen mode/state and
original windowed size, captured when the native game window was created.
Setters/reset need an existing standalone window (use Game Loop); they return
false in the embedded editor preview. They do not resize the Level or change
physics timing. Mode changes enter exclusive fullscreen and may be asynchronous
on some window systems: true means SDL accepted the request, not confirmation
from a later OS event. Unsupported modes return false, including unavailable
16-bit formats. Closing the standalone game restores its desktop mode via SDL.
displayMouseGetX() / displayMouseGetY() -&gt; float: global desktop coordinates,
which can be negative on multi-monitor desktops.
displayMouseSet(float x, float y) -&gt; bool: move the desktop pointer. Requires
platform permission/support; Wayland may reject it. Coordinates must be finite.
Example: var monitorWidth = displayGetWidth();
Example: if (displayTestAll(1920, 1080, 60, -1)) { displaySetAll(1920, 1080, 60, -1); }
Example: displayReset();

Window commands (camelCase)
All window setters return bool: true means SDL accepted the request. The window
must exist: use Game Loop rather than Level creation/On Spawn. Unsupported
requests return false. Getter defaults before window creation are 0/false/empty.
windowSetVisible(bool visible) / windowGetVisible() -&gt; bool: show/hide the game
window; hidden windows do not normally receive keyboard input.
windowSetFullscreen(bool full) / windowGetFullscreen() -&gt; bool: fullscreen state.
windowSetShowBorder(bool show) / windowGetShowBorder() -&gt; bool: decorations;
getter is false during fullscreen even if decorations are configured.
windowSetShowIcons(bool show) -&gt; bool: currently always false. SDL does not
provide independent portable title-bar button control. windowGetShowIcons()
reports whether a decorated windowed title bar is configured, not individual
buttons guaranteed by the window manager.
windowSetStayOnTop(bool stay) / windowGetStayOnTop() -&gt; bool: always-on-top flag.
windowSetSizeable(bool sizeable) / windowGetSizeable() -&gt; bool: user resizing.
windowSetCaption(string caption) -&gt; bool / windowGetCaption() -&gt; string:
UTF-8 window title, maximum 4096 characters, no null characters. This changes
only the running window caption, not the saved game title in Game.ini.
windowSetCursor(int cursor) -&gt; bool / windowGetCursor() -&gt; int:
SDL system cursor number 0–19. Common values: 0 arrow, 1 text, 2 wait,
3 crosshair, 4 progress, 9 move, 10 forbidden, 11 pointing hand.
windowSetColor(uint color) -&gt; bool / windowGetColor() -&gt; uint:
RGBA clear color outside the Level drawing area. Uses makeColorRgba or named
colors; it does not change background resources. SDL logical-presentation bars
may remain black depending on the renderer. Default 0x22262CFF.
windowSetRegionScale(float scale, bool adaptWindow = false) -&gt; bool:
0 stretches; negative values fit with aspect ratio; positive values use that
scale in window-coordinate units, centered. Positive values up to 100 are
accepted; other finite values down to -100 fit. adaptWindow requests a matching
standalone window size for positive scales; the embedded preview keeps its size.
windowGetRegionScale() -&gt; float: last requested scale, initially -1. Before any
explicit scale request, saved Game Settings scaling is used instead.
windowSetPosition(int x, int y) -&gt; bool: client position in desktop coordinates.
windowSetSize(int w, int h) -&gt; bool: client size, 1–32768 window-coordinate units.
windowSetRectangle(int x, int y, int w, int h) -&gt; bool: size and position together.
windowCenter() -&gt; bool: center on the current display.
windowDefault() -&gt; bool: leave fullscreen, restore startup size and center.
windowGetX() / windowGetY() -&gt; int: client desktop position.
windowGetWidth() / windowGetHeight() -&gt; int: client size in window-coordinate
units (can differ from physical pixels on high-density screens).
windowMouseGetX() / windowMouseGetY() -&gt; float: pointer coordinates relative to
the window client area, before Level scaling. Use mouseX/mouseY for Level coords.
windowMouseSet(float x, float y) -&gt; bool: request pointer movement inside the
window, in the same client coordinates. SDL provides no success result for this
warp; true means the request was issued, not that the OS allowed it.
Embedded preview restrictions: geometry, visibility, fullscreen, decorations,
resizability and stay-on-top setters return false; the editor owns those. Color,
region scaling, cursor and pointer commands apply to the preview only. Caption
changes affect the child game&#x27;s title, not the editor&#x27;s title.
Example: windowSetCaption(&quot;BattleDroids — Wave 2&quot;);
Example: windowSetSize(1280, 720); windowCenter();
Example: windowMouseSet(windowGetWidth() / 2, windowGetHeight() / 2);
Screen redraw/refresh requests are planned as screenRedraw() / screenRefresh().
They are not yet gameplay commands: Draw events and retained-frame rendering
must be integrated before these can have their promised distinct behavior.

spriteExists(string sprite) -&gt; bool
Returns whether the current game contains Resources/Sprites/&lt;sprite&gt;.ini.
Use the saved resource name, not a numeric GameMaker index or image filename.
Names are case-sensitive on Linux. Empty names and path-like names return false.
Works in Level creation, On Spawn and Game Loop when running through the native
Level host. Standalone library callers must supply RuntimeResources.SpriteExists.
This checks existence of the sprite resource file, not whether its image loads
successfully or its frame settings are valid. It does not load or modify assets.
Example: if (spriteExists(&quot;s1&quot;)) { this.Sprite(&quot;s1&quot;, 2, 1, 6); }

Resource inspection (camelCase, saved resource names)
These query resource definitions in the current game; they do not count live
instances. All names are case-sensitive on Linux and cannot contain path parts.
Existence checks return false for missing/invalid names; missing name getters
return an empty string. Existence alone does not prove a resource is usable.
soundExists(string sound) -&gt; bool: whether the saved Sound .ini exists.
backgroundExists(string background) -&gt; bool: whether the saved Background exists.
backgroundGetName(string background) -&gt; string: its resource name, or empty.
backgroundGetWidth(string background) / backgroundGetHeight(string background)
-&gt; int: intrinsic source-image size in pixels. Return 0 if missing or unreadable.
These inspect image headers; they ignore scaling, tiling and transparency.
Example: var imageWidth = backgroundGetWidth(&quot;b1&quot;);
fontExists(string font) -&gt; bool: whether the saved Font exists.
fontGetName(string font) -&gt; string: saved resource name, or empty.
fontGetFontName(string font) -&gt; string: saved GTK/Pango font description, including
family, style and size (for example &quot;Sans Bold 16&quot;), or empty when missing.
fontGetBold(string font) / fontGetItalic(string font) -&gt; bool: read Bold,
Italic/Oblique style words in that description. Missing fonts return false.
These inspect saved settings; they do not guarantee that a font is installed.
Example: var fontDescription = fontGetFontName(&quot;hud&quot;);
Character ranges are not configurable yet: fontGetFirst/fontGetLast are pending.
entityExists(string entity) -&gt; bool: whether the saved Entity definition exists.
entityGetName(string entity) -&gt; string: saved resource name, or empty.
entityGetSprite(string entity) -&gt; string: configured default Sprite resource name,
or empty when missing. This is not an instance&#x27;s current runtime sprite.
entityGetSolid(string entity) -&gt; bool: whether default Collision is &quot;Solid&quot;.
A Trigger, None or missing Entity returns false; Physics is a separate setting.
Example: var defaultSprite = entityGetSprite(&quot;player&quot;);
Visibility/depth/persistence/parent/special-mask resource-definition queries are pending (runtime instance entityDepth is implemented):
the corresponding resource settings/runtime behavior must be implemented first.

Path inspection (camelCase)
pathExists(string path) -&gt; bool: whether a saved Path resource exists in the game.
pathGetName(string path) -&gt; string: saved name, or empty when missing.
Other path queries require a valid path assigned to the current Level; missing,
malformed or different-Level paths throw. Queries work during Level creation,
On Spawn and Game Loop. They do not assign a path or move any instance.
pathGetLength(string path) -&gt; double: travel length in Level pixels, including
the closing segment for closed paths. Smooth curves use the same configured subdivisions
per segment and Level-boundary clamping as actual path travel.
pathGetKind(string path) -&gt; int: 0 straight, 1 smooth.
pathGetClosed(string path) -&gt; bool: whether the end connects to the start.
pathGetPrecision(string path) -&gt; int: precision 1–8; curved segments use 2^precision subdivisions (default 4 gives 16). Straight segments need no samples.
pathGetNumber(string path) -&gt; int: number of saved defining control points.
pathGetPointX(string path, int n) / pathGetPointY(string path, int n) -&gt; float:
control-point coordinate, indexed from 0; invalid indices throw.
pathGetPointSpeed(string path, int n) -&gt; float: the control point speed percentage (default 100). Each travel segment uses its destination point&#x27;s factor to multiply PathSpeed; 0 stalls travel at that segment.
pathGetX(string path, double pos) / pathGetY(string path, double pos) -&gt; float:
coordinate at normalized travel distance 0–1, not a control-point number. Closed
paths return their start at 1; open paths return their end. Invalid/nonfinite
positions throw. Smooth paths use the same sampled polyline as movement.
pathGetSpeed(string path, double pos) -&gt; float: active segment destination speed percentage,
with the same position validation. Paths are cached in memory for this game run.
Example: var distance = pathGetLength(&quot;patrol&quot;);
Example: var halfwayX = pathGetX(&quot;patrol&quot;, 0.5);

levelExists(string level) -&gt; bool
Returns whether Resources/Levels/&lt;level&gt;.ini exists in the current game. This
checks a saved Level resource, not whether it is currently running or valid.
levelGetName(string level) -&gt; string
Returns its saved resource name, or empty for a missing/invalid name. Use the
read-only level property to ask which Level is currently running.
Example: if (levelExists(&quot;PathTest&quot;)) { var name = levelGetName(&quot;PathTest&quot;); }

spriteSetAlpha(float alpha) -&gt; void
Set this instance&#x27;s sprite opacity: 0 invisible, 0.5 half transparent, 1 opaque.
Only finite values in 0–1 are accepted; invalid values throw without changing
opacity. The value persists until changed, including across Sprite assignments.
It starts at 1 and multiplies the texture&#x27;s source-image alpha. Does not change
other instances sharing the resource. Read the value through spriteAlpha.
This affects rendering only: scripts, timers, path travel, collision masks and
physics remain active at alpha 0. Changes reach the native renderer in the same
Game Loop frame; On Spawn changes apply on the first rendered gameplay frame.
Example: if (this.health &lt; 25) { this.spriteSetAlpha(0.5f); }
Example: this.spriteSetAlpha(1);

backgroundSetAlpha(string background, float alpha) -&gt; bool
Set opacity for all layers using the named Background resource. Alpha is finite
0–1: 0 invisible, 1 opaque. Source-image alpha still applies. Overrides the saved
Transparency setting while this game runs; does not modify the saved resource.
Returns false for a missing resource. Can run in Level creation or On Spawn:
the request is stored and applied when matching layers are drawn, including if
that resource is loaded later. The requested alpha persists until changed.
backgroundSetAlpha(float alpha) -&gt; bool
Set all current/future background layers to this opacity and clear previous
per-resource alpha overrides. Later named calls can override individual resources.
Invisible layers still scroll; physics is unaffected. This is separate from
windowSetColor and affects backgrounds only, not sprites or the whole screen.
Example: backgroundSetAlpha(&quot;b1&quot;, 0.5f);
Example: backgroundSetAlpha(1);

entityDepth -&gt; float (read/write)
Controls drawing order among live entities. Higher values draw first, behind
lower values. Default 0; negative values place an entity in front of depth 0.
Equal depths use original creation order, with later-created instances in front.
Changing depth takes effect in the current rendered Game Loop frame. It does not
reorder script execution or physics, change position, or affect collisions.
Depth does not move entities behind Background layers or above editor controls.
Only finite values are accepted. Destroyed entities are not drawn.
Example: this.entityDepth = -100;
Example: enemy.entityDepth = 100;

Runtime path editing (camelCase)
Paths are cached per game run. Editing copies/replaces that in-memory definition;
saved .ini files are untouched. Existing travelers retain their current snapshot;
call AssignPath again to use an edited path. Point indices are zero-based. Saved
paths remain restricted to their owning Level. Runtime-created paths belong to
this run. Names/handles are strings, not GameMaker numeric resource indices.
pathSetKind(string path, int kind): 0 straight, 1 smooth; other values throw.
pathSetClosed(string path, bool closed): connect end to start or leave open.
pathSetPrecision(string path, int precision): 1–8, using 2^precision samples per
curved segment. Default 4 matches the original 16-sample engine travel.
pathAdd() -&gt; string: create an empty runtime path and return its unique name.
pathDelete(string path): remove its runtime definition; saved files are unchanged.
Already traveling instances continue their snapshot. pathExists then returns false.
pathDuplicate(string path) -&gt; string: independent copy with a new runtime name.
pathAssign(string destination, string source): replace destination with a copy of
source, including curve/closed/precision settings. Both must exist.
pathAppend(string destination, string source): append source&#x27;s defining points;
preserve destination settings. Does not insert a special linking point.
pathAddPoint(string path, float x, float y, float speed = 100): append a point.
pathInsertPoint(string path, int n, float x, float y, float speed = 100): insert
before n; n equal to point count appends.
pathChangePoint(string path, int n, float x, float y, float speed = 100): replace.
pathDeletePoint(string path, int n): remove one point.
pathClearPoints(string path): remove all points, keeping other path settings.
Point speed factors must be finite and nonnegative; 100 normal, 50 half, 200 twice.
Travel speed = abs(PathSpeed) * destination-point factor / 100. Smooth samples
interpolate factors between control points. Reverse travel follows factors on
its reversed samples. Point speed 0 stalls travel; editing/reassigning the path
or changing its point speed and reassigning can resume it.
pathReverse(string path): reverse point order, preserving each point&#x27;s speed.
pathMirror(string path): reflect X around the bounds&#x27; center.
pathFlip(string path): reflect Y around the bounds&#x27; center.
pathRotate(string path, float angle): counterclockwise degrees around that center.
pathScale(string path, float xscale, float yscale): scale about that center;
negative factors mirror, zero collapses an axis.
pathShift(string path, float xshift, float yshift): translate in Level pixels.
Transforms preserve point speeds. All coordinates/factors must be finite. Saved
paths must stay within their Level bounds; runtime paths require nonnegative
coordinates. Invalid edits throw and leave the old definition intact. Maximum
4096 control points. Empty paths are valid editing objects, with length/count 0;
position queries on empty paths throw. AssignPath requires two distinct points.
Example: var route = pathAdd();
pathAddPoint(route, 100, 100, 100);
pathAddPoint(route, 400, 100, 50);
this.AssignPath(route, 200);
Example: pathSetClosed(route, true); this.AssignPath(route, 200);
The editor still authors default speed 100 and precision 4; extra factors and
precision are currently script controls. Edited paths are not exported/saved.</pre>
