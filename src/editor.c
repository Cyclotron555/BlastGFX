#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

typedef struct { Uint8 r, g, b, a; } Color;
typedef struct {
    Color background, panel, toolbar, field, border, text, muted, accent, accent_text, grid;
} Theme;

static const Theme dark = {
    {20,23,30,255}, {29,33,42,255}, {36,40,50,255}, {25,29,37,255},
    {58,64,76,255}, {235,238,244,255}, {156,165,180,255}, {115,105,232,255},
    {255,255,255,255}, {38,43,53,255}
};
static const Theme light = {
    {238,240,245,255}, {255,255,255,255}, {246,247,250,255}, {249,250,252,255},
    {210,214,224,255}, {35,39,50,255}, {105,113,128,255}, {96,80,208,255},
    {255,255,255,255}, {224,227,235,255}
};
static void color(SDL_Renderer *r, Color c) { SDL_SetRenderDrawColor(r,c.r,c.g,c.b,c.a); }
static void fill(SDL_Renderer *r, float x,float y,float w,float h,Color c) {
    SDL_FRect rect = {x,y,w,h}; color(r,c); SDL_RenderFillRect(r,&rect);
}
static void outline(SDL_Renderer *r, float x,float y,float w,float h,Color c) {
    SDL_FRect rect = {x,y,w,h}; color(r,c); SDL_RenderRect(r,&rect);
}
static void label(SDL_Renderer *r, float x,float y,const char *s,Color c,float scale) {
    color(r,c); SDL_SetRenderScale(r,scale,scale);
    SDL_RenderDebugText(r,x/scale,y/scale,s); SDL_SetRenderScale(r,1,1);
}
static bool inside(float px,float py,float x,float y,float w,float h) {
    return px >= x && px < x+w && py >= y && py < y+h;
}
static void button(SDL_Renderer *r, float x,float y,float w,float h,const char *s,
                   const Theme *t,bool selected,bool enabled) {
    fill(r,x,y,w,h,selected ? t->accent : t->field);
    outline(r,x,y,w,h,selected ? t->accent : t->border);
    label(r,x+12,y+(h-8)/2,s,selected ? t->accent_text : (enabled ? t->text : t->muted),1);
}

static bool open_in_editor(const char *project, const char *script) {
    const char *editors[] = {"code", "code-insiders"};
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(script, &info) || info.type != SDL_PATHTYPE_FILE) return false;
    for (size_t i = 0; i < SDL_arraysize(editors); ++i) {
        const char *args[] = {editors[i], "--new-window", project, "--goto", script, NULL};
        SDL_Process *process = SDL_CreateProcess(args, false);
        if (process) { SDL_DestroyProcess(process); return true; }
    }
    return false;
}

/* Create a separate project without overwriting an existing game. */
static bool create_game(const char *name, char *project, size_t capacity) {
    const char *csproj = "<Project Sdk=\"Microsoft.NET.Sdk\">\n"
        "  <PropertyGroup><OutputType>Exe</OutputType><TargetFramework>net10.0</TargetFramework>"
        "<ImplicitUsings>enable</ImplicitUsings></PropertyGroup>\n"
        "  <ItemGroup><ProjectReference Include=\"../../csharp/BlastGFX/BlastGFX.csproj\" />"
        "</ItemGroup>\n</Project>\n";
    const char *script = "using BlastGFX;\n\nusing var engine = new Engine(\"BlastGFX Game\", 960, 600);\n"
        "while (engine.Update())\n{\n    // Your game code goes here.\n    Thread.Sleep(16);\n}\n";
    SDL_PathInfo info;
    char parent[4096], path[4096];
    if (!name[0] || SDL_snprintf(parent,sizeof(parent),"%s/Games",BlastGFX_PROJECT_ROOT) >= (int)sizeof(parent) ||
        SDL_snprintf(project,capacity,"%s/%s",parent,name) >= (int)capacity) return false;
    if (SDL_GetPathInfo(project,&info)) { SDL_SetError("A game with that name already exists."); return false; }
    if (!SDL_CreateDirectory(project)) return false;
    if (SDL_snprintf(path,sizeof(path),"%s/Game.csproj",project) >= (int)sizeof(path) ||
        !SDL_SaveFile(path,csproj,SDL_strlen(csproj))) return false;
    if (SDL_snprintf(path,sizeof(path),"%s/Program.cs",project) >= (int)sizeof(path) ||
        !SDL_SaveFile(path,script,SDL_strlen(script))) return false;
    return true;
}

int main(void) {
    if (!SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr,"SDL: %s\n",SDL_GetError()); return 1; }
    SDL_Window *window = SDL_CreateWindow("BlastGFX Engine", 1200, 760, SDL_WINDOW_RESIZABLE);
    if (!window) { fprintf(stderr,"Window: %s\n",SDL_GetError()); SDL_Quit(); return 1; }
    SDL_SetWindowMinimumSize(window, 740, 500);
    SDL_Renderer *renderer = SDL_CreateRenderer(window,NULL);
    if (!renderer) { fprintf(stderr,"Renderer: %s\n",SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    bool running=true, is_dark=true;
    int menu=-1, resource_menu=-1;
    bool new_game=false;
    char game_name[64]="", game_project[4096]="", game_script[4096]="";
    const char *menus[] = {"File","Edit","View","Create","Game","Tools","Help"};
    const char *resources[] = {"Level","Entity","Sprite","Sound","Script","Background","Font","Particle Effect"};
    const char *notice="Welcome to BlastGFX. Choose a theme to get started.";
    while (running) {
        SDL_Event e;
        int w,h; SDL_GetRenderOutputSize(renderer,&w,&h);
        float panel_x=(float)w-252;
        float row_step=SDL_min(44.0f, ((float)h-201.0f)/8.0f);
        float popup_x=panel_x-218, popup_y=resource_menu >= 0 ? SDL_min(171.0f+resource_menu*row_step, (float)h-158) : 0;
        while (SDL_PollEvent(&e)) {
            if (e.type==SDL_EVENT_QUIT) running=false;
            if (new_game && e.type==SDL_EVENT_TEXT_INPUT) {
                for (const unsigned char *p=(const unsigned char *)e.text.text; *p; ++p) {
                    size_t n=SDL_strlen(game_name);
                    if (n < sizeof(game_name)-1 && (isalnum(*p) || *p==' ' || *p=='-' || *p=='_')) {
                        game_name[n]=(char)*p; game_name[n+1]=0;
                    }
                }
            }
            if (new_game && e.type==SDL_EVENT_KEY_DOWN) {
                if (e.key.key==SDLK_ESCAPE) { new_game=false; SDL_StopTextInput(window); }
                else if (e.key.key==SDLK_BACKSPACE && game_name[0]) game_name[SDL_strlen(game_name)-1]=0;
                else if (e.key.key==SDLK_RETURN && game_name[0]) {
                    if (create_game(game_name,game_project,sizeof(game_project))) {
                        SDL_snprintf(game_script,sizeof(game_script),"%s/Program.cs",game_project);
                        char title[128];
                        SDL_snprintf(title,sizeof(title),"BlastGFX Engine - %s",game_name);
                        SDL_SetWindowTitle(window,title);
                        notice="Game created in BlastGFX/Games. Use Open Code to edit it.";
                        new_game=false; SDL_StopTextInput(window);
                    } else notice="Could not create game; name may already exist.";
                }
            }
            if (!new_game && e.type==SDL_EVENT_KEY_DOWN && e.key.key==SDLK_ESCAPE) { menu=-1; resource_menu=-1; }
            if (!new_game && e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT) {
                float x=e.button.x,y=e.button.y; bool handled=false;
                if (menu==0 && inside(x,y,18,43,189,30)) {
                    new_game=true; game_name[0]=0; SDL_StartTextInput(window); menu=-1; handled=true;
                }
                if (resource_menu>=0 && inside(x,y,popup_x,popup_y,206,121)) {
                    if (inside(x,y,popup_x+8,popup_y+31,190,27) ||
                        inside(x,y,popup_x+8,popup_y+61,190,27) ||
                        inside(x,y,popup_x+8,popup_y+91,190,24))
                        notice="This action is coming soon.";
                    resource_menu=-1; handled=true;
                }
                for (int i=0;!handled && i<7;i++) {
                    float mx=14+i*70;
                    if (inside(x,y,mx,0,65,32)) { resource_menu=-1; menu=(menu==i ? -1 : i); handled=true; break; }
                }
                if (!handled && inside(x,y,(float)w-219,43,75,30)) { is_dark=true; menu=-1; notice="Dark theme selected."; handled=true; }
                if (!handled && inside(x,y,(float)w-135,43,75,30)) { is_dark=false; menu=-1; notice="Light theme selected."; handled=true; }
                if (!handled && menu>=0) { menu=-1; handled=true; }
                if (!handled && inside(x,y,24,43,86,30)) { new_game=true; game_name[0]=0; SDL_StartTextInput(window); notice="Enter a name for your game."; handled=true; }
                if (!handled && inside(x,y,118,43,86,30)) { notice=open_in_editor(game_project[0] ? game_project : BlastGFX_EXAMPLE_DIR, game_project[0] ? game_script : BlastGFX_EXAMPLE_DIR "/Program.cs") ? "Opening the starter project in VS Code." : "VS Code or the starter project was not found."; handled=true; }
                if (!handled && inside(x,y,212,43,86,30)) { notice="Saving will be available in a future update."; handled=true; }
                if (!handled && inside(x,y,318,43,92,30)) { notice="Running games will be available in a future update."; handled=true; }
                for (int i=0;!handled && i<8;i++) if (inside(x,y,panel_x+18,171+i*row_step,216,row_step-4)) {
                    resource_menu=(resource_menu==i ? -1 : i); menu=-1; handled=true;
                }
                if (!handled) resource_menu=-1;
            }
        }
        const Theme *t=is_dark ? &dark : &light;
        fill(renderer,0,0,(float)w,(float)h,t->background);
        fill(renderer,0,0,(float)w,33,t->panel);
        fill(renderer,0,33,(float)w,51,t->toolbar);
        fill(renderer,0,83,(float)w,1,t->border);
        for (int i=0;i<7;i++) {
            if (menu==i) fill(renderer,10+i*70,3,65,27,t->field);
            label(renderer,18+i*70,12,menus[i],t->text,1);
        }
        button(renderer,24,43,86,30,"New",t,false,false);
        button(renderer,118,43,86,30,"Open Code",t,false,true);
        button(renderer,212,43,86,30,"Save",t,false,false);
        button(renderer,318,43,92,30,"Run",t,false,false);
        label(renderer,(float)w-279,54,"THEME",t->muted,1);
        button(renderer,(float)w-219,43,75,30,"Dark",t,is_dark,true);
        button(renderer,(float)w-135,43,75,30,"Light",t,!is_dark,true);
        float content_w=panel_x-48;
        fill(renderer,24,108,content_w,(float)h-162,t->field);
        outline(renderer,24,108,content_w,(float)h-162,t->border);
        SDL_SetRenderClipRect(renderer,&(SDL_Rect){25,109,(int)content_w-2,h-164});
        color(renderer,t->grid);
        for (int x=48;x<(int)(panel_x-24);x+=32) SDL_RenderLine(renderer,(float)x,109,(float)x,(float)h-55);
        for (int y=132;y<h-55;y+=32) SDL_RenderLine(renderer,25,(float)y,panel_x-24,(float)y);
        SDL_SetRenderClipRect(renderer,NULL);
        label(renderer,48,133,"YOUR WORKSPACE",t->muted,1);
        float cx=24+content_w/2;
        fill(renderer,cx-170,(float)h/2-44,340,98,t->panel);
        outline(renderer,cx-170,(float)h/2-44,340,98,t->border);
        label(renderer,cx-112,(float)h/2-22,"Welcome to BlastGFX",t->text,1.35f);
        label(renderer,cx-130,(float)h/2+10,"Your creative space starts here.",t->muted,1);
        fill(renderer,panel_x,84,252,(float)h-84,t->panel);
        fill(renderer,panel_x,84,1,(float)h-84,t->border);
        label(renderer,panel_x+20,112,"CREATE NEW",t->text,1.25f);
        label(renderer,panel_x+20,145,"Choose a tool",t->muted,1);
        for (int i=0;i<8;i++) button(renderer,panel_x+18,171+i*row_step,216,row_step-4,resources[i],t,resource_menu==i,true);
        fill(renderer,0,(float)h-30,(float)w,30,t->toolbar);
        label(renderer,24,(float)h-19,notice,t->muted,1);
        if (resource_menu>=0) {
            fill(renderer,popup_x,popup_y,206,121,t->panel);
            outline(renderer,popup_x,popup_y,206,121,t->border);
            label(renderer,popup_x+12,popup_y+12,resources[resource_menu],t->text,1);
            button(renderer,popup_x+8,popup_y+31,190,27,"Create New",t,false,false);
            button(renderer,popup_x+8,popup_y+61,190,27,"Open Existing",t,false,false);
            button(renderer,popup_x+8,popup_y+91,190,24,"Import",t,false,false);
        }
        if (menu>=0) {
            float mx=(float)(10+menu*70);
            fill(renderer,mx,32,205,73,t->panel); outline(renderer,mx,32,205,73,t->border);
            if (menu==0) {
                button(renderer,mx+8,43,189,30,"New Game",t,false,true);
                label(renderer,mx+12,84,"More coming soon",t->muted,1);
            } else {
                label(renderer,mx+12,47,menus[menu],t->text,1);
                label(renderer,mx+12,76,"Coming soon",t->muted,1);
            }
        }
        if (new_game) {
            float dx=(float)w/2-200, dy=(float)h/2-88;
            fill(renderer,dx,dy,400,176,t->panel); outline(renderer,dx,dy,400,176,t->border);
            label(renderer,dx+20,dy+20,"CREATE A NEW GAME",t->text,1.25f);
            label(renderer,dx+20,dy+54,"Game name:",t->text,1);
            fill(renderer,dx+20,dy+73,360,32,t->field); outline(renderer,dx+20,dy+73,360,32,t->accent);
            label(renderer,dx+30,dy+85,game_name,t->text,1);
            label(renderer,dx+20,dy+119,"Press Enter to create / Esc to cancel",t->muted,1);
            label(renderer,dx+20,dy+145,"Saved in BlastGFX/Games",t->muted,1);
        }
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return 0;
}
