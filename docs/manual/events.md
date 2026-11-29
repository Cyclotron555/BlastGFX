# Events and VS Code

<pre class="reference">SIMPLE EVENT EDITING — START HERE

Select a saved Entity. Its event rows have Add Code buttons:
- On Spawn: runs once when this instance appears.
- Game Loop: runs every game update.
- Timer: runs when a named timer finishes.

Each Add Code button opens ONLY that event&#x27;s body in VS Code (or VS Code Insiders).
There is no embedded code editor. You do not write a class, constructor, override
or event function declaration. BlastGFX generates those internally when you Run.

In Game Loop, write for example:

    if (KeyPressed(Key.Q))
    {
        SetMotion(90, 200);
    }

    if (KeyReleased(Key.Q))
    {
        Stop();
    }

In On Spawn, write: SetTimer(&quot;move&quot;, 2);
In Timer, write:

    if (name == &quot;move&quot;)
    {
        SetMotion(0, 100);
    }

For a Level, On Spawn &gt; Add Code opens its starting Entity creation code:

    CreateEntity(&quot;player&quot;, 100, 250);

Save in VS Code (Ctrl+S), then stop and Run again. Unsaved VS Code edits are not
included. There is no live code reload. Syntax errors appear when Run builds the
C# game. Event body files use .code so the C# project does not compile them as
standalone classes. Generated .cs wrappers are refreshed before the game build.

Files are under Scripts/Events/Entities or Scripts/Events/Levels, for example
player.GameLoop.code. A small resource .ini file remembers each event&#x27;s code file
and can also hold older inline bodies. Existing bodies are copied to an external
code file the first time you click Add Code. Reopening a code file preserves edits.
Renaming a resource moves its event metadata; its existing code-file references
remain valid even if filenames retain the earlier name. Do not edit generated
wrappers under Scripts/Entities or Scripts/Levels; Run regenerates them.

Existing custom full C# scripts without body metadata are preserved and require
conversion before Add Code can be used. BattleDroids player and l1 are converted;
original full scripts are saved as .cs.before-events backups.

Each event is its own C# scope: local variables declared in On Spawn are not
automatically shared with Game Loop. Existing engine properties such as X, Speed
and Direction persist on each instance. The custom shared-variable workflow is
still to be designed.

The advanced reference below uses internal API names: OnCreate corresponds to
On Spawn; OnStep corresponds to Game Loop. Ordinary users do not type those
function declarations.</pre>
