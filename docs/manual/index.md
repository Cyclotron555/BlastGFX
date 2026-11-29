# BlastGFX Help

BlastGFX is written in **C17 for a fast native core**, with SDL3/Vulkan rendering and C# gameplay scripts. This manual opens offline from the engine.

## Start a project

1. Choose **New Project**, or open an existing project.
2. Create a Sprite and select its image. Use **Detect Frames** for a sprite sheet.
3. Create an Entity and assign its Sprite.
4. Create a Level, place or create its entities, then select **Run**.
5. Stop the preview before changing resources or rebuilding scripts.

## Add behavior

Select an Entity and click **Add Code** beside **On Spawn**, **Game Loop**, or **Timer**. VS Code opens the event body. Write statements and conditions; the engine generates the surrounding C# class. Save in VS Code before Run.

- **On Spawn** runs when the instance appears.
- **Game Loop** runs every game update.
- **Timer** handles named timer completions.

[Read the event guide](events.md) · [Browse commands](commands.md)

## Edit a collision mask

Entity controls are on the left. The large canvas shows the sprite, cyan collision pixels and orange physics outline.

- Drag orange vertices to reshape the polygon.
- Double-click an orange edge to add a vertex; right-click a vertex to remove it.
- Use 3–8 vertices and keep the polygon convex. Invalid edits are ignored.
- Use the wheel to scroll settings. Ctrl+wheel over the canvas zooms; the middle button pans.
- **Save Changes** keeps edits. **Cancel** discards them. **Reset Mask** returns to Alpha.

At eight vertices, remove a vertex before inserting another. Set Collision and Physics separately; editing a mask does not enable them.

[Detailed editor help](editor.md) · [Collision reference](collision.md)

## Find a command

Use **Search manual** above. Results include command signatures and explanations. Multiple search words must all appear in a result. Links work without an internet connection.

## Current limits

BlastGFX is a prototype. Linux is the tested development platform. Multiplayer is currently a local-network prototype; reusable game-facing multiplayer integration is unfinished. Save/load and several requested command families remain planned. The reference records feature-specific limits; a requested command is not automatically an implemented command.

## Maintaining this manual

`Help` remains the canonical explanation file; `Commands.txt` contains signatures only. Run `python3 tools/manual/build.py` after changing either file. This regenerates chapters and offline search, then builds the HTML manual using MkDocs. MkDocs is only needed to rebuild; users do not need it to read the bundled manual.

