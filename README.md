# BlastGFX Engine

BlastGFX is written in C17 for a fast native engine core and direct control over performance, with SDL3/Vulkan level renderer, GTK3 editor and C# gameplay scripting. Linux is the current development platform.

## Build and open

Requirements: CMake, a C17 compiler, GTK3 development libraries, .NET SDK 10, Vulkan drivers and the desktop dependencies needed to build SDL3. CMake downloads SDL3 and Box2D when needed; internet access is required on the first build.

```sh
cmake -S . -B build
cmake --build build -j4
./launch.sh
```

The launcher opens the included BattleDroids sample. To open the editor directly:

```sh
./build/blastgfx_editor Games/BattleDroids
```

## Working features

- Project and resource editors for levels, entities, sprites, backgrounds and paths.
- Large sprite-sheet workspace with frame detection, animation preview, zoom and pan.
- Editable alpha, rectangle and ellipse collision masks with draggable bounds; shared collision data feeds the runner and Box2D physics approximation.
- Right-click **Add** on project categories to import images, sounds or C# scripts, or create native resources.
- On Spawn, Game Loop and Timer event bodies edited in VS Code, with generated C# wrappers and completion support.
- Input, movement, path travel, entity queries, arrays, math, strings, dates and resource commands; consult the command reference for exact availability and limits.
- Embedded level preview on the supported Linux/X11 desktop setup, game settings and themed editor controls.

Open **Help > User Manual** for searchable documentation and illustrated examples. The bundled HTML is in `docs/help`; regenerate it with `python3 tools/manual/build.py` (requires uv).

Read **Help** for detailed usage, units, examples and limitations. **Commands.txt** contains command signatures only. The VS Code extension is in `tools/vscode-blastgfx`.

## Tests

```sh
ctest --test-dir build --output-on-failure
node tests/EditorCode/completion.cjs
```

GUI workbench checks require a desktop display and are run separately using `blastgfx_resource_workbench_test`.

## Prototype limitations

This is an evolving engine, not a finished release. Windows and macOS are unverified. Some command families remain planned; Help distinguishes their status. The existing multiplayer UI is a local-network prototype and still needs integration as reusable game-facing multiplayer tools. Physics uses a convex approximation of sprite masks rather than arbitrary concave geometry. Export and packaging are not finished.

Sample projects and artwork are included for development. Dependency licenses remain with their respective authors (SDL3 and Box2D); no project-wide license has been selected yet.
