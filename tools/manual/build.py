#!/usr/bin/env python3
"""Generate the manual from canonical Help and Commands.txt, then build MkDocs."""
from pathlib import Path
import html, json, re, subprocess, sys
ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'docs/manual'
SOURCE.mkdir(parents=True, exist_ok=True)
help_text = (ROOT / 'Help').read_text()
# Marker-based boundaries remain stable as documentation grows.
chapters = [
 ('events', 'Events and VS Code', 'SIMPLE EVENT EDITING — START HERE'),
 ('engine', 'Engine and project basics', 'CONTENTS'),
 ('keyboard', 'Keyboard and native APIs', 'KEYBOARD CHECK COMMANDS'),
 ('settings', 'Sprites, game settings and timers', 'Sprite sheet frame detection'),
 ('collision', 'Collisions and physics', 'Collision masks and Entity physics'),
 ('paths', 'Paths and sprite facing', 'Paths'),
 ('sprites', 'Sprite assignment and random values', 'Random integers'),
 ('values', 'Math, strings and dates', 'Math commands'),
 ('entities', 'Movement, conditions and entity lifetime', 'Lowercase entity positions'),
 ('arrays', 'Arrays', 'Arrays'),
 ('runtime', 'Runtime, input and game state', 'Runtime timing and calendar properties — camelCase'),
 ('resources', 'Colors, windows and resource APIs', 'Colors (camelCase)'),
 ('editor', 'Editor workspaces and multiplayer', 'Multiplayer room lobby'),
]
lines = help_text.splitlines()
starts = [lines.index(marker) for _, _, marker in chapters]
assert starts == sorted(starts), 'Help chapter markers are out of order'
search = []
def write_page(slug, title, body):
 (SOURCE / (slug+'.md')).write_text('# '+title+'\n\n'+body+'\n')
 search.append({'title':title, 'url':slug+'.html','text':html.unescape(re.sub('<[^>]+>', '', body))})
for i,(slug,title,marker) in enumerate(chapters):
 end=starts[i+1] if i+1<len(starts) else len(lines)
 text='\n'.join(lines[starts[i]:end]).strip()
 # Preserve exact signatures, indentation and examples in the canonical reference.
 write_page(slug,title,'<pre class="reference">'+html.escape(text)+'</pre>')
commands=(ROOT/'Commands.txt').read_text()
write_page('commands','Command signatures','Use Search to find explanations in the reference chapters. Existing uppercase names remain supported; new APIs use camelCase.\n\n<pre class="reference">'+html.escape(commands)+'</pre>')
write_page('index','BlastGFX Help','''BlastGFX is written in **C17 for a fast native core**, with SDL3/Vulkan rendering and C# gameplay scripts. This manual opens offline from the engine.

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
''')
examples=ROOT/'tools/manual/examples.md'
if examples.exists():write_page('examples','Illustrated examples',examples.read_text())
guide=ROOT/'tools/manual/game-loop.md'
if guide.exists():write_page('game-loop','On Spawn and Game Loop explained',guide.read_text())
# A small first-party search avoids fetch/workers so file:// manuals work offline.
(SOURCE/'manual-search.js').write_text('const manualPages='+json.dumps(search,ensure_ascii=False)+';\n'+r'''
document.addEventListener('DOMContentLoaded',()=>{
 const main=document.querySelector('[role="main"]')||document.querySelector('main');if(!main)return;
 const box=document.createElement('section');box.className='manual-search';
 const label=document.createElement('label');label.textContent='Search manual';label.htmlFor='manual-query';
 const input=document.createElement('input');input.id='manual-query';input.type='search';input.placeholder='Try: sprite, Timer, path speed';input.autocomplete='off';
 const results=document.createElement('div');results.setAttribute('aria-live','polite');
 box.append(label,input,results);main.prepend(box);
 input.addEventListener('input',()=>{results.replaceChildren();const query=input.value.trim().toLowerCase();if(query.length<2)return;
 const words=query.split(/\s+/);let matches=manualPages.filter(p=>words.every(w=>(p.title+' '+p.text).toLowerCase().includes(w)));
 const summary=document.createElement('p');summary.textContent=matches.length+' matching chapters';results.append(summary);
 for(const page of matches){const a=document.createElement('a');a.href=page.url;a.textContent=page.title;const p=document.createElement('p');const at=page.text.toLowerCase().indexOf(words[0]);p.textContent=page.text.slice(Math.max(0,at-60),Math.max(0,at-60)+230).replace(/\s+/g,' ');results.append(a,p);}
 });
});
''')
(SOURCE/'manual.css').write_text('''body{font-size:16px} .reference{white-space:pre-wrap;overflow-wrap:anywhere;line-height:1.65;padding:1.3rem;border-radius:8px} .manual-search{padding:1rem;margin-bottom:1.5rem;border:1px solid #56657a;border-radius:8px}.manual-search label{display:block;font-weight:700;margin-bottom:.4rem}.manual-search input{width:100%;padding:.65rem;background:#202630;color:#f1f4fa;border:1px solid #71839b;border-radius:5px}.manual-search p{margin:.4rem 0 .8rem}.manual-search a{font-weight:700}''')
nav=[('Start here','index'),('Illustrated examples','examples'),('On Spawn and Game Loop','game-loop')]+[(title,slug) for slug,title,_ in chapters]+[('Command signatures','commands')]
config='''site_name: BlastGFX Help
site_description: BlastGFX editor and scripting manual
site_url: ''
docs_dir: docs/manual
site_dir: docs/help
use_directory_urls: false
plugins: []
theme:
  name: mkdocs
  color_mode: dark
  user_color_mode_toggle: true
  navigation_depth: 2
extra_css: [manual.css]
extra_javascript: [manual-search.js]
nav:
'''+''.join('  - '+json.dumps(title)+': '+slug+'.md\n' for title,slug in nav)
(ROOT/'mkdocs.yml').write_text(config)
if '--generate-only' not in sys.argv:
 subprocess.run(['uvx','--from','mkdocs==1.6.1','mkdocs','build','--strict','-f',str(ROOT/'mkdocs.yml')],cwd=ROOT,check=True)
 print('Manual ready:', ROOT/'docs/help/index.html')
