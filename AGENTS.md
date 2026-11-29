# BlastGFX project instructions

- `Help` in this folder is the canonical user help file. Read relevant sections before changing scripting behavior.
- Whenever adding or changing a public command, function, event, property or engine behavior, update `Help` in the same change. Document signature, purpose, arguments/units, return value, example and material limitations. Distinguish working features from planned ones.
- The user wants every newly introduced command listed and explained in chat.
- Use C# naming for the game scripting API. Use “timer” terminology, not “alarm”, in public API/UI.
- Keep the native core/runner in C17 with SDL3/Vulkan game rendering. Game scripts use C#. UI simplification comes before cosmetic beautification.

- Beginner game-code UI must show event bodies only: users select On Spawn/Game Loop/Timer and type statements or conditions. Generate C# classes and overrides internally; do not require users to write those functions. Preserve existing full scripts during conversion.

- On Spawn, Game Loop and Timer use Add Code buttons opening plain .code event bodies in VS Code (code/code-insiders). Never replace that workflow with an embedded code editor. Refresh generated C# wrappers from saved files before Run.

- `Commands.txt` is the gameplay command list. Keep it updated whenever adding, renaming or removing a gameplay command. Include command signatures only, with no descriptions, headings or explanations. Keep detailed documentation in `Help`.

- New BlastGFX gameplay commands and properties use camelCase (user naming preference). Preserve existing names unless a rename is requested.
