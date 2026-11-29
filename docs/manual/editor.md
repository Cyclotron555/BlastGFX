# Editor workspaces and multiplayer

<pre class="reference">Multiplayer room lobby
Open Game &gt; Multiplayer or the Multiplayer toolbar button. Choose your player
name, then Create Room, Join Room or Friends. Room names and player names accept
up to 96 UTF-8 bytes without control characters. Each room supports 2–16 players,
including its host. Default TCP port 28770 can be changed before creating a room.
Create Room starts a TCP lobby listener on this computer and lists joined players.
Copy Invite copies the suggested IPv4 address:port; send that text to a friend
using your normal messaging app. No invitations or messages are sent automatically.
Join Room accepts a host address plus port, or a pasted IPv4/hostname:port invite.
Players need distinct names. Full rooms and invalid/duplicate joins disconnect.
Connecting has an 8-second timeout and the room handshake a 10-second timeout.
The host&#x27;s room name and player list appear after a successful join. Leave Room
disconnects immediately. Closing the Multiplayer window also leaves/closes its
room. Closing a host disconnects its guests. Rooms are not automatically restored.
Friends is a local address book: Add Friend saves a name, host address and port;
select one and press Join. Remove deletes that saved entry. Friends and your last
player/room settings are stored in the current game&#x27;s Multiplayer.ini, separate
from Game.ini. Saving can report a file error; there is no cloud friend account,
online presence, friend request or notification service.
This release is a local-network room lobby only. It does not synchronize gameplay,
entities, physics, inputs, scores or level changes, and joining does not launch a
shared game. No gameplay networking commands are introduced by this section.
Internet room discovery, accounts, relay/NAT traversal, matchmaking, passwords,
encryption and host migration are not implemented. Do not treat a room name or
an address invite as a private authenticated room. Use trusted local networks.
A loopback invite (127.0.0.1) works only on this computer; different computers
need the host&#x27;s reachable LAN address. The suggested address is the first non-
loopback IPv4 interface and may need changing when VPNs/multiple adapters exist.
A firewall may block incoming TCP connections. No firewall/router changes are made.
No listener starts until Create Room is pressed. Network reads/writes are async;
connection attempts do not block the editor. Peer count, input lines, queued
messages and handshake time are bounded. A malformed/slow peer is disconnected.
Example: host creates &quot;BattleDroids&quot;, copies 192.168.1.20:28770; a friend on the
same LAN pastes that invite into Join Room and uses a different player name.

Project browser hierarchy
Resource categories are uppercase, bold headings with a contrasting row background.
Individual resources use smaller regular text and additional indentation.
Categories expand/collapse with their arrows. The browser scrolls when needed;
selection behavior and saved resource names are unchanged. Both themes use this
hierarchy. No gameplay commands change.

The project browser uses slim, theme-matched scrollbars without arrow steppers.
Mouse-wheel scrolling and dragging the scrollbar remain available.

The editor starts in Dark mode by default. Edit &gt; Settings still allows switching
to Light mode during the current session.

Editor buttons use subtle vertical shading, a highlighted top edge and a small
shadow in both themes. Pressed/selected buttons appear slightly inset; disabled
buttons remain flat. Scrollbars retain their slim, flat appearance.

The welcome workspace has a subtle geometric lattice behind the project title.
It is slightly lighter in Dark mode and slightly darker in Light mode. The
pattern resizes with the workspace and does not overlay resource editors or games.

Project browser category titles and resource names are left-aligned. PROJECT /
CREATE NEW panel headings remain centered.

After opening a project, the bottom status bar reads &quot;Project open.&quot;

File &gt; Open Project opens the project-folder selection dialog.

The Run toolbar button has a raised green play triangle and a green-tinted
button finish. The icon dims while Run is unavailable during a running preview.

The engine window icon uses Assets/Branding/blastgfx-emblem-v3.png: an original
crimson, graphite and steel emblem with a cube, energy spark, partial gear,
drafting set-square and wrench to suggest building games. Earlier versions are retained.

The title bar displays the current BlastGFX emblem beside the live project title.
The desktop launcher and applications-menu entry use the matching installed icon
at ~/.local/share/icons/blastgfx.png. Both launch the latest local editor build
through launch.sh, with StartupWMClass BlastGFX for window grouping.

The welcome-workspace lattice uses slightly stronger line contrast and dots
so the pattern is visible in both themes without competing with the project title.

Tools &gt; Open Code opens the current project code in VS Code. This action is
located in the Tools menu rather than the toolbar. Event Add Code buttons keep
their existing behavior.

Selecting a resource in the project browser highlights its row in blue with
contrasting text. The highlight remains visible when focus moves to its settings
or another editor control, in both Light and Dark modes.

All editor scrollbars, including resource settings, use the same slim themed
track and thumb without arrow buttons. Resource-settings scrolling supports
mouse wheel, trackpad and dragging the thumb.

Project browser: right-click &gt; Add
Right-click any resource category or one of its items, then choose Add. The menu
adds to that category. The keyboard context-menu key / Shift+F10 also works.
Sprites and Backgrounds open an image picker; Sounds opens an audio picker;
Scripts opens a C# source picker. Multiple files can be selected. Each file is
copied into the project&#x27;s Assets/&lt;category&gt; folder and gets a saved resource
under Resources/&lt;category&gt;. References are project-relative, so imported assets
travel with the project. Originals are untouched. A duplicate resource name
gets _2, _3, etc.; existing files/resources are never overwritten. Failed imports
remove only their newly copied asset. The last successful import is selected.
Sprites initially use the whole image as one frame with animation speed 0. Open
its settings and Detect Frames to configure a sprite sheet. Backgrounds use
Original size and full opacity. Sounds start at volume 100%, with Loop off.
Images must be readable and at most 8192 × 8192 pixels. Sprites use PNG, WebP or GIF.
Audio extensions supported for import: WAV, OGG, MP3, FLAC; importing stores the
asset and resource, not a guarantee of playback/decoding support. Script files
must be nonempty UTF-8 .cs source; they are copied into Assets/Scripts and use
the project&#x27;s normal C# compilation rules on Run. No source is executed by import.
Levels, Entities, Fonts, Particle Effects and Paths use their existing creation
editors from Add. Fonts currently select installed fonts; raw font-file import
is not implemented. Native editor definitions are not imported as arbitrary files.
Add is unavailable without an open project or while the preview is running.
This adds no gameplay commands.

Sprite workbench
The sprite sheet fills the main canvas; a compact properties panel on the right
holds the animation preview, source file and frame settings. The Name field is
in the top bar; Save Changes / Cancel stay at the bottom. Properties scroll
independently instead of pushing the sprite sheet below a long form.
Use + / − to zoom, Fit to show the entire sheet, or 100% for actual pixels.
Ctrl+wheel zooms around the pointer. Middle-button drag pans the canvas. Row and
column coordinates, selected frame range, Detect Frames and animation playback
keep their existing behavior. Display zoom/pan do not change saved frame sizes.

Entity collision-mask workbench
The selected sprite is shown large in the center with its collision mask overlay.
Properties and event Add Code controls are compact on the left. Choose Alpha,
Rectangle or Ellipse in Collision mask. Alpha follows pixels with alpha &gt;= 128;
Rectangle fills the mask bounds; Ellipse fits an ellipse within the bounds.
Drag a corner handle to resize mask bounds; drag inside the bounds to move them.
Mask left/top/right/bottom fields allow precise edits in sprite-frame pixels.
Bounds are local to the selected Sprite&#x27;s first frame and clamp to that frame.
A stored right/bottom value of 0 means use the full frame extent. Reset Mask
restores Alpha and full-frame bounds. Save Changes persists the selected shape
and bounds in the Entity definition. Unsaved changes affect only the editor.
The preview&#x27;s cyan mask and orange physics hull use the same shared native mask
builder as the game runner. Regular collisions use the resulting bitmap; Box2D
uses the existing convex approximation (up to 8 vertices), so concave Alpha masks
can still differ from their physics hull. The orange outline shows that hull.
A mask does not enable collision by itself: set Collision and Physics separately.
Zoom, Fit, 100%, Ctrl+wheel and middle-button pan work as in the Sprite workbench.
These are resource editor controls; no new gameplay commands are introduced.

Editable orange collision polygon
Entity settings are on the left and the large collision canvas is on the right.
Drag an orange vertex to change the collision outline. Double-click an orange
edge to insert a vertex; right-click a vertex to remove it (minimum 3, maximum 8).
Editing switches Collision mask to Polygon. Points are saved in frame-pixel
coordinates in the Entity resource and restored on reopening. Save Changes
commits the mask; Cancel discards edits. Reset Mask returns to Alpha.
The polygon must remain convex and cannot cross itself; invalid moves are ignored.
The edited polygon determines the pixel collision mask and the Box2D polygon;
collinear points may be merged by Box2D without changing its outline. Bounds
fields apply to Alpha/Rectangle/Ellipse; Polygon uses its own vertices.

Edit Entity scrolling: use the mouse wheel over the settings or collision canvas
to scroll the settings panel. Wheel input over a setting scrolls the panel rather
than changing its value. Ctrl+wheel over the canvas zooms the sprite.

Entity wheel routing: the outer workspace capture handler forwards scrolling to
the Entity settings pane before nested controls consume the wheel event.

Shared editor scrolling
Sprite settings, Entity settings, ordinary resource forms, the project browser,
the Path point list and the multiplayer Friends list share the same wheel
handling. Scroll over a panel to move its contents, including over controls.
Sprite and Entity canvases forward ordinary wheel input to their settings pane;
Ctrl+wheel retains canvas zoom. Dragging scrollbar thumbs remains supported.

Illustrated offline manual
Help &gt; User Manual opens the bundled HTML manual in the default browser.
It contains illustrated Sprite and Entity mask examples and an offline search
that works without a server. Help remains canonical; Commands.txt is signatures
only. After either changes, run python3 tools/manual/build.py to regenerate the
MkDocs pages and docs/help. Rebuilding requires uv and MkDocs; reading does not.
Illustrated guides are added gradually after checking them against the editor.

On Spawn and Game Loop teaching guide
The illustrated manual explains instance setup, per-update execution order,
keyboard transitions, velocity units and DeltaTime, local-variable scope,
and named timers with line-by-line examples. On Spawn is the editor setup event
(mapped internally to OnCreate), not a user-written C# constructor declaration.</pre>
