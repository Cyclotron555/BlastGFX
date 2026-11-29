#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <glib/gstdio.h>
#include <errno.h>
#include <string.h>
#include <math.h>
#include "sprite_grid.h"
#include "game_settings.h"
#include "collision_physics.h"

/* Handle wheel input before nested controls consume it. */
static gboolean workspace_scroll(GtkEventControllerScroll *controller, double dx, double dy, gpointer data) {
    (void)controller; (void)dx; GtkWidget *widget=GTK_WIDGET(data);
    GtkWidget *target=g_object_get_data(G_OBJECT(widget),"wheel-target");
    if(target)widget=target;
    GdkModifierType modifiers=0; gtk_get_current_event_state(&modifiers);
    if ((modifiers & (GDK_CONTROL_MASK|GDK_SHIFT_MASK)) || fabs(dy)<0.001) return FALSE;
    GtkAdjustment *adjustment=gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(widget));
    double low=gtk_adjustment_get_lower(adjustment);
    double max=MAX(low,gtk_adjustment_get_upper(adjustment)-gtk_adjustment_get_page_size(adjustment));
    if (max<=low) return FALSE;
    double value=gtk_adjustment_get_value(adjustment)+dy*48.0;
    gtk_adjustment_set_value(adjustment,CLAMP(value,low,max));
    return TRUE;
}
static GtkWidget *editor_scroll_new(void){
 GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL);
 GtkEventController *wheel=gtk_event_controller_scroll_new(scroll,GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
 gtk_event_controller_set_propagation_phase(wheel,GTK_PHASE_CAPTURE);
 g_signal_connect(wheel,"scroll",G_CALLBACK(workspace_scroll),scroll);
 g_object_set_data_full(G_OBJECT(scroll),"scroll-controller",wheel,g_object_unref);
 return scroll;
}
typedef struct {
    GtkWidget *window, *status, *heading, *detail, *tree, *start, *workspace_stack, *settings;
    GtkCssProvider *css;
    GtkWidget *resource_entry, *resource_grid, *background_layers, *level_preview;
    GtkWidget *run_button, *stop_button;
    GSubprocess *runner;
    GtkWidget *game_view;
    GtkWidget *mode_2d,*workspace_pattern;
    gchar *before_3d;
    gchar *before_game;
    gboolean stop_requested, dark_theme;
    const char *resource_type;
    gchar *project, *script, *edit_path, *level_path;
} App;

static void status(App *a, const char *message) { gtk_label_set_text(GTK_LABEL(a->status),message); }
static void error_dialog(App *a, const char *message) {
    GtkWidget *d=gtk_message_dialog_new(GTK_WINDOW(a->window),GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"%s",message);
    gtk_dialog_run(GTK_DIALOG(d)); gtk_widget_destroy(d);
}
static gboolean valid_name(const char *name) {
    if (!name || !*name || !g_utf8_validate(name,-1,NULL) || name[0]=='.') return FALSE;
    for (const char *p=name; *p; p=g_utf8_next_char(p)) {
        gunichar c=g_utf8_get_char(p);
        if (!(g_unichar_isalnum(c) || c==' ' || c=='-' || c=='_')) return FALSE;
    }
    return TRUE;
}
static gchar *resource_class_name(const char *type,const char *name) {
    GString *result=g_string_new(type); g_string_append_c(result,'_');
    for (const char *p=name;*p;p=g_utf8_next_char(p)) {
        gunichar c=g_utf8_get_char(p);
        if (c<128 && g_ascii_isalnum((gchar)c)) g_string_append_c(result,(gchar)c);
        else g_string_append_printf(result,"_u%04X_",c);
    }
    return g_string_free(result,FALSE);
}
static const char *resource_types[]={"Level","Entity","Sprite","Sound","Script","Background","Font","Particle Effect","Path"};
static const char *resource_groups[]={"Levels","Entities","Sprites","Sounds","Scripts","Backgrounds","Fonts","Particle Effects","Paths"};
static int resource_index(const char *type) {
    for (int i=0;i<9;i++) if (g_strcmp0(type,resource_types[i])==0) return i;
    return -1;
}
static void project_tree_cell(GtkTreeViewColumn *column,GtkCellRenderer *cell,GtkTreeModel *model,GtkTreeIter *iter,gpointer data) {
    (void)column;App *app=data;GtkTreeIter parent;gboolean category=!gtk_tree_model_iter_parent(model,&parent,iter);
    gboolean selected=gtk_tree_selection_iter_is_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(app->tree)),iter);
    gchar *name=NULL;gtk_tree_model_get(model,iter,0,&name,-1);gchar *label=category?g_utf8_strup(name?name:"",-1):g_strdup(name?name:"");
    g_object_set(cell,"text",label,"xalign",0.0f,"weight",category?PANGO_WEIGHT_BOLD:PANGO_WEIGHT_NORMAL,"size-points",category?10.5:10.0,"ypad",category?8:3,"xpad",4,
        "foreground",selected?(app->dark_theme?"#ffffff":"#172d4d"):category?(app->dark_theme?"#b8c8ff":"#344b80"):(app->dark_theme?"#d5dae4":"#303947"),"foreground-set",TRUE,
        "cell-background",selected?(app->dark_theme?"#405b88":"#cfdef5"):(app->dark_theme?"#2c333f":"#edf0f7"),"cell-background-set",selected||category,NULL);
    g_free(label);g_free(name);
}
static void refresh_resources(App *a) {
    GtkTreeStore *store=GTK_TREE_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(a->tree)));
    gtk_tree_store_clear(store);
    for (int i=0;i<9;i++) {
        GtkTreeIter parent; gtk_tree_store_append(store,&parent,NULL);
        gtk_tree_store_set(store,&parent,0,resource_groups[i],-1);
        if (!a->project) continue;
        gchar *dir=g_build_filename(a->project,"Resources",resource_groups[i],NULL);
        GDir *folder=g_dir_open(dir,0,NULL);
        if (folder) {
            const char *filename;
            while ((filename=g_dir_read_name(folder))) {
                if (!g_str_has_suffix(filename,".ini")) continue;
                gchar *path=g_build_filename(dir,filename,NULL);
                GKeyFile *file=g_key_file_new();
                if (g_key_file_load_from_file(file,path,G_KEY_FILE_NONE,NULL)) {
                    gchar *name=g_key_file_get_string(file,"Resource","Name",NULL);
                    if (name) { GtkTreeIter child; gtk_tree_store_append(store,&child,&parent); gtk_tree_store_set(store,&child,0,name,-1); g_free(name); }
                }
                g_key_file_unref(file); g_free(path);
            }
            g_dir_close(folder);
        }
        g_free(dir);
    }
}
static void new_game(GtkWidget *widget, gpointer data) {
    (void)widget; App *a=data;
    if(a->runner) { status(a,"Stop the game before editing resources or switching projects."); return; }
    GtkWidget *dialog=gtk_dialog_new_with_buttons("New Project",GTK_WINDOW(a->window),GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT,
                                                  "Cancel",GTK_RESPONSE_CANCEL,"Create Project",GTK_RESPONSE_ACCEPT,NULL);
    GtkWidget *content=gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content),18);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);
    gtk_box_pack_start(GTK_BOX(content),box,TRUE,TRUE,0);
    GtkWidget *label=gtk_label_new("Project name"); gtk_widget_set_halign(label,GTK_ALIGN_START);
    GtkWidget *entry=gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry),"e.g. Killer Droids");
    gtk_entry_set_max_length(GTK_ENTRY(entry),64); gtk_entry_set_activates_default(GTK_ENTRY(entry),TRUE);
    gtk_dialog_set_default_response(GTK_DIALOG(dialog),GTK_RESPONSE_ACCEPT);
    gtk_box_pack_start(GTK_BOX(box),label,FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(box),entry,FALSE,FALSE,0);
    gtk_widget_show_all(dialog);
    while (gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_ACCEPT) {
        gchar *name=g_strdup(gtk_entry_get_text(GTK_ENTRY(entry))); g_strstrip(name);
        if (!valid_name(name)) { error_dialog(a,"Use letters, numbers, spaces, hyphens or underscores for the project name."); g_free(name); continue; }
        gchar *parent=g_build_filename(BlastGFX_PROJECT_ROOT,"Games",NULL);
        gchar *project=g_build_filename(parent,name,NULL);
        if (g_mkdir_with_parents(parent,0755)!=0 || g_mkdir(project,0755)!=0) {
            gchar *message=g_strdup_printf("Could not create this project. It may already exist.\n%s",g_strerror(errno));
            error_dialog(a,message); g_free(message); g_free(parent); g_free(project); g_free(name); continue;
        }
        const char *csproj="<Project Sdk=\"Microsoft.NET.Sdk\">\n  <PropertyGroup><OutputType>Exe</OutputType><TargetFramework>net10.0</TargetFramework><ImplicitUsings>enable</ImplicitUsings></PropertyGroup>\n  <ItemGroup><ProjectReference Include=\"../../csharp/BlastGFX/BlastGFX.csproj\" /></ItemGroup>\n</Project>\n";
        const char *script="using BlastGFX;\n\nusing var engine = new Engine(\"BlastGFX Game\", 960, 600);\nwhile (engine.Update())\n{\n    // Your game code goes here.\n    Thread.Sleep(16);\n}\n";
        gchar *projfile=g_build_filename(project,"Game.csproj",NULL), *scriptfile=g_build_filename(project,"Program.cs",NULL);
        GError *error=NULL;
        gboolean ok=g_file_set_contents(projfile,csproj,-1,&error) && g_file_set_contents(scriptfile,script,-1,&error);
        if (!ok) { gchar *message=g_strdup_printf("Could not finish creating the project: %s\nThe partially created folder remains at %s",error->message,project); error_dialog(a,message); g_free(message); g_clear_error(&error); }
        else {
            g_clear_pointer(&a->level_path,g_free);
            g_free(a->project); g_free(a->script); a->project=g_strdup(project); a->script=g_strdup(scriptfile);
            gchar *title=g_strdup_printf("BlastGFX Engine - %s",name); gtk_window_set_title(GTK_WINDOW(a->window),title); g_free(title);
            gtk_widget_hide(a->start);
            gtk_label_set_text(GTK_LABEL(a->heading),name);
            gtk_label_set_text(GTK_LABEL(a->detail),"");
            refresh_resources(a);
            status(a,"Project created. Choose Tools > Open Code to edit your C# script.");
        }
        g_free(projfile); g_free(scriptfile); g_free(parent); g_free(project); g_free(name);
        if (ok) break;
    }
    gtk_widget_destroy(dialog);
}
static void open_game(GtkWidget *widget, gpointer data) {
    (void)widget; App *a=data;
    if(a->runner) { status(a,"Stop the game before editing resources or switching projects."); return; }
    GtkWidget *dialog=gtk_file_chooser_dialog_new("Open Project",GTK_WINDOW(a->window),
        GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER,"Cancel",GTK_RESPONSE_CANCEL,"Open",GTK_RESPONSE_ACCEPT,NULL);
    gchar *games=g_build_filename(BlastGFX_PROJECT_ROOT,"Games",NULL);
    gtk_file_chooser_set_current_folder(GTK_FILE_CHOOSER(dialog),games);
    if (gtk_dialog_run(GTK_DIALOG(dialog))==GTK_RESPONSE_ACCEPT) {
        gchar *project=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
        gchar *script=g_build_filename(project,"Program.cs",NULL);
        gchar *project_file=g_build_filename(project,"Game.csproj",NULL);
        if (!g_file_test(script,G_FILE_TEST_IS_REGULAR) || !g_file_test(project_file,G_FILE_TEST_IS_REGULAR))
            error_dialog(a,"Choose a BlastGFX project folder containing Game.csproj and Program.cs.");
        else {
            g_clear_pointer(&a->level_path,g_free);
            g_free(a->project); g_free(a->script); a->project=g_strdup(project); a->script=g_strdup(script);
            gchar *name=g_path_get_basename(project), *title=g_strdup_printf("BlastGFX Engine - %s",name);
            gtk_window_set_title(GTK_WINDOW(a->window),title); gtk_widget_hide(a->start);
            gtk_label_set_text(GTK_LABEL(a->heading),name);
            gtk_label_set_text(GTK_LABEL(a->detail),"");
            a->level_preview=NULL; a->background_layers=NULL;
            if (a->settings) { gtk_widget_destroy(a->settings); a->settings=NULL; }
            gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),"welcome");
            refresh_resources(a); gtk_tree_view_expand_all(GTK_TREE_VIEW(a->tree)); status(a,"Project open.");
            g_free(name); g_free(title);
        }
        g_free(project_file); g_free(script); g_free(project);
    }
    g_free(games); gtk_widget_destroy(dialog);
}
typedef struct { GWeakRef window; GSubprocess *process; } RunnerWait;
static void runner_finished(GObject *object,GAsyncResult *result,gpointer data) {
    RunnerWait *wait=data; GError *error=NULL; g_subprocess_wait_finish(G_SUBPROCESS(object),result,&error);
    if (error) { g_warning("Level runner: %s",error->message); g_clear_error(&error); }
    GtkWidget *window=g_weak_ref_get(&wait->window);
    if (window) {
        App *a=g_object_get_data(G_OBJECT(window),"blastgfx-app");
        if (a && a->runner==G_SUBPROCESS(object)) {
            g_clear_object(&a->runner);
            gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),a->before_game ? a->before_game : "welcome");
            gtk_widget_destroy(a->game_view); a->game_view=NULL;
            g_clear_pointer(&a->before_game,g_free);
            gtk_widget_set_sensitive(a->run_button,TRUE);
            gtk_widget_set_sensitive(a->stop_button,FALSE);
            status(a,a->stop_requested ? "Level stopped." : "Level closed.");
        }
        g_object_unref(window);
    }
    g_weak_ref_clear(&wait->window); g_object_unref(wait->process); g_free(wait);
}
static void stop_level(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    if (!a->runner) return;
    a->stop_requested=TRUE;
    gtk_widget_set_sensitive(a->stop_button,FALSE);
    status(a,"Stopping level...");
    g_subprocess_force_exit(a->runner);
}
static void workspace_mode_changed(GtkToggleButton *button,gpointer data) {
    App *a=data; if(!gtk_toggle_button_get_active(button)) return;
    gboolean is3d=g_object_get_data(G_OBJECT(button),"mode-3d")!=NULL;
    if(a->runner && is3d) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->mode_2d),TRUE);
        status(a,"The current game runs in 2D. Stop before switching workspaces."); return;
    }
    if(is3d) {
        g_free(a->before_3d); a->before_3d=g_strdup(gtk_stack_get_visible_child_name(GTK_STACK(a->workspace_stack)));
        gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),"3d");
        status(a,"3D workspace placeholder — 3D rendering is not implemented yet.");
    } else if(g_strcmp0(gtk_stack_get_visible_child_name(GTK_STACK(a->workspace_stack)),"3d")==0) {
        gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),a->before_3d && gtk_stack_get_child_by_name(GTK_STACK(a->workspace_stack),a->before_3d) ? a->before_3d : "welcome");
        status(a,"2D workspace.");
    }
}
static gboolean game_view_focus(GtkWidget *widget,GdkEventButton *event,gpointer data) {
    (void)data; gtk_widget_grab_focus(widget);
    gdk_window_focus(gtk_widget_get_window(widget),event->time); return FALSE;
}
static void run_level(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    if (a->runner) { status(a,"A level is already running."); return; }
    if (!a->project) { error_dialog(a,"Create or open a game first."); return; }
    gchar *level=a->level_path ? g_strdup(a->level_path) : NULL;
    if (!level) {
        gchar *dir=g_build_filename(a->project,"Resources","Levels",NULL);
        GDir *folder=g_dir_open(dir,0,NULL); int count=0;
        if (folder) {
            const char *name; while ((name=g_dir_read_name(folder))) if (g_str_has_suffix(name,".ini")) {
                count++; if (count==1) level=g_build_filename(dir,name,NULL);
            }
            g_dir_close(folder);
        }
        g_free(dir);
        if (count>1) { g_free(level); error_dialog(a,"Select a Level on the left, then choose Run."); return; }
    }
    if (!level) { error_dialog(a,"Add a Level first, then choose Run."); return; }
    GError *error=NULL;
    if(a->mode_2d) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->mode_2d),TRUE);
    a->before_game=g_strdup(gtk_stack_get_visible_child_name(GTK_STACK(a->workspace_stack)));
    a->game_view=gtk_drawing_area_new();
    gtk_widget_set_can_focus(a->game_view,TRUE);
    g_signal_connect(a->game_view,"button-press-event",G_CALLBACK(game_view_focus),NULL);
    gtk_widget_add_events(a->game_view,GDK_BUTTON_PRESS_MASK|GDK_KEY_PRESS_MASK|GDK_KEY_RELEASE_MASK);
    gtk_stack_add_named(GTK_STACK(a->workspace_stack),a->game_view,"game");
    gtk_widget_show(a->game_view); gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),"game");
    gtk_widget_realize(a->game_view);
    gchar *xid=g_strdup_printf("%lu",(unsigned long)GDK_WINDOW_XID(gtk_widget_get_window(a->game_view)));
    GSubprocessLauncher *launcher=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_NONE);
    g_subprocess_launcher_setenv(launcher,"SDL_VIDEO_DRIVER","x11",TRUE);
    GSubprocess *process=g_subprocess_launcher_spawn(launcher,&error,BlastGFX_RUNNER_PATH,a->project,level,"--embed",xid,NULL);
    g_object_unref(launcher); g_free(xid);
    if (!process) { gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),a->before_game); gtk_widget_destroy(a->game_view); a->game_view=NULL; g_clear_pointer(&a->before_game,g_free); error_dialog(a,error ? error->message : "Could not start the level."); g_clear_error(&error); }
    else {
        a->runner=process; a->stop_requested=FALSE;
        gtk_widget_set_sensitive(a->run_button,FALSE); gtk_widget_set_sensitive(a->stop_button,TRUE);
        RunnerWait *wait=g_new0(RunnerWait,1); g_weak_ref_init(&wait->window,a->window); wait->process=g_object_ref(process);
        g_subprocess_wait_async(process,NULL,runner_finished,wait);
        status(a,"Running.");
    }
    g_free(level);
}
static void open_code(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    gchar *program=g_find_program_in_path("code");
    if (!program) program=g_find_program_in_path("code-insiders");
    if (!program) { error_dialog(a,"VS Code was not found. Install VS Code and enable its command-line launcher."); return; }
    const char *project=a->project ? a->project : BlastGFX_EXAMPLE_DIR;
    gchar *fallback=NULL; const char *script=a->script;
    if (!script) { fallback=g_build_filename(project,"Program.cs",NULL); script=fallback; }
    if (!g_file_test(script,G_FILE_TEST_IS_REGULAR)) { error_dialog(a,"The C# game script could not be found."); g_free(program); g_free(fallback); return; }
    gchar *argv[]={program,"--new-window",(gchar *)project,"--goto",(gchar *)script,NULL};
    GError *error=NULL;
    if (!g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&error)) { error_dialog(a,error->message); g_clear_error(&error); }
    else status(a,"Opening game code in VS Code.");
    g_free(program); g_free(fallback);
}
static void update_entity_script(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    gboolean level=g_str_equal(a->resource_type,"Level"); const char *group=level ? "Levels" : "Entities";
    GtkWidget *label=a->settings ? g_object_get_data(G_OBJECT(a->settings),"entity-script-label") : NULL;
    if (!label) return;
    gchar *name=g_strdup(gtk_entry_get_text(GTK_ENTRY(a->resource_entry))); g_strstrip(name);
    if (!valid_name(name) || !a->project) gtk_label_set_text(GTK_LABEL(label),level ? "Save a Level to add its script." : "Save an Entity to add its script.");
    else {
        gchar *filename=g_strconcat(name,".cs",NULL), *path=g_build_filename(a->project,"Scripts",group,filename,NULL);
        gchar *text=g_strdup_printf("Scripts/%s/%s%s",group,filename,g_file_test(path,G_FILE_TEST_IS_REGULAR) ? "" : " (not created yet)");
        gtk_label_set_text(GTK_LABEL(label),text); g_free(text); g_free(path); g_free(filename);
    }
    g_free(name);
}
#include "event_editor.h"
static void open_entity_code(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    gboolean level=g_str_equal(a->resource_type,"Level"); const char *group=level ? "Levels" : "Entities";
    if (!a->project || !a->edit_path) { error_dialog(a,"Save this item first, then open it again to edit its code."); return; }
    gchar *program=g_find_program_in_path("code");
    if (!program) program=g_find_program_in_path("code-insiders");
    if (!program) { error_dialog(a,"VS Code was not found. Install VS Code and enable its command-line launcher."); return; }
    const char *name=gtk_entry_get_text(GTK_ENTRY(a->resource_entry));
    if (!valid_name(name)) { error_dialog(a,"The Entity name is invalid."); g_free(program); return; }
    gchar *expected=g_strconcat(name,".ini",NULL), *saved_name=g_path_get_basename(a->edit_path);
    gboolean same_name=g_str_equal(expected,saved_name); g_free(expected); g_free(saved_name);
    if (!same_name) { error_dialog(a,"Save the new Entity name before opening its code."); g_free(program); return; }
    gchar *folder=g_build_filename(a->project,"Scripts",group,NULL);
    gchar *filename=g_strconcat(name,".cs",NULL), *path=g_build_filename(folder,filename,NULL);
    if (g_mkdir_with_parents(folder,0755)!=0) { error_dialog(a,"Could not create the Entity scripts folder."); goto done; }
    if (!g_file_test(path,G_FILE_TEST_EXISTS)) {
        GFile *file=g_file_new_for_path(path); GError *error=NULL;
        GFileOutputStream *out=g_file_create(file,G_FILE_CREATE_NONE,NULL,&error);
        if (!out && !g_error_matches(error,G_IO_ERROR,G_IO_ERROR_EXISTS)) {
            error_dialog(a,error ? error->message : "Could not create the Entity script."); g_clear_error(&error); g_object_unref(file); goto done;
        }
        if (out) {
            gchar *class_name=resource_class_name(level ? "Level" : "Entity",name);
            gchar *contents=level ? g_strdup_printf("// Creation code for the %s Level.\nusing BlastGFX;\n\nnamespace Game.Levels;\n\npublic class %s : LevelScript\n{\n    public %s()\n    {\n        // CreateEntity(\"player\", 100, 250); // Entity name, x, y.\n    }\n}\n",name,class_name,class_name) : g_strdup_printf("// Code for the %s Entity.\nusing BlastGFX;\nnamespace Game.Entities;\n\npublic class %s : EntityScript\n{\n    // %s is created at the position requested by the Level.\n    public override void OnCreate() { }\n    public override void OnStep() { }\n\n    public override void OnKeyPressed(Key key)\n    {\n        if (key == Key.Q)\n        {\n            // Runs once when Q goes down.\n        }\n    }\n\n    public override void OnKeyHeld(Key key) { }\n    public override void OnKeyReleased(Key key) { }\n    public override void OnKeyTapped(Key key) { }\n    public override void OnTimer(string name) { }\n}\n",name,class_name,class_name);
            g_free(class_name);
            gboolean ok=g_output_stream_write_all(G_OUTPUT_STREAM(out),contents,strlen(contents),NULL,NULL,&error) && g_output_stream_close(G_OUTPUT_STREAM(out),NULL,&error);
            g_free(contents); g_object_unref(out);
            if (!ok) { error_dialog(a,error ? error->message : "Could not write the Entity script."); g_clear_error(&error); g_object_unref(file); goto done; }
        }
        g_clear_error(&error); g_object_unref(file);
    }
    gchar *argv[]={program,"--new-window",a->project,"--goto",path,NULL}; GError *error=NULL;
    if (!g_spawn_async(NULL,argv,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&error)) { error_dialog(a,error->message); g_clear_error(&error); }
    else { update_entity_script(NULL,a); status(a,"Opening this item's C# code in VS Code. Save changes in VS Code."); }
done:
    g_free(path); g_free(filename); g_free(folder); g_free(program);
}
static void setting_row(GtkGrid *grid, int row, const char *name, GtkWidget *control) {
    GtkWidget *label=gtk_label_new(name);
    gtk_widget_set_halign(label,GTK_ALIGN_START);
    gtk_grid_attach(grid,label,0,row,1,1);
    gtk_widget_set_hexpand(control,TRUE);
    gtk_grid_attach(grid,control,1,row,1,1);
}
static GtkWidget *number(double min,double max,double step,double value) {
    GtkWidget *spin=gtk_spin_button_new_with_range(min,max,step);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin),value); return spin;
}
static GtkWidget *choice(const char *first,const char *second,const char *third) {
    GtkWidget *c=gtk_combo_box_text_new(); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c),first);
    if(second) gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c),second);
    if(third) gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c),third);
    gtk_combo_box_set_active(GTK_COMBO_BOX(c),0); return c;
}
static GtkWidget *resource_choice(App *a,const char *group) {
    GtkWidget *pick=choice("None",NULL,NULL);
    if (!a->project) return pick;
    gchar *folder=g_build_filename(a->project,"Resources",group,NULL); GDir *dir=g_dir_open(folder,0,NULL);
    if (dir) {
        const char *name;
        while ((name=g_dir_read_name(dir))) {
            if (!g_str_has_suffix(name,".ini")) continue;
            gchar *path=g_build_filename(folder,name,NULL); GKeyFile *file=g_key_file_new();
            if (g_key_file_load_from_file(file,path,G_KEY_FILE_NONE,NULL)) {
                gchar *resource=g_key_file_get_string(file,"Resource","Name",NULL);
                if (resource) gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pick),resource);
                g_free(resource);
            }
            g_key_file_unref(file); g_free(path);
        }
        g_dir_close(dir);
    }
    g_free(folder); return pick;
}
static GtkWidget *file_picker(const char *title) {
    return gtk_file_chooser_button_new(title,GTK_FILE_CHOOSER_ACTION_OPEN);
}
static void close_resource(GtkWidget *button, gpointer data) {
    (void)button; App *a=data;
    gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),"welcome");
    g_clear_pointer(&a->edit_path,g_free);
    a->background_layers=NULL; a->level_preview=NULL;
    if (a->settings) { gtk_widget_destroy(a->settings); a->settings=NULL; }
}
static gboolean sprite_settings_valid(App *a);
static const char *sprite_image_problem(App *a);
typedef struct { gchar *path,*before,*after; } RenameLevel;
static void rename_level_free(gpointer data) { RenameLevel *r=data; g_free(r->path); g_free(r->before); g_free(r->after); g_free(r); }
static gboolean rename_resource(App *a,const char *name,const char *path,GKeyFile *entity,GError **error) {
    gchar *old_file=g_path_get_basename(a->edit_path), *old_name=g_strndup(old_file,strlen(old_file)-4);
    gchar *old_script_name=g_strconcat(old_name,".cs",NULL), *new_script_name=g_strconcat(name,".cs",NULL);
    gboolean script_resource=g_str_equal(a->resource_type,"Entity") || g_str_equal(a->resource_type,"Level");
    const char *script_group=g_str_equal(a->resource_type,"Level") ? "Levels" : "Entities";
    gchar *old_script=g_build_filename(a->project,"Scripts",script_group,old_script_name,NULL);
    gchar *new_script=g_build_filename(a->project,"Scripts",script_group,new_script_name,NULL);
    gchar *old_event_name=g_strconcat(old_name,".ini",NULL), *new_event_name=g_strconcat(name,".ini",NULL);
    gchar *old_events=g_build_filename(a->project,"Scripts","Events",script_group,old_event_name,NULL);
    gchar *new_events=g_build_filename(a->project,"Scripts","Events",script_group,new_event_name,NULL);
    g_free(old_event_name); g_free(new_event_name);
    gboolean has_events=script_resource && g_file_test(old_events,G_FILE_TEST_EXISTS), events_moved=FALSE;
    gboolean has_script=script_resource && g_file_test(old_script,G_FILE_TEST_EXISTS), moved=FALSE, created=FALSE, ok=FALSE;
    gchar *script_before=NULL, *script_after=NULL;
    GPtrArray *levels=g_ptr_array_new_with_free_func(rename_level_free); guint written=0;
    if (g_file_test(path,G_FILE_TEST_EXISTS) || (script_resource && (g_file_test(new_script,G_FILE_TEST_EXISTS) || g_file_test(new_events,G_FILE_TEST_EXISTS)))) {
        g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_EXISTS,"An Entity or script with that name already exists."); goto done;
    }
    if (has_script) {
        if (!g_file_get_contents(old_script,&script_before,NULL,error)) goto done;
        gchar *old_class=resource_class_name(a->resource_type,old_name), *new_class=resource_class_name(a->resource_type,name);
        gchar *escaped=g_regex_escape_string(old_class,-1);
        gchar *pattern=g_strdup_printf("(?<=class )%s\\b",escaped);
        GRegex *class_pattern=g_regex_new(pattern,0,0,NULL);
        if (!g_regex_match(class_pattern,script_before,0,NULL)) {
            g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"The Entity's class name differs from its saved name. Update the class in VS Code before renaming.");
            g_regex_unref(class_pattern); g_free(pattern); g_free(escaped); g_free(old_class); g_free(new_class); goto done;
        }
        gchar *renamed=g_regex_replace_literal(class_pattern,script_before,-1,0,new_class,0,NULL);
        g_regex_unref(class_pattern); g_free(pattern);
        pattern=g_strdup_printf("(?<=public )%s(?=\\s*\\()",escaped);
        GRegex *ctor_pattern=g_regex_new(pattern,0,0,NULL);
        script_after=g_regex_replace_literal(ctor_pattern,renamed,-1,0,new_class,0,NULL);
        g_regex_unref(ctor_pattern); g_free(renamed); g_free(pattern); g_free(escaped); g_free(old_class); g_free(new_class);
    }
    const char *ref_group=g_str_equal(a->resource_type,"Sprite") ? "Entities" : "Levels";
    gchar *folder=g_build_filename(a->project,"Resources",ref_group,NULL);
    GError *dir_error=NULL; GDir *dir=g_dir_open(folder,0,&dir_error);
    if (!dir && !g_error_matches(dir_error,G_FILE_ERROR,G_FILE_ERROR_NOENT)) { g_propagate_error(error,dir_error); g_free(folder); goto done; }
    g_clear_error(&dir_error);
    if (dir) {
        const char *entry;
        while ((entry=g_dir_read_name(dir))) {
            if (!g_str_has_suffix(entry,".ini")) continue;
            gchar *level_path=g_build_filename(folder,entry,NULL), *contents=NULL; gsize size=0;
            if (!g_file_get_contents(level_path,&contents,&size,error)) { g_free(level_path); g_dir_close(dir); g_free(folder); goto done; }
            GKeyFile *level=g_key_file_new();
            if (!g_key_file_load_from_data(level,contents,size,G_KEY_FILE_KEEP_COMMENTS|G_KEY_FILE_KEEP_TRANSLATIONS,error)) { g_key_file_unref(level); g_free(contents); g_free(level_path); g_dir_close(dir); g_free(folder); goto done; }
            gboolean changed=FALSE;
            const char *key=g_str_equal(a->resource_type,"Entity") ? "Player" : g_str_equal(a->resource_type,"Sprite") ? "Sprite" : g_str_equal(a->resource_type,"Background") ? "Background" : NULL;
            gchar *player=key ? g_key_file_get_string(level,"Settings",key,NULL) : NULL;
            if (key && g_strcmp0(player,old_name)==0) { g_key_file_set_string(level,"Settings",key,name); changed=TRUE; }
            if (g_str_equal(a->resource_type,"Background")) {
                gsize groups_count=0; gchar **groups=g_key_file_get_groups(level,&groups_count);
                for (gsize i=0;i<groups_count;i++) if (g_str_has_prefix(groups[i],"Background ")) {
                    gchar *value=g_key_file_get_string(level,groups[i],"Name",NULL);
                    if (g_strcmp0(value,old_name)==0) { g_key_file_set_string(level,groups[i],"Name",name); changed=TRUE; }
                    g_free(value);
                }
                g_strfreev(groups);
            }
            if (changed) {
                RenameLevel *r=g_new0(RenameLevel,1); r->path=level_path; r->before=contents; r->after=g_key_file_to_data(level,NULL,NULL); g_ptr_array_add(levels,r);
            } else { g_free(contents); g_free(level_path); }
            g_free(player); g_key_file_unref(level);
        }
        g_dir_close(dir);
    }
    g_free(folder);
    GFile *target=g_file_new_for_path(path); GFileOutputStream *out=g_file_create(target,G_FILE_CREATE_NONE,NULL,error); g_object_unref(target);
    if (!out) goto done;
    created=TRUE; gchar *data=g_key_file_to_data(entity,NULL,NULL);
    gboolean saved=g_output_stream_write_all(G_OUTPUT_STREAM(out),data,strlen(data),NULL,NULL,error) && g_output_stream_close(G_OUTPUT_STREAM(out),NULL,error);
    g_free(data); g_object_unref(out); if (!saved) goto rollback;
    if (has_script) {
        GFile *src=g_file_new_for_path(old_script), *dst=g_file_new_for_path(new_script);
        moved=g_file_move(src,dst,G_FILE_COPY_NONE,NULL,NULL,NULL,error); g_object_unref(src); g_object_unref(dst);
        if (!moved) goto rollback;
        if (!g_file_set_contents(new_script,script_after,-1,error)) goto rollback;
    }
    if (has_events) {
        GFile *src=g_file_new_for_path(old_events), *dst=g_file_new_for_path(new_events);
        events_moved=g_file_move(src,dst,G_FILE_COPY_NONE,NULL,NULL,NULL,error); g_object_unref(src); g_object_unref(dst);
        if (!events_moved) goto rollback;
    }
    for (;written<levels->len;written++) {
        RenameLevel *r=g_ptr_array_index(levels,written);
        if (!g_file_set_contents(r->path,r->after,-1,error)) goto rollback;
    }
    if (g_unlink(a->edit_path)!=0) { g_set_error(error,G_FILE_ERROR,g_file_error_from_errno(errno),"Could not finish renaming: %s",g_strerror(errno)); goto rollback; }
    ok=TRUE; goto done;
rollback:
    if (events_moved && g_rename(new_events,old_events)!=0) g_warning("Could not restore event bodies %s",old_events);
    while (written>0) { RenameLevel *r=g_ptr_array_index(levels,--written); if (!g_file_set_contents(r->path,r->before,-1,NULL)) g_warning("Could not restore %s after rename failure",r->path); }
    if (moved) {
        if (!g_file_set_contents(new_script,script_before,-1,NULL)) g_warning("Could not restore script contents %s",new_script);
        if (g_rename(new_script,old_script)!=0) g_warning("Could not restore entity script %s",old_script);
    }
    if (created && g_unlink(path)!=0) g_warning("Could not remove incomplete entity %s",path);
done:
    g_ptr_array_unref(levels); g_free(script_before); g_free(script_after); g_free(old_file); g_free(old_name); g_free(old_script_name); g_free(new_script_name); g_free(old_script); g_free(new_script); g_free(old_events); g_free(new_events); return ok;
}
/* Copy a background image into the game, unless it is already in its assets folder. */
static gchar *import_background(App *a, gchar **created, GError **error) {
    GtkWidget *chooser=gtk_grid_get_child_at(GTK_GRID(a->resource_grid),1,0);
    gchar *source=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
    if (!source) { g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_ARGUMENT,"Choose an image for this background."); return NULL; }
    int width=0,height=0;
    if (!gdk_pixbuf_get_file_info(source,&width,&height) || width<1 || height<1 || width>8192 || height>8192) {
        g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Choose a readable image no larger than 8192 x 8192 pixels."); g_free(source); return NULL;
    }
    gchar *assets=g_build_filename(a->project,"Assets","Backgrounds",NULL);
    if (g_mkdir_with_parents(assets,0755)!=0) {
        g_set_error(error,G_IO_ERROR,g_io_error_from_errno(errno),"Could not create the background assets folder: %s",g_strerror(errno));
        g_free(source); g_free(assets); return NULL;
    }
    GFile *source_file=g_file_new_for_path(source), *asset_dir=g_file_new_for_path(assets);
    gchar *relative=NULL;
    if (g_file_has_prefix(source_file,asset_dir)) {
        GFile *project=g_file_new_for_path(a->project);
        relative=g_file_get_relative_path(project,source_file); g_object_unref(project);
    } else {
        gchar *base=g_path_get_basename(source), *id=g_uuid_string_random();
        gchar *filename=g_strconcat(id,"-",base,NULL), *destination=g_build_filename(assets,filename,NULL);
        GFile *target=g_file_new_for_path(destination);
        if (g_file_copy(source_file,target,G_FILE_COPY_NONE,NULL,NULL,NULL,error)) {
            relative=g_build_filename("Assets","Backgrounds",filename,NULL);
            *created=g_strdup(destination);
        }
        g_object_unref(target); g_free(destination); g_free(filename); g_free(id); g_free(base);
    }
    g_object_unref(source_file); g_object_unref(asset_dir); g_free(source); g_free(assets);
    return relative;
}

static void create_resource(GtkWidget *button, gpointer data) {
    (void)button; App *a=data;
    if (!a->project) { error_dialog(a,"Create or open a game first."); return; }
    gchar *name=g_strdup(gtk_entry_get_text(GTK_ENTRY(a->resource_entry))); g_strstrip(name);
    if (!valid_name(name)) { error_dialog(a,"Give this item a name using letters, numbers, spaces, hyphens or underscores."); g_free(name); return; }
    if (g_str_equal(a->resource_type,"Sprite") && sprite_image_problem(a)) {
        error_dialog(a,sprite_image_problem(a)); g_free(name); return;
    }
    if (g_str_equal(a->resource_type,"Sprite") && !sprite_settings_valid(a)) {
        error_dialog(a,"Choose a row and columns that exist on the sprite sheet."); g_free(name); return;
    }
    int index=resource_index(a->resource_type);
    if (index<0) { g_free(name); return; }
    gchar *dir=g_build_filename(a->project,"Resources",resource_groups[index],NULL);
    if (g_mkdir_with_parents(dir,0755)!=0) { error_dialog(a,"Could not create the resource folder."); g_free(dir); g_free(name); return; }
    gchar *filename=g_strconcat(name,".ini",NULL), *path=g_build_filename(dir,filename,NULL);
    gchar *imported=NULL, *created_asset=NULL;
    if (g_str_equal(a->resource_type,"Background")) {
        GError *import_error=NULL; imported=import_background(a,&created_asset,&import_error);
        if (!imported) { error_dialog(a,import_error ? import_error->message : "Could not import this image."); g_clear_error(&import_error); g_free(path); g_free(filename); g_free(dir); g_free(name); return; }
    }
    GKeyFile *file=g_key_file_new();
    if (a->edit_path) g_key_file_load_from_file(file,a->edit_path,G_KEY_FILE_KEEP_COMMENTS,NULL);
    g_key_file_set_string(file,"Resource","Name",name);
    g_key_file_set_string(file,"Resource","Type",a->resource_type);
    for (int row=0;row<19;row++) {
        GtkWidget *label=gtk_grid_get_child_at(GTK_GRID(a->resource_grid),0,row);
        GtkWidget *control=gtk_grid_get_child_at(GTK_GRID(a->resource_grid),1,row);
        if (!label || !control) continue;
        const char *key=gtk_label_get_text(GTK_LABEL(label)); gchar *value=NULL;
        if (GTK_IS_SPIN_BUTTON(control)) { char buf[G_ASCII_DTOSTR_BUF_SIZE]; g_ascii_dtostr(buf,sizeof(buf),gtk_spin_button_get_value(GTK_SPIN_BUTTON(control))); value=g_strdup(buf); }
        else if (GTK_IS_COMBO_BOX_TEXT(control)) {
            const char *id=gtk_combo_box_get_active_id(GTK_COMBO_BOX(control));
            value=id ? g_strdup(id) : gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(control));
        }
        else if (GTK_IS_FILE_CHOOSER(control)) value=(imported && g_str_equal(key,"Image")) ? g_strdup(imported) : gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(control));
        else if (GTK_IS_TOGGLE_BUTTON(control)) value=g_strdup(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(control)) ? "true" : "false");
        else if (GTK_IS_FONT_CHOOSER(control)) value=gtk_font_chooser_get_font(GTK_FONT_CHOOSER(control));
        if (value) { g_key_file_set_string(file,"Settings",key,value); g_free(value); }
    }
    if (g_str_equal(a->resource_type,"Level") && a->background_layers) {
        GList *rows=gtk_container_get_children(GTK_CONTAINER(a->background_layers)); int count=0;
        for (GList *node=rows;node;node=node->next) {
            GtkWidget *row=GTK_WIDGET(node->data);
            GtkWidget *pick=g_object_get_data(G_OBJECT(row),"background-pick");
            gchar *value=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pick));
            gchar *section=g_strdup_printf("Background %d",++count);
            g_key_file_set_string(file,section,"Name",value ? value : "None");
            g_free(value); g_free(section);
        }
        g_list_free(rows); g_key_file_set_integer(file,"Backgrounds","Count",count);
    }
    if(g_str_equal(a->resource_type,"Entity")){const char *vertices=g_object_get_data(G_OBJECT(a->resource_grid),"mask-vertices");if(vertices)g_key_file_set_value(file,"Settings","Mask vertices",vertices);}
    gsize length; gchar *contents=g_key_file_to_data(file,&length,NULL);
    GFile *target=g_file_new_for_path(path); GError *error=NULL;
    gboolean renaming=a->edit_path && g_strcmp0(a->edit_path,path)!=0;
    GFileOutputStream *stream=renaming ? NULL : a->edit_path ? g_file_replace(target,NULL,FALSE,G_FILE_CREATE_NONE,NULL,&error)
                                            : g_file_create(target,G_FILE_CREATE_NONE,NULL,&error);
    gboolean ok=FALSE;
    if (renaming) ok=rename_resource(a,name,path,file,&error);
    else if (stream) {
        ok=g_output_stream_write_all(G_OUTPUT_STREAM(stream),contents,length,NULL,NULL,&error);
        if (ok) ok=g_output_stream_close(G_OUTPUT_STREAM(stream),NULL,&error);
        g_object_unref(stream);
    }
    if (!ok) { if (created_asset) { GFile *orphan=g_file_new_for_path(created_asset); g_file_delete(orphan,NULL,NULL); g_object_unref(orphan); } gchar *message=g_strdup_printf("Could not save the item: %s",error ? error->message : "Unknown error"); error_dialog(a,message); g_free(message); g_clear_error(&error); }
    else {
        if (renaming && a->level_path && g_str_equal(a->level_path,a->edit_path)) { g_free(a->level_path); a->level_path=g_strdup(path); }
        gchar *message=g_strdup_printf("%s '%s' %s.",a->resource_type,name,a->edit_path ? "saved" : "added to the project");
        refresh_resources(a); gtk_tree_view_expand_all(GTK_TREE_VIEW(a->tree)); close_resource(NULL,a); status(a,message); g_free(message);
    }
    g_object_unref(target); g_free(contents); g_key_file_unref(file); g_free(imported); g_free(created_asset); g_free(path); g_free(filename); g_free(dir); g_free(name);
}
static void parallax_toggled(GtkToggleButton *toggle, gpointer data) {
    GtkWidget *control=GTK_WIDGET(data);
    gtk_widget_set_visible(control,gtk_toggle_button_get_active(toggle));
}
static void remove_background(GtkWidget *button, gpointer data) {
    (void)button; GtkWidget *row=GTK_WIDGET(data); App *a=g_object_get_data(G_OBJECT(row),"app");
    gtk_widget_destroy(row); if (a && a->level_preview) gtk_widget_queue_draw(a->level_preview);
}
static void level_layer_changed(GtkComboBox *combo,gpointer data) {
    (void)combo; App *a=data; if (a->level_preview) gtk_widget_queue_draw(a->level_preview);
}
static void add_background_layer(App *a, const char *selected) {
    GtkWidget *row=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    g_object_set_data(G_OBJECT(row),"app",a);
    GtkWidget *pick=gtk_combo_box_text_new(); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pick),"None");
    int selected_index=0, index=1;
    if (a->project) {
        gchar *folder=g_build_filename(a->project,"Resources","Backgrounds",NULL);
        GDir *dir=g_dir_open(folder,0,NULL);
        if (dir) {
            const char *name;
            while ((name=g_dir_read_name(dir))) {
                if (!g_str_has_suffix(name,".ini")) continue;
                gchar *path=g_build_filename(folder,name,NULL); GKeyFile *file=g_key_file_new();
                if (g_key_file_load_from_file(file,path,G_KEY_FILE_NONE,NULL)) {
                    gchar *resource=g_key_file_get_string(file,"Resource","Name",NULL);
                    if (resource) {
                        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pick),resource);
                        if (g_strcmp0(resource,selected)==0) selected_index=index;
                        index++; g_free(resource);
                    }
                }
                g_key_file_unref(file); g_free(path);
            }
            g_dir_close(dir);
        }
        g_free(folder);
    }
    if (selected && selected_index==0 && !g_str_equal(selected,"None")) {
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(pick),selected); selected_index=index;
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(pick),selected_index);
    g_signal_connect(pick,"changed",G_CALLBACK(level_layer_changed),a);
    gtk_widget_set_hexpand(pick,TRUE);
    GtkWidget *remove=gtk_button_new_with_label("Remove");
    g_signal_connect(remove,"clicked",G_CALLBACK(remove_background),row);
    gtk_box_pack_start(GTK_BOX(row),pick,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(row),remove,FALSE,FALSE,0);
    g_object_set_data(G_OBJECT(row),"background-pick",pick);
    gtk_box_pack_start(GTK_BOX(a->background_layers),row,FALSE,FALSE,0);
    gtk_widget_show_all(row);
    if (a->level_preview) gtk_widget_queue_draw(a->level_preview);
}
static void add_background_clicked(GtkWidget *button, gpointer data) {
    (void)button; add_background_layer(data,NULL);
}
typedef struct {
    GtkWidget *chooser,*width,*height,*fps,*loop,*offset_x,*offset_y,*gap_x,*gap_y,*row,*col_first,*col_last;
    GtkWidget *sheet,*preview,*message,*play_button,*owner,*transparency_message,*zoom_label;
    double zoom,pan_x,pan_y,drag_x,drag_y;gboolean panning;
    GdkPixbuf *image;
    cairo_surface_t *surface;
    gchar *path;
    guint timer, generation;
    gint frame;
    gint legacy_first,legacy_last;
    gboolean legacy_pending;
    gint64 last_tick;
    gboolean playing;
    gboolean format_allowed,has_transparent_pixels;
} SpriteEditor;

static const char *sprite_image_problem(App *a) {
    SpriteEditor *s=g_object_get_data(G_OBJECT(a->settings),"sprite-editor");
    if (!s || !s->path) return "Choose a PNG, WebP, or GIF image for this Sprite.";
    if (!s->format_allowed) return "Sprites must use a PNG, WebP, or GIF image. Choose a supported file.";
    if (!s->image) return "The Sprite image could not be opened. Choose a readable image up to 8192 × 8192 pixels.";
    return NULL;
}
static gboolean image_has_transparency(GdkPixbuf *image) {
    if (!gdk_pixbuf_get_has_alpha(image)) return FALSE;
    int w=gdk_pixbuf_get_width(image),h=gdk_pixbuf_get_height(image),stride=gdk_pixbuf_get_rowstride(image),channels=gdk_pixbuf_get_n_channels(image);
    const guchar *pixels=gdk_pixbuf_read_pixels(image);
    for (int y=0;y<h;y++) for (int x=0;x<w;x++) if (pixels[y*stride+x*channels+3]<255) return TRUE;
    return FALSE;
}

static void sprite_geometry(SpriteEditor *s,int *cols,int *rows) {
    *cols=*rows=0; if (!s->image) return;
    int iw=gdk_pixbuf_get_width(s->image), ih=gdk_pixbuf_get_height(s->image);
    int fw=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->width));
    int fh=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->height));
    int x=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->offset_x));
    int y=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->offset_y));
    int gx=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->gap_x));
    int gy=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->gap_y));
    if (iw-x>=fw && ih-y>=fh) { *cols=1+(iw-x-fw)/(fw+gx); *rows=1+(ih-y-fh)/(fh+gy); }
}
static gboolean sprite_range(SpriteEditor *s,int total,int *first,int *last) {
    int cols,rows; sprite_geometry(s,&cols,&rows);
    int row=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->row));
    int start=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->col_first));
    int end=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->col_last));
    if (!end) end=cols;
    if (cols<=0 || row<1 || row>rows || start<1 || start>cols || end<start || end>cols) return FALSE;
    *first=(row-1)*cols+start-1; *last=(row-1)*cols+end-1;
    return *first>=0 && *last<total;
}
static gboolean sprite_settings_valid(App *a) {
    SpriteEditor *s=g_object_get_data(G_OBJECT(a->settings),"sprite-editor");
    if (!s || !s->image) return TRUE;
    int cols,rows,first,last; sprite_geometry(s,&cols,&rows);
    return sprite_range(s,cols*rows,&first,&last);
}
static void sprite_transform(SpriteEditor *s,double *scale,double *left,double *top){int w=gtk_widget_get_allocated_width(s->sheet),h=gtk_widget_get_allocated_height(s->sheet);int iw=s->image?gdk_pixbuf_get_width(s->image):1,ih=s->image?gdk_pixbuf_get_height(s->image):1;*scale=s->zoom>0?s->zoom:MIN((double)MAX(1,w-40)/iw,(double)MAX(1,h-40)/ih);*scale=CLAMP(*scale,.02,32);*left=(w-iw**scale)/2+s->pan_x;*top=(h-ih**scale)/2+s->pan_y;}
static void sprite_zoom_clicked(GtkButton *button,gpointer data){SpriteEditor *s=data;const char *action=g_object_get_data(G_OBJECT(button),"zoom-action");double scale,x,y;sprite_transform(s,&scale,&x,&y);if(!strcmp(action,"Fit")){s->zoom=0;s->pan_x=s->pan_y=0;}else if(!strcmp(action,"100%")){s->zoom=1;s->pan_x=s->pan_y=0;}else s->zoom=CLAMP(scale*(!strcmp(action,"+")?1.25:.8),.02,32);gtk_widget_queue_draw(s->sheet);}
static gboolean sprite_canvas_button(GtkWidget *widget,GdkEventButton *event,gpointer data){(void)widget;SpriteEditor *s=data;if(event->button==2){s->panning=event->type==GDK_BUTTON_PRESS;s->drag_x=event->x;s->drag_y=event->y;return TRUE;}return FALSE;}
static gboolean sprite_canvas_motion(GtkWidget *widget,GdkEventMotion *event,gpointer data){SpriteEditor *s=data;if(!s->panning)return FALSE;s->pan_x+=event->x-s->drag_x;s->pan_y+=event->y-s->drag_y;s->drag_x=event->x;s->drag_y=event->y;gtk_widget_queue_draw(widget);return TRUE;}
static gboolean sprite_canvas_scroll(GtkWidget *widget,GdkEventScroll *event,gpointer data){if(!(event->state&GDK_CONTROL_MASK))return FALSE;SpriteEditor *s=data;double dx=0,dy=0;if(!gdk_event_get_scroll_deltas((GdkEvent*)event,&dx,&dy))dy=event->direction==GDK_SCROLL_UP?-1:1;double old,left,top;sprite_transform(s,&old,&left,&top);double ix=(event->x-left)/old,iy=(event->y-top)/old;s->zoom=CLAMP(old*pow(1.2,-dy),.02,32);double scale,nx,ny;sprite_transform(s,&scale,&nx,&ny);s->pan_x+=event->x-(nx+ix*scale);s->pan_y+=event->y-(ny+iy*scale);gtk_widget_queue_draw(widget);return TRUE;}
static gboolean sprite_draw(GtkWidget *widget,cairo_t *cr,gpointer data) {
    SpriteEditor *s=data; int w=gtk_widget_get_allocated_width(widget),h=gtk_widget_get_allocated_height(widget);
    cairo_set_source_rgb(cr,0.18,0.20,0.23); cairo_paint(cr);
    if (!s->image) {
        cairo_set_source_rgb(cr,0.82,0.84,0.88); cairo_move_to(cr,16,28);
        cairo_show_text(cr,"Choose an image to preview"); return FALSE;
    }
    int iw=gdk_pixbuf_get_width(s->image), ih=gdk_pixbuf_get_height(s->image);
    int cols,rows; sprite_geometry(s,&cols,&rows);
    int fw=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->width));
    int fh=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->height));
    int ox=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->offset_x));
    int oy=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->offset_y));
    int gx=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->gap_x));
    int gy=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s->gap_y));
    gboolean whole=widget==s->sheet;
    if (!whole && (!cols || !rows)) return FALSE;
    double scale=MIN((double)(w-20)/(whole ? iw : fw),(double)(h-20)/(whole ? ih : fh));
    if (scale<=0) return FALSE;
    double draw_w=(whole ? iw : fw)*scale, draw_h=(whole ? ih : fh)*scale;
    double left=(w-draw_w)/2,top=(h-draw_h)/2;
    if(whole){sprite_transform(s,&scale,&left,&top);draw_w=iw*scale;draw_h=ih*scale;gchar *zoom=g_strdup_printf("%s%.0f%%",s->zoom>0?"":"Fit · ",scale*100);gtk_label_set_text(GTK_LABEL(s->zoom_label),zoom);g_free(zoom);}
    cairo_save(cr); cairo_rectangle(cr,left,top,draw_w,draw_h); cairo_clip(cr);
    cairo_set_source_rgb(cr,0.35,0.37,0.41); cairo_paint(cr);
    cairo_translate(cr,left,top); cairo_scale(cr,scale,scale);
    int x=0,y=0;
    if (!whole) { x=ox+(s->frame%cols)*(fw+gx); y=oy+(s->frame/cols)*(fh+gy); }
    if (!s->surface) { cairo_restore(cr); return FALSE; }
    cairo_set_source_surface(cr,s->surface,-x,-y);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_NEAREST); cairo_paint(cr);
    if (whole && cols && rows) {
        cairo_set_source_rgba(cr,0.35,0.9,1.0,0.85); cairo_set_line_width(cr,1.0/scale);
        int first=0,last=0; gboolean selected=sprite_range(s,cols*rows,&first,&last);
        int limit=0;
        for(int row=0;row<rows && limit<4000;row++) for(int col=0;col<cols && limit<4000;col++,limit++) {
            double px=ox+col*(fw+gx),py=oy+row*(fh+gy);
            if (selected && limit>=first && limit<=last) {
                cairo_set_source_rgba(cr,0.22,0.65,1.0,0.20);
                cairo_rectangle(cr,px,py,fw,fh); cairo_fill(cr);
            }
            cairo_set_source_rgba(cr,0.35,0.9,1.0,0.9);
            cairo_rectangle(cr,px,py,fw,fh); cairo_stroke(cr);
            if (fw*scale>=35 && fh*scale>=20) {
                char coordinates[32]; g_snprintf(coordinates,sizeof(coordinates),"%d,%d",row+1,col+1);
                cairo_set_font_size(cr,11.0/scale);
                cairo_set_source_rgba(cr,0,0,0,0.75);
                cairo_rectangle(cr,px+2/scale,py+2/scale,36/scale,15/scale); cairo_fill(cr);
                cairo_set_source_rgb(cr,1,1,1); cairo_move_to(cr,px+4/scale,py+13/scale); cairo_show_text(cr,coordinates);
            }
        }
    }
    cairo_restore(cr); return FALSE;
}
static void sprite_refresh(SpriteEditor *s) {
    int cols,rows; sprite_geometry(s,&cols,&rows);
    int total=cols*rows,first=0,last=0;
    gboolean valid_range=sprite_range(s,total,&first,&last);
    if (s->frame>=total || (valid_range && (s->frame<first || s->frame>last))) s->frame=valid_range ? first : 0;
    gchar *message;
    if (!s->image) message=g_strdup("No image selected.");
    else if (!total) message=g_strdup("No complete frames fit.");
    else if (!valid_range) message=g_strdup("Choose a valid row and column range.");
    else if (gtk_spin_button_get_value(GTK_SPIN_BUTTON(s->fps))<=0) message=g_strdup("Animation speed: 0 FPS.");
    else message=g_strdup_printf("%d frames (%d columns x %d rows)%s",total,cols,rows,total>4000 ? " — grid preview limited to 4000" : "");
    gtk_label_set_text(GTK_LABEL(s->message),message); g_free(message);
    gtk_widget_queue_draw(s->sheet); gtk_widget_queue_draw(s->preview);
}
static void sprite_apply_legacy(SpriteEditor *s) {
    int cols,rows; sprite_geometry(s,&cols,&rows);
    if (!s->legacy_pending || !cols || !rows) return;
    s->legacy_pending=FALSE;
    int first=MAX(s->legacy_first,1), last=s->legacy_last ? s->legacy_last : cols*rows;
    int row=(first-1)/cols+1;
    if (row>rows || last<first || (last-1)/cols+1!=row) {
        gtk_label_set_text(GTK_LABEL(s->message),"Earlier selection spans rows. Choose a row and columns before saving.");
        return;
    }
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->row),row);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->col_first),(first-1)%cols+1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->col_last),(last-1)%cols+1);
}
static void sprite_control_changed(GtkWidget *widget,gpointer data) { (void)widget; SpriteEditor *s=data; s->generation++; s->frame=0; sprite_refresh(s); }
static void sprite_play(GtkButton *button,gpointer data);
static void sprite_image_changed(GtkFileChooser *chooser,gpointer data) {
    SpriteEditor *s=data; gchar *path=gtk_file_chooser_get_filename(chooser);
    if (g_strcmp0(path,s->path)==0) { g_free(path); return; }
    s->generation++;s->zoom=0;s->pan_x=s->pan_y=0; g_clear_object(&s->image);
    if (s->surface) { cairo_surface_destroy(s->surface); s->surface=NULL; }
    g_free(s->path); s->path=path; s->frame=0;
    s->format_allowed=FALSE; s->has_transparent_pixels=FALSE;
    if (path) {
        int w=0,h=0;
        GdkPixbufFormat *format=gdk_pixbuf_get_file_info(path,&w,&h);
        gchar *format_name=format ? gdk_pixbuf_format_get_name(format) : NULL;
        s->format_allowed=format_name && (g_str_equal(format_name,"png") || g_str_equal(format_name,"webp") || g_str_equal(format_name,"gif"));
        g_free(format_name);
        if (s->format_allowed && w>0 && h>0 && w<=8192 && h<=8192) {
            GError *error=NULL; s->image=gdk_pixbuf_new_from_file(path,&error); g_clear_error(&error);
            if (s->image) {
                s->has_transparent_pixels=image_has_transparency(s->image);
                s->surface=gdk_cairo_surface_create_from_pixbuf(s->image,1,NULL);
                if (cairo_surface_status(s->surface)!=CAIRO_STATUS_SUCCESS) {
                    cairo_surface_destroy(s->surface); s->surface=NULL; g_clear_object(&s->image);
                }
            }
        }
    }
    sprite_refresh(s);
    sprite_apply_legacy(s);
    if (!path) gtk_label_set_text(GTK_LABEL(s->transparency_message),"No image selected.");
    else if (!s->format_allowed) gtk_label_set_text(GTK_LABEL(s->transparency_message),"Unsupported format. Use PNG, WebP, or GIF.");
    else if (!s->image) gtk_label_set_text(GTK_LABEL(s->transparency_message),"Could not open this image (maximum 8192 × 8192 pixels).");
    else if (!s->has_transparent_pixels) gtk_label_set_text(GTK_LABEL(s->transparency_message),"Warning: no transparency.");
    else gtk_label_set_text(GTK_LABEL(s->transparency_message),"Transparency detected.");
    if (s->image && !s->playing) sprite_play(GTK_BUTTON(s->play_button),s);
}
static gboolean sprite_find_bands(const gboolean *occupied,int length,int *start,int *size,int *gap,int *count) {
    int first=-1,last_end=-1,expected_size=-1,expected_gap=-1,n=0;
    for (int i=0;i<length;) {
        while (i<length && !occupied[i]) i++;
        if (i==length) break;
        int begin=i; while (i<length && occupied[i]) i++;
        int width=i-begin;
        if (n==0) { first=begin; expected_size=width; }
        else {
            int separation=begin-last_end;
            if (width!=expected_size || (expected_gap>=0 && separation!=expected_gap)) return FALSE;
            expected_gap=separation;
        }
        last_end=i; n++;
    }
    if (!n) return FALSE;
    *start=first; *size=expected_size; *gap=expected_gap<0 ? 0 : expected_gap; *count=n;
    return TRUE;
}
/* Detect thin, straight separators that span most of an opaque sheet. */
static gboolean sprite_find_grid_lines(GdkPixbuf *image, gboolean vertical, int *cell) {
    int w=gdk_pixbuf_get_width(image), h=gdk_pixbuf_get_height(image);
    int length=vertical ? w : h, cross=vertical ? h : w;
    int stride=gdk_pixbuf_get_rowstride(image), channels=gdk_pixbuf_get_n_channels(image);
    const guchar *pixels=gdk_pixbuf_read_pixels(image);
    int lines[512], n=0; gboolean previous=FALSE;
    for (int a=0;a<length;a++) {
        int hits=0;
        for (int b=0;b<cross;b++) {
            int x=vertical ? a : b, y=vertical ? b : a;
            const guchar *p=pixels+(size_t)y*stride+(size_t)x*channels;
            int max=MAX(p[0],MAX(p[1],p[2])), min=MIN(p[0],MIN(p[1],p[2]));
            if (max-min<=18 && max>=55 && max<=185) hits++;
        }
        gboolean line=(double)hits/cross>=0.80;
        if (line && !previous && n<(int)G_N_ELEMENTS(lines)) lines[n++]=a;
        previous=line;
    }
    if (n<2) return FALSE;
    double step=(double)(lines[n-1]-lines[0])/(n-1);
    if (step<4) return FALSE;
    for (int i=1;i<n;i++) if (fabs((lines[i]-lines[i-1])-step)>2.0) return FALSE;
    int cells=(int)((length+step*0.05)/step);
    if (cells<1 || cells>4096 || lines[0]>2) return FALSE;
    *cell=length/cells;
    return *cell>=1;
}
typedef struct {
    GWeakRef owner;
    GdkPixbuf *image;
    guint generation;
    gboolean success, opaque_grid;
    int x,y,fw,fh,gx,gy,nx,ny;
} SpriteDetectJob;
static void sprite_detect_job_free(gpointer data) {
    SpriteDetectJob *job=data; g_weak_ref_clear(&job->owner); g_object_unref(job->image); g_free(job);
}
static void sprite_detect_worker(GTask *task,gpointer source,gpointer task_data,GCancellable *cancel) {
    (void)source; (void)cancel; SpriteDetectJob *job=task_data;
    GdkPixbuf *image=job->image; int w=gdk_pixbuf_get_width(image),h=gdk_pixbuf_get_height(image);
    if (!image_has_transparency(image)) {
        job->success=sprite_find_grid_lines(image,TRUE,&job->fw) && sprite_find_grid_lines(image,FALSE,&job->fh);
        job->opaque_grid=TRUE;
    } else {
        gboolean *xs=g_new0(gboolean,w), *ys=g_new0(gboolean,h);
        int *xd=g_new0(int,w), *yd=g_new0(int,h);
        const guchar *pixels=gdk_pixbuf_read_pixels(image);
        int stride=gdk_pixbuf_get_rowstride(image), channels=gdk_pixbuf_get_n_channels(image);
        for (int y=0;y<h;y++) {
            const guchar *row=pixels+(size_t)y*stride;
            for (int x=0;x<w;x++) if (row[(size_t)x*channels+channels-1]>=128) {
                xs[x]=TRUE; ys[y]=TRUE; xd[x]++; yd[y]++;
            }
        }
        job->success=sprite_grid_axis(xd,w,&job->fw) && sprite_grid_axis(yd,h,&job->fh);
        if (!job->success) {
            job->success=sprite_find_bands(xs,w,&job->x,&job->fw,&job->gx,&job->nx) &&
                sprite_find_bands(ys,h,&job->y,&job->fh,&job->gy,&job->ny) && (job->nx>1 || job->ny>1);
        }
        g_free(xs); g_free(ys); g_free(xd); g_free(yd);
    }
    g_task_return_boolean(task,TRUE);
}
static void sprite_detect_done(GObject *source,GAsyncResult *result,gpointer user_data) {
    (void)source; (void)user_data; GTask *task=G_TASK(result);
    SpriteDetectJob *job=g_task_get_task_data(task);
    GtkWidget *owner=g_weak_ref_get(&job->owner);
    if (!owner) return;
    SpriteEditor *s=g_object_get_data(G_OBJECT(owner),"sprite-editor");
    if (!s || s->generation!=job->generation) { g_object_unref(owner); return; }
    if (!job->success) {
        gtk_label_set_text(GTK_LABEL(s->message),"No regular grid detected.");
        g_object_unref(owner); return;
    }
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->offset_x),job->x); gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->offset_y),job->y);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->width),job->fw); gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->height),job->fh);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->gap_x),job->gx); gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->gap_y),job->gy);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->row),1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->col_first),1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(s->col_last),0);
    int cols,rows; sprite_geometry(s,&cols,&rows);
    gchar *msg=g_strdup_printf(job->opaque_grid ? "Detected approximately %d horizontal x %d vertical frames." :
                               "Detected %d horizontal x %d vertical frames.",cols,rows);
    gtk_label_set_text(GTK_LABEL(s->message),msg); g_free(msg);
    g_object_unref(owner);
}
static void sprite_detect(GtkWidget *widget,gpointer data) {
    (void)widget; SpriteEditor *s=data;
    sprite_image_changed(GTK_FILE_CHOOSER(s->chooser),s);
    if (!s->image) { gtk_label_set_text(GTK_LABEL(s->message),"Choose a sprite sheet first."); return; }
    SpriteDetectJob *job=g_new0(SpriteDetectJob,1);
    g_weak_ref_init(&job->owner,G_OBJECT(s->owner)); job->image=g_object_ref(s->image); job->generation=++s->generation;
    GTask *task=g_task_new(NULL,NULL,sprite_detect_done,NULL);
    g_task_set_task_data(task,job,sprite_detect_job_free);
    gtk_label_set_text(GTK_LABEL(s->message),"Detecting frames...");
    g_task_run_in_thread(task,sprite_detect_worker); g_object_unref(task);
}
static void sprite_file_selected(GtkFileChooserButton *chooser,gpointer data) {
    SpriteEditor *s=data;
    sprite_image_changed(GTK_FILE_CHOOSER(chooser),s); sprite_detect(NULL,s);
}

static gboolean sprite_tick(gpointer data) {
    SpriteEditor *s=data;
    if (!s->playing) { s->timer=0; return G_SOURCE_REMOVE; }
    int cols,rows; sprite_geometry(s,&cols,&rows); int total=cols*rows;
    int first,last; gboolean valid=sprite_range(s,total,&first,&last);
    double fps=gtk_spin_button_get_value(GTK_SPIN_BUTTON(s->fps));
    gint64 now=g_get_monotonic_time();
    if (valid && fps>0 && now-s->last_tick >= (gint64)(1000000.0/fps)) {
        gint64 interval=(gint64)(1000000.0/fps);
        gint64 steps=(now-s->last_tick)/interval;
        s->last_tick+=steps*interval;
        if (s->frame<first || s->frame>last) s->frame=first;
        gint64 next=(gint64)s->frame-first+steps;
        int count=last-first+1;
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(s->loop))) s->frame=first+(int)(next%count);
        else if (next>=count-1) { s->frame=last; s->playing=FALSE; gtk_button_set_label(GTK_BUTTON(s->play_button),"Play"); }
        else s->frame=first+(int)next;
        gtk_widget_queue_draw(s->preview);
    }
    if (!s->playing) { s->timer=0; return G_SOURCE_REMOVE; }
    return G_SOURCE_CONTINUE;
}
static void sprite_play(GtkButton *button,gpointer data) {
    SpriteEditor *s=data; s->playing=!s->playing; s->last_tick=g_get_monotonic_time();
    if (s->playing) { int cols,rows,first,last; sprite_geometry(s,&cols,&rows); if (sprite_range(s,cols*rows,&first,&last) && (s->frame<first || s->frame>=last)) s->frame=first; }
    if (s->playing && !s->timer) s->timer=g_timeout_add(16,sprite_tick,s);
    if (!s->playing && s->timer) { g_source_remove(s->timer); s->timer=0; }
    gtk_button_set_label(button,s->playing ? "Pause" : "Play"); gtk_widget_queue_draw(s->preview);
}
static void sprite_free(gpointer data) {
    SpriteEditor *s=data; if (s->timer) g_source_remove(s->timer);
    if (s->surface) cairo_surface_destroy(s->surface);
    g_clear_object(&s->image); g_free(s->path); g_free(s);
}
static void sprite_editor_ui(GtkWidget *box,GtkWidget *grid,GtkWidget *scroll) {
    SpriteEditor *s=g_new0(SpriteEditor,1);
    s->owner=scroll;
    s->chooser=gtk_grid_get_child_at(GTK_GRID(grid),1,0);
    s->width=gtk_grid_get_child_at(GTK_GRID(grid),1,1); s->height=gtk_grid_get_child_at(GTK_GRID(grid),1,2);
    s->fps=gtk_grid_get_child_at(GTK_GRID(grid),1,3); s->loop=gtk_grid_get_child_at(GTK_GRID(grid),1,4);
    s->offset_x=gtk_grid_get_child_at(GTK_GRID(grid),1,5); s->offset_y=gtk_grid_get_child_at(GTK_GRID(grid),1,6);
    s->gap_x=gtk_grid_get_child_at(GTK_GRID(grid),1,7); s->gap_y=gtk_grid_get_child_at(GTK_GRID(grid),1,8);
    s->row=gtk_grid_get_child_at(GTK_GRID(grid),1,9); s->col_first=gtk_grid_get_child_at(GTK_GRID(grid),1,10); s->col_last=gtk_grid_get_child_at(GTK_GRID(grid),1,11);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,14);gtk_widget_set_vexpand(body,TRUE);gtk_box_pack_start(GTK_BOX(box),body,TRUE,TRUE,0);
    GtkWidget *canvas=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);gtk_widget_set_hexpand(canvas,TRUE);gtk_widget_set_vexpand(canvas,TRUE);gtk_box_pack_start(GTK_BOX(body),canvas,TRUE,TRUE,0);
    GtkWidget *bar=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,6);gtk_box_pack_start(GTK_BOX(canvas),bar,FALSE,FALSE,0);
    const char *zoom_actions[]={"−","+","Fit","100%"};for(guint i=0;i<G_N_ELEMENTS(zoom_actions);i++){GtkWidget *button=gtk_button_new_with_label(zoom_actions[i]);g_object_set_data(G_OBJECT(button),"zoom-action",(gpointer)zoom_actions[i]);g_signal_connect(button,"clicked",G_CALLBACK(sprite_zoom_clicked),s);gtk_box_pack_start(GTK_BOX(bar),button,FALSE,FALSE,0);}s->zoom_label=gtk_label_new("Fit");gtk_box_pack_end(GTK_BOX(bar),s->zoom_label,FALSE,FALSE,4);
    s->sheet=gtk_drawing_area_new();gtk_widget_set_size_request(s->sheet,220,280);gtk_widget_set_hexpand(s->sheet,TRUE);gtk_widget_set_vexpand(s->sheet,TRUE);gtk_box_pack_start(GTK_BOX(canvas),s->sheet,TRUE,TRUE,0);gtk_widget_add_events(s->sheet,GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK|GDK_POINTER_MOTION_MASK|GDK_SCROLL_MASK|GDK_SMOOTH_SCROLL_MASK);g_signal_connect(s->sheet,"button-press-event",G_CALLBACK(sprite_canvas_button),s);g_signal_connect(s->sheet,"button-release-event",G_CALLBACK(sprite_canvas_button),s);g_signal_connect(s->sheet,"motion-notify-event",G_CALLBACK(sprite_canvas_motion),s);g_signal_connect(s->sheet,"scroll-event",G_CALLBACK(sprite_canvas_scroll),s);
    GtkWidget *bottom=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);gtk_box_pack_start(GTK_BOX(canvas),bottom,FALSE,FALSE,0);GtkWidget *detect=gtk_button_new_with_label("Detect Frames");gtk_box_pack_start(GTK_BOX(bottom),detect,FALSE,FALSE,0);g_signal_connect(detect,"clicked",G_CALLBACK(sprite_detect),s);s->message=gtk_label_new("No image selected.");gtk_widget_set_hexpand(s->message,TRUE);gtk_widget_set_halign(s->message,GTK_ALIGN_START);gtk_label_set_ellipsize(GTK_LABEL(s->message),PANGO_ELLIPSIZE_END);gtk_box_pack_start(GTK_BOX(bottom),s->message,TRUE,TRUE,0);
    GtkWidget *side_scroll=editor_scroll_new();g_object_set_data(G_OBJECT(scroll),"wheel-target",side_scroll);gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(side_scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);gtk_scrolled_window_set_overlay_scrolling(GTK_SCROLLED_WINDOW(side_scroll),TRUE);gtk_widget_set_size_request(side_scroll,288,-1);gtk_box_pack_start(GTK_BOX(body),side_scroll,FALSE,TRUE,0);GtkWidget *side=gtk_box_new(GTK_ORIENTATION_VERTICAL,10);gtk_widget_set_margin_end(side,8);gtk_container_add(GTK_CONTAINER(side_scroll),side);
    GtkWidget *preview_title=gtk_label_new("ANIMATION");gtk_style_context_add_class(gtk_widget_get_style_context(preview_title),"heading");gtk_box_pack_start(GTK_BOX(side),preview_title,FALSE,FALSE,0);s->preview=gtk_drawing_area_new();gtk_widget_set_size_request(s->preview,220,160);gtk_box_pack_start(GTK_BOX(side),s->preview,FALSE,FALSE,0);s->play_button=gtk_button_new_with_label("Play");gtk_box_pack_start(GTK_BOX(side),s->play_button,FALSE,FALSE,0);
    g_object_ref(grid);gtk_container_remove(GTK_CONTAINER(gtk_widget_get_parent(grid)),grid);gtk_grid_set_row_spacing(GTK_GRID(grid),7);gtk_grid_set_column_spacing(GTK_GRID(grid),10);gtk_box_pack_start(GTK_BOX(side),grid,FALSE,FALSE,0);g_object_unref(grid);
    for(int row=0;row<12;row++){GtkWidget *label=gtk_grid_get_child_at(GTK_GRID(grid),0,row),*control=gtk_grid_get_child_at(GTK_GRID(grid),1,row);if(label){gtk_label_set_line_wrap(GTK_LABEL(label),TRUE);gtk_label_set_max_width_chars(GTK_LABEL(label),16);}if(control){gtk_widget_set_hexpand(control,FALSE);gtk_widget_set_halign(control,GTK_ALIGN_END);if(GTK_IS_SPIN_BUTTON(control)){gtk_entry_set_width_chars(GTK_ENTRY(control),5);gtk_entry_set_max_width_chars(GTK_ENTRY(control),6);}else if(GTK_IS_FILE_CHOOSER_BUTTON(control))gtk_file_chooser_button_set_width_chars(GTK_FILE_CHOOSER_BUTTON(control),12);}}
    s->transparency_message=gtk_label_new("");gtk_label_set_line_wrap(GTK_LABEL(s->transparency_message),TRUE);gtk_label_set_max_width_chars(GTK_LABEL(s->transparency_message),30);gtk_style_context_add_class(gtk_widget_get_style_context(s->transparency_message),"secondary");gtk_box_pack_start(GTK_BOX(side),s->transparency_message,FALSE,FALSE,0);
    g_signal_connect(s->sheet,"draw",G_CALLBACK(sprite_draw),s); g_signal_connect(s->preview,"draw",G_CALLBACK(sprite_draw),s);
    g_signal_connect(s->chooser,"selection-changed",G_CALLBACK(sprite_image_changed),s);
    g_signal_connect(s->chooser,"file-set",G_CALLBACK(sprite_file_selected),s);
    GtkWidget *controls[]={s->width,s->height,s->fps,s->loop,s->offset_x,s->offset_y,s->gap_x,s->gap_y,s->row,s->col_first,s->col_last};
    for (size_t i=0;i<G_N_ELEMENTS(controls);i++) g_signal_connect(controls[i],GTK_IS_TOGGLE_BUTTON(controls[i]) ? "toggled" : "value-changed",G_CALLBACK(sprite_control_changed),s);
    g_signal_connect(s->play_button,"clicked",G_CALLBACK(sprite_play),s);
    s->last_tick=g_get_monotonic_time();
    g_object_set_data_full(G_OBJECT(scroll),"sprite-editor",s,sprite_free);
}

typedef struct {
    GtkWidget *chooser,*transparency,*preview,*message,*display;
    cairo_surface_t *surface;
    int width,height;
    gchar *path;
} BackgroundPreview;
static gboolean background_draw(GtkWidget *widget,cairo_t *cr,gpointer data) {
    BackgroundPreview *p=data;
    int w=gtk_widget_get_allocated_width(widget),h=gtk_widget_get_allocated_height(widget);
    for (int y=0;y<h;y+=12) for (int x=0;x<w;x+=12) {
        double shade=((x/12+y/12)%2) ? 0.55 : 0.72;
        cairo_set_source_rgb(cr,shade,shade,shade); cairo_rectangle(cr,x,y,12,12); cairo_fill(cr);
    }
    if (!p->surface) return FALSE;
    double scale=MIN((double)w/p->width,(double)h/p->height);
    double x=(w-p->width*scale)/2,y=(h-p->height*scale)/2;
    cairo_save(cr); cairo_translate(cr,x,y); cairo_scale(cr,scale,scale);
    cairo_set_source_surface(cr,p->surface,0,0);
    cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BILINEAR);
    cairo_paint_with_alpha(cr,1.0-gtk_spin_button_get_value(GTK_SPIN_BUTTON(p->transparency))/100.0);
    cairo_restore(cr); return FALSE;
}
static void background_update(GtkWidget *widget,gpointer data) {
    BackgroundPreview *p=data;
    if (widget==p->chooser) {
        gchar *path=gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(p->chooser));
        if (g_strcmp0(path,p->path)!=0) {
            g_free(p->path); p->path=path;
            if (p->surface) { cairo_surface_destroy(p->surface); p->surface=NULL; }
            p->width=0; p->height=0;
            if (path) {
                int w=0,h=0;
                if (gdk_pixbuf_get_file_info(path,&w,&h) && w>0 && h>0 && w<=8192 && h<=8192) {
                    GdkPixbuf *image=gdk_pixbuf_new_from_file(path,NULL);
                    if (image) { p->width=w; p->height=h; p->surface=gdk_cairo_surface_create_from_pixbuf(image,1,NULL); g_object_unref(image); }
                }
            }
            const char *active=gtk_combo_box_get_active_id(GTK_COMBO_BOX(p->display));
            gchar *keep=g_strdup(active ? active : "Original size");
            gchar *label=p->surface ? g_strdup_printf("Original size (%d × %d pixels)",p->width,p->height) : g_strdup("Original size");
            gtk_combo_box_text_remove(GTK_COMBO_BOX_TEXT(p->display),0);
            gtk_combo_box_text_insert(GTK_COMBO_BOX_TEXT(p->display),0,"Original size",label);
            gtk_combo_box_set_active_id(GTK_COMBO_BOX(p->display),keep);
            g_free(label); g_free(keep);
        } else g_free(path);
    }
    gtk_label_set_text(GTK_LABEL(p->message),p->surface ? "" : "");
    gtk_widget_queue_draw(p->preview);
}
static void background_free(gpointer data) {
    BackgroundPreview *p=data; if(p->surface) cairo_surface_destroy(p->surface); g_free(p->path); g_free(p);
}
static void background_preview_ui(GtkWidget *box,GtkWidget *grid,GtkWidget *scroll) {
    BackgroundPreview *p=g_new0(BackgroundPreview,1);
    p->chooser=gtk_grid_get_child_at(GTK_GRID(grid),1,0);
    p->transparency=gtk_grid_get_child_at(GTK_GRID(grid),1,2);
    p->display=gtk_grid_get_child_at(GTK_GRID(grid),1,1);
    p->preview=gtk_drawing_area_new(); gtk_widget_set_size_request(p->preview,200,220);
    gtk_widget_set_hexpand(p->preview,TRUE);
    p->message=gtk_label_new(""); gtk_widget_set_halign(p->message,GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(p->message),"secondary");
    gtk_box_pack_start(GTK_BOX(box),p->preview,FALSE,FALSE,4);
    gtk_box_pack_start(GTK_BOX(box),p->message,FALSE,FALSE,0);
    /* Keep the image visible above its settings in the center workspace. */
    gtk_box_reorder_child(GTK_BOX(box),p->preview,1);
    gtk_box_reorder_child(GTK_BOX(box),p->message,2);
    g_signal_connect(p->preview,"draw",G_CALLBACK(background_draw),p);
    g_signal_connect(p->chooser,"selection-changed",G_CALLBACK(background_update),p);
    g_signal_connect(p->transparency,"value-changed",G_CALLBACK(background_update),p);
    g_object_set_data_full(G_OBJECT(scroll),"background-preview",p,background_free);
}

typedef struct {
    cairo_surface_t *surface;
    gchar *display;
    double opacity;
    int width,height;
    gboolean loading;
} LevelImage;
typedef struct {
    GtkWidget *area,*layers,*width,*height;
    gchar *project;
    GHashTable *images;
} LevelPreview;
typedef struct { GWeakRef area; gchar *name,*path; } LevelLoad;
static void level_image_free(gpointer data) {
    LevelImage *image=data; if (image->surface) cairo_surface_destroy(image->surface);
    g_free(image->display); g_free(image);
}
static void level_preview_free(gpointer data) {
    LevelPreview *preview=data; g_hash_table_unref(preview->images); g_free(preview->project); g_free(preview);
}
static void level_load_free(gpointer data) {
    LevelLoad *load=data; g_weak_ref_clear(&load->area); g_free(load->name); g_free(load->path); g_free(load);
}
static void level_load_worker(GTask *task,gpointer source,gpointer data,GCancellable *cancel) {
    (void)source; (void)cancel; LevelLoad *load=data; int w=0,h=0; GdkPixbuf *image=NULL;
    if (gdk_pixbuf_get_file_info(load->path,&w,&h) && w>0 && h>0 && w<=8192 && h<=8192)
        image=gdk_pixbuf_new_from_file(load->path,NULL);
    g_task_return_pointer(task,image,image ? g_object_unref : NULL);
}
static void level_load_done(GObject *source,GAsyncResult *result,gpointer data) {
    (void)source; (void)data; GTask *task=G_TASK(result); LevelLoad *load=g_task_get_task_data(task);
    GtkWidget *area=g_weak_ref_get(&load->area); GdkPixbuf *pixbuf=g_task_propagate_pointer(task,NULL);
    if (area) {
        LevelPreview *preview=g_object_get_data(G_OBJECT(area),"level-preview");
        LevelImage *image=preview ? g_hash_table_lookup(preview->images,load->name) : NULL;
        if (image) {
            image->loading=FALSE;
            if (pixbuf) {
                image->width=gdk_pixbuf_get_width(pixbuf); image->height=gdk_pixbuf_get_height(pixbuf);
                image->surface=gdk_cairo_surface_create_from_pixbuf(pixbuf,1,NULL);
                if (cairo_surface_status(image->surface)!=CAIRO_STATUS_SUCCESS) { cairo_surface_destroy(image->surface); image->surface=NULL; }
            }
            gtk_widget_queue_draw(area);
        }
        g_object_unref(area);
    }
    if (pixbuf) g_object_unref(pixbuf);
}
static LevelImage *level_preview_image(LevelPreview *preview,const char *name) {
    if (!name || !valid_name(name) || g_str_equal(name,"None")) return NULL;
    LevelImage *image=g_hash_table_lookup(preview->images,name);
    if (image) return image;
    image=g_new0(LevelImage,1); image->opacity=1.0;
    g_hash_table_insert(preview->images,g_strdup(name),image);
    gchar *filename=g_strconcat(name,".ini",NULL);
    gchar *path=g_build_filename(preview->project,"Resources","Backgrounds",filename,NULL);
    GKeyFile *file=g_key_file_new();
    if (g_key_file_load_from_file(file,path,G_KEY_FILE_NONE,NULL)) {
        gchar *source=g_key_file_get_string(file,"Settings","Image",NULL);
        image->display=g_key_file_get_string(file,"Settings","Display",NULL);
        image->opacity=1.0-CLAMP(g_key_file_get_double(file,"Settings","Transparency (%)",NULL),0.0,100.0)/100.0;
        if (source && *source) {
            LevelLoad *load=g_new0(LevelLoad,1); g_weak_ref_init(&load->area,G_OBJECT(preview->area));
            load->name=g_strdup(name); load->path=g_path_is_absolute(source) ? g_strdup(source) : g_build_filename(preview->project,source,NULL);
            GTask *task=g_task_new(NULL,NULL,level_load_done,NULL); g_task_set_task_data(task,load,level_load_free);
            image->loading=TRUE; g_task_run_in_thread(task,level_load_worker); g_object_unref(task);
        }
        g_free(source);
    }
    g_key_file_unref(file); g_free(path); g_free(filename); return image;
}
static gboolean level_preview_draw(GtkWidget *widget,cairo_t *cr,gpointer data) {
    LevelPreview *preview=data; int w=gtk_widget_get_allocated_width(widget),h=gtk_widget_get_allocated_height(widget);
    cairo_set_source_rgb(cr,0.16,0.18,0.21); cairo_paint(cr);
    int lw=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(preview->width));
    int lh=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(preview->height));
    if (w<=20 || h<=20 || lw<=0 || lh<=0) return FALSE;
    double scale=MIN((double)(w-20)/lw,(double)(h-20)/lh), x=(w-lw*scale)/2, y=(h-lh*scale)/2;
    cairo_save(cr); cairo_rectangle(cr,x,y,lw*scale,lh*scale); cairo_clip(cr);
    cairo_set_source_rgb(cr,0.30,0.32,0.35); cairo_paint(cr);
    cairo_translate(cr,x,y); cairo_scale(cr,scale,scale);
    gboolean selected=FALSE, rendered=FALSE, loading=FALSE;
    GList *rows=gtk_container_get_children(GTK_CONTAINER(preview->layers));
    for (GList *node=rows;node;node=node->next) {
        GtkWidget *pick=g_object_get_data(G_OBJECT(node->data),"background-pick");
        gchar *name=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(pick));
        if (name && !g_str_equal(name,"None")) selected=TRUE;
        LevelImage *image=level_preview_image(preview,name); g_free(name);
        if (image && image->loading) loading=TRUE;
        if (!image || !image->surface) continue;
        rendered=TRUE; cairo_save(cr);
        if (g_strcmp0(image->display,"Stretch")==0) cairo_scale(cr,(double)lw/image->width,(double)lh/image->height);
        cairo_set_source_surface(cr,image->surface,0,0);
        if (g_strcmp0(image->display,"Tile")==0) cairo_pattern_set_extend(cairo_get_source(cr),CAIRO_EXTEND_REPEAT);
        cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_BILINEAR);
        cairo_paint_with_alpha(cr,image->opacity); cairo_restore(cr);
    }
    g_list_free(rows); cairo_restore(cr);
    cairo_set_source_rgb(cr,0.72,0.76,0.82); cairo_set_line_width(cr,1);
    cairo_rectangle(cr,x+0.5,y+0.5,lw*scale-1,lh*scale-1); cairo_stroke(cr);
    if (!rendered) {
        const char *message=loading ? "Loading backgrounds..." : selected ? "Background image unavailable." : "Add a background to preview your level.";
        cairo_set_source_rgb(cr,0.92,0.93,0.95); cairo_set_font_size(cr,13);
        cairo_text_extents_t ext; cairo_text_extents(cr,message,&ext);
        cairo_move_to(cr,MAX(12,(w-ext.width)/2),h/2); cairo_show_text(cr,message);
    }
    return FALSE;
}
static void level_preview_changed(GtkWidget *widget,gpointer data) { (void)widget; gtk_widget_queue_draw(GTK_WIDGET(data)); }
static void level_preview_ui(App *a,GtkWidget *box,GtkWidget *grid) {
    LevelPreview *preview=g_new0(LevelPreview,1);
    preview->project=g_strdup(a->project); preview->layers=a->background_layers;
    preview->width=gtk_grid_get_child_at(GTK_GRID(grid),1,0); preview->height=gtk_grid_get_child_at(GTK_GRID(grid),1,1);
    preview->images=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,level_image_free);
    preview->area=gtk_drawing_area_new(); a->level_preview=preview->area;
    gtk_widget_set_size_request(preview->area,200,220); gtk_widget_set_hexpand(preview->area,TRUE);
    GtkWidget *label=gtk_label_new("Level preview"); gtk_widget_set_halign(label,GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(label),"heading");
    gtk_box_pack_start(GTK_BOX(box),label,FALSE,FALSE,2);
    gtk_box_pack_start(GTK_BOX(box),preview->area,FALSE,FALSE,2);
    gtk_box_reorder_child(GTK_BOX(box),label,1); gtk_box_reorder_child(GTK_BOX(box),preview->area,2);
    g_object_set_data_full(G_OBJECT(preview->area),"level-preview",preview,level_preview_free);
    g_signal_connect(preview->area,"draw",G_CALLBACK(level_preview_draw),preview);
    g_signal_connect(preview->width,"value-changed",G_CALLBACK(level_preview_changed),preview->area);
    g_signal_connect(preview->height,"value-changed",G_CALLBACK(level_preview_changed),preview->area);
}

#include "entity_mask_editor.h"

static void new_resource(GtkWidget *item, gpointer data) {
    App *a=data;
    if(a->runner) { status(a,"Stop the game before editing resources or switching projects."); return; }
    const char *type=g_object_get_data(G_OBJECT(item),"resource-type");
    gboolean workbench=g_str_equal(type,"Sprite")||g_str_equal(type,"Entity");
    gchar *title=g_strdup_printf("Create New %s",type);
    a->level_preview=NULL;
    if (a->settings) { gtk_widget_destroy(a->settings); a->settings=NULL; }
    g_clear_pointer(&a->edit_path,g_free);
    GtkWidget *scroll=editor_scroll_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_set_overlay_scrolling(GTK_SCROLLED_WINDOW(scroll),TRUE);
    gtk_widget_set_hexpand(scroll,TRUE); gtk_widget_set_vexpand(scroll,TRUE);
    gtk_style_context_add_class(gtk_widget_get_style_context(scroll),"settings-view");
    a->settings=scroll;
    gtk_stack_add_named(GTK_STACK(a->workspace_stack),scroll,"settings");
    GtkWidget *outer=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);
    gtk_container_add(GTK_CONTAINER(scroll),outer);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL,10);
    gtk_widget_set_halign(box,GTK_ALIGN_FILL);
    gtk_widget_set_margin_start(box,32); gtk_widget_set_margin_end(box,32);
    gtk_widget_set_margin_top(box,24); gtk_widget_set_margin_bottom(box,24);
    gtk_box_pack_start(GTK_BOX(outer),box,workbench,workbench,0);
    if(workbench){gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_NEVER,GTK_POLICY_NEVER);gtk_widget_set_margin_start(box,16);gtk_widget_set_margin_end(box,16);gtk_widget_set_margin_top(box,16);gtk_widget_set_margin_bottom(box,12);}
    GtkWidget *heading=gtk_label_new(title); gtk_widget_set_halign(heading,GTK_ALIGN_START);
    gtk_style_context_add_class(gtk_widget_get_style_context(heading),"title");
    if(!workbench)gtk_box_pack_start(GTK_BOX(box),heading,FALSE,FALSE,0);
    GtkWidget *prompt=gtk_label_new("Name"); gtk_widget_set_halign(prompt,GTK_ALIGN_START);
    GtkWidget *entry=gtk_entry_new(); gtk_entry_set_max_length(GTK_ENTRY(entry),64);
    a->resource_entry=entry; a->resource_type=type;
    gchar *placeholder=g_strdup_printf("Name your %s",type); gtk_entry_set_placeholder_text(GTK_ENTRY(entry),placeholder);
    if(workbench){GtkWidget *header=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,10);gtk_widget_set_hexpand(heading,TRUE);gtk_box_pack_start(GTK_BOX(header),heading,TRUE,TRUE,0);gtk_box_pack_start(GTK_BOX(header),prompt,FALSE,FALSE,0);gtk_entry_set_width_chars(GTK_ENTRY(entry),20);gtk_entry_set_max_width_chars(GTK_ENTRY(entry),26);gtk_box_pack_start(GTK_BOX(header),entry,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(box),header,FALSE,FALSE,0);}else{gtk_box_pack_start(GTK_BOX(box),prompt,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(box),entry,FALSE,FALSE,0);}
    GtkWidget *grid=gtk_grid_new(); gtk_grid_set_row_spacing(GTK_GRID(grid),10); gtk_grid_set_column_spacing(GTK_GRID(grid),20);
    gtk_box_pack_start(GTK_BOX(box),grid,FALSE,FALSE,4);
    a->resource_grid=grid; a->background_layers=NULL;
    if (g_str_equal(type,"Level")) {
        setting_row(GTK_GRID(grid),0,"Width (pixels)",number(1,32768,1,1280));
        setting_row(GTK_GRID(grid),1,"Height (pixels)",number(1,32768,1,720));
        setting_row(GTK_GRID(grid),2,"Player",resource_choice(a,"Entities"));
        GtkWidget *parallax=gtk_check_button_new_with_label("Enable parallax");
        GtkWidget *parallax_x=number(-10000,10000,1,0), *parallax_y=number(-10000,10000,1,0);
        gtk_spin_button_set_digits(GTK_SPIN_BUTTON(parallax_x),2);
        gtk_spin_button_set_digits(GTK_SPIN_BUTTON(parallax_y),2);
        setting_row(GTK_GRID(grid),3,"Parallax",parallax);
        setting_row(GTK_GRID(grid),4,"Horizontal speed (pixels/sec)",parallax_x);
        setting_row(GTK_GRID(grid),5,"Vertical speed (pixels/sec)",parallax_y);
        GtkWidget *dependent[]={parallax_x,parallax_y,
            gtk_grid_get_child_at(GTK_GRID(grid),0,4),gtk_grid_get_child_at(GTK_GRID(grid),0,5)};
        for (size_t i=0;i<G_N_ELEMENTS(dependent);i++) {
            gtk_widget_set_no_show_all(dependent[i],TRUE);
            gtk_widget_hide(dependent[i]);
            g_signal_connect(parallax,"toggled",G_CALLBACK(parallax_toggled),dependent[i]);
        }
        setting_row(GTK_GRID(grid),7,"Level creation code",event_code_button(a,"Create","OnSpawn"));
    } else if (g_str_equal(type,"Entity")) {
        setting_row(GTK_GRID(grid),0,"Sprite",resource_choice(a,"Sprites"));
        setting_row(GTK_GRID(grid),1,"Collision",choice("None","Solid","Trigger"));
        setting_row(GTK_GRID(grid),2,"Physics",choice("None","Static","Dynamic"));
        setting_row(GTK_GRID(grid),3,"On Spawn",event_code_button(a,"Create","OnSpawn"));
        setting_row(GTK_GRID(grid),4,"Game Loop",event_code_button(a,"Step","GameLoop"));
        setting_row(GTK_GRID(grid),5,"Timer",event_code_button(a,"Timer","Timer"));
        setting_row(GTK_GRID(grid),6,"Collision mask",choice("Alpha","Rectangle","Ellipse"));
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(gtk_grid_get_child_at(GTK_GRID(grid),1,6)),"Polygon");
        setting_row(GTK_GRID(grid),7,"Path facing",choice("Keep","Rotate","Walking rows"));
        setting_row(GTK_GRID(grid),8,"Down row",number(1,4096,1,1));
        setting_row(GTK_GRID(grid),9,"Left row",number(1,4096,1,2));
        setting_row(GTK_GRID(grid),10,"Right row",number(1,4096,1,3));
        setting_row(GTK_GRID(grid),11,"Up row",number(1,4096,1,4));
        setting_row(GTK_GRID(grid),12,"Facing offset (degrees)",number(-360,360,1,0));
        setting_row(GTK_GRID(grid),13,"Mouse draggable",gtk_check_button_new());
        const char *mask_keys[]={"Mask left","Mask top","Mask right","Mask bottom"};for(int i=0;i<4;i++)setting_row(GTK_GRID(grid),14+i,mask_keys[i],number(0,8192,1,0));
        setting_row(GTK_GRID(grid),18,"Bounciness",number(0,1,.05,0));
    } else if (g_str_equal(type,"Sprite")) {
        GtkWidget *sprite_picker=file_picker("Choose a sprite image");
        GtkFileFilter *sprite_filter=gtk_file_filter_new(); gtk_file_filter_set_name(sprite_filter,"Sprite images (PNG, WebP, GIF)");
        gtk_file_filter_add_mime_type(sprite_filter,"image/png"); gtk_file_filter_add_mime_type(sprite_filter,"image/webp"); gtk_file_filter_add_mime_type(sprite_filter,"image/gif");
        gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(sprite_picker),sprite_filter);
        setting_row(GTK_GRID(grid),0,"Image or sprite sheet",sprite_picker);
        setting_row(GTK_GRID(grid),1,"Frame width (pixels)",number(1,16384,1,32));
        setting_row(GTK_GRID(grid),2,"Frame height (pixels)",number(1,16384,1,32));
        setting_row(GTK_GRID(grid),3,"Speed (frames / sec)",number(0,240,1,8));
        GtkWidget *loop=gtk_check_button_new_with_label("Repeat animation");
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(loop),TRUE);
        setting_row(GTK_GRID(grid),4,"Loop",loop);
        setting_row(GTK_GRID(grid),5,"Start X (pixels)",number(0,16384,1,0));
        setting_row(GTK_GRID(grid),6,"Start Y (pixels)",number(0,16384,1,0));
        setting_row(GTK_GRID(grid),7,"Horizontal gap (pixels)",number(0,16384,1,0));
        setting_row(GTK_GRID(grid),8,"Vertical gap (pixels)",number(0,16384,1,0));
        setting_row(GTK_GRID(grid),9,"Row (starts at 1)",number(1,16384,1,1));
        setting_row(GTK_GRID(grid),10,"First column",number(1,16384,1,1));
        setting_row(GTK_GRID(grid),11,"Last column (0 for last)",number(0,16384,1,0));
    } else if (g_str_equal(type,"Sound")) {
        setting_row(GTK_GRID(grid),0,"Audio file",file_picker("Choose an audio file"));
        setting_row(GTK_GRID(grid),1,"Volume (%)",number(0,100,1,100));
        setting_row(GTK_GRID(grid),2,"Loop",gtk_check_button_new_with_label("Repeat sound"));
    } else if (g_str_equal(type,"Script")) {
        setting_row(GTK_GRID(grid),0,"Language",choice("C#",NULL,NULL));
    } else if (g_str_equal(type,"Background")) {
        setting_row(GTK_GRID(grid),0,"Image",file_picker("Choose a background image"));
        GtkWidget *display=gtk_combo_box_text_new();
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(display),"Original size","Original size");
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(display),"Stretch","Stretch");
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(display),"Tile","Tile");
        gtk_combo_box_set_active(GTK_COMBO_BOX(display),0);
        setting_row(GTK_GRID(grid),1,"Display",display);
        setting_row(GTK_GRID(grid),2,"Transparency (%)",number(0,100,1,100));
    } else if (g_str_equal(type,"Font")) {
        setting_row(GTK_GRID(grid),0,"Font",gtk_font_button_new_with_font("Sans 16"));
    } else if (g_str_equal(type,"Particle Effect")) {
        setting_row(GTK_GRID(grid),0,"Preset",choice("Blank","Blood splatter","Sparks"));
        setting_row(GTK_GRID(grid),1,"Amount",number(1,10000,1,20));
        setting_row(GTK_GRID(grid),2,"Lifetime (seconds)",number(0.1,60,0.1,1));
        setting_row(GTK_GRID(grid),3,"Physics",choice("Visual only","Gravity","Collisions"));
    }
    if (g_str_equal(type,"Sprite")) sprite_editor_ui(box,grid,scroll);
    if (g_str_equal(type,"Background")) background_preview_ui(box,grid,scroll);
    if(g_str_equal(type,"Entity"))entity_editor_ui(a,box,grid,scroll);
    if (g_str_equal(type,"Level")) {
        GtkWidget *label=gtk_label_new("Background layers"); gtk_widget_set_halign(label,GTK_ALIGN_START);
        gtk_style_context_add_class(gtk_widget_get_style_context(label),"heading");
        gtk_box_pack_start(GTK_BOX(box),label,FALSE,FALSE,4);
        a->background_layers=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);
        gtk_box_pack_start(GTK_BOX(box),a->background_layers,FALSE,FALSE,0);
        GtkWidget *add=gtk_button_new_with_label("Add Background"); gtk_widget_set_halign(add,GTK_ALIGN_START);
        g_signal_connect(add,"clicked",G_CALLBACK(add_background_clicked),a);
        gtk_box_pack_start(GTK_BOX(box),add,FALSE,FALSE,0);
        level_preview_ui(a,box,grid);
    }
    GtkWidget *actions=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);
    gtk_widget_set_halign(actions,GTK_ALIGN_END);
    GtkWidget *cancel=gtk_button_new_with_label("Cancel");
    g_signal_connect(cancel,"clicked",G_CALLBACK(close_resource),a);
    gchar *create_label=g_strdup_printf("Add %s",type);
    GtkWidget *create=gtk_button_new_with_label(create_label); g_free(create_label);
    g_object_set_data(G_OBJECT(scroll),"save-button",create);
    g_object_set_data(G_OBJECT(scroll),"heading",heading);
    gtk_widget_set_sensitive(create,a->project!=NULL);
    g_signal_connect(create,"clicked",G_CALLBACK(create_resource),a);
    gtk_box_pack_start(GTK_BOX(actions),cancel,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(actions),create,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(box),actions,FALSE,FALSE,8);
    gtk_widget_show_all(scroll);
    gtk_widget_grab_focus(entry);
    gtk_stack_set_visible_child_name(GTK_STACK(a->workspace_stack),"settings");
    g_free(placeholder); g_free(title);
}
#include "path_editor.h"
static void select_project_item(GtkTreeSelection *selection, gpointer data) {
    App *a=data;
    if(a->runner) { status(a,"Stop the game before editing resources or switching projects."); return; } GtkTreeModel *model; GtkTreeIter item,parent;
    if (!a->project || !gtk_tree_selection_get_selected(selection,&model,&item) ||
        !gtk_tree_model_iter_parent(model,&parent,&item)) return;
    gchar *group=NULL,*name=NULL;
    gtk_tree_model_get(model,&parent,0,&group,-1); gtk_tree_model_get(model,&item,0,&name,-1);
    int group_index=-1;
    for (int i=0;i<9;i++) if (g_strcmp0(group,resource_groups[i])==0) { group_index=i; break; }
    if (group_index<0 || !name || !valid_name(name)) { g_free(group); g_free(name); return; }
    if(group_index==8) {path_editor_open(a,name);g_free(group);g_free(name);return;}
    gchar *filename=g_strconcat(name,".ini",NULL);
    gchar *path=g_build_filename(a->project,"Resources",resource_groups[group_index],filename,NULL);
    if (group_index==0) { g_free(a->level_path); a->level_path=g_strdup(path); }
    GKeyFile *file=g_key_file_new(); GError *error=NULL;
    if (!g_key_file_load_from_file(file,path,G_KEY_FILE_NONE,&error)) {
        error_dialog(a,error->message); g_clear_error(&error);
    } else {
        GtkWidget *source=gtk_button_new();
        g_object_ref_sink(source);
        g_object_set_data(G_OBJECT(source),"resource-type",(gpointer)resource_types[group_index]);
        new_resource(source,a);
        g_object_unref(source);
        a->edit_path=g_strdup(path);
        gtk_entry_set_text(GTK_ENTRY(a->resource_entry),name);
        GtkWidget *heading=g_object_get_data(G_OBJECT(a->settings),"heading");
        gchar *heading_text=g_strdup_printf("Edit %s",resource_types[group_index]);
        gtk_label_set_text(GTK_LABEL(heading),heading_text); g_free(heading_text);
        GtkWidget *save=g_object_get_data(G_OBJECT(a->settings),"save-button");
        gtk_button_set_label(GTK_BUTTON(save),"Save Changes");
        for (int row=0;row<19;row++) {
            GtkWidget *label=gtk_grid_get_child_at(GTK_GRID(a->resource_grid),0,row);
            GtkWidget *control=gtk_grid_get_child_at(GTK_GRID(a->resource_grid),1,row);
            if (!label || !control) continue;
            gchar *value=g_key_file_get_string(file,"Settings",gtk_label_get_text(GTK_LABEL(label)),NULL);
            if (!value) continue;
            if (GTK_IS_SPIN_BUTTON(control)) gtk_spin_button_set_value(GTK_SPIN_BUTTON(control),g_ascii_strtod(value,NULL));
            else if (GTK_IS_COMBO_BOX_TEXT(control) && !gtk_combo_box_set_active_id(GTK_COMBO_BOX(control),value)) {
                GtkTreeModel *options=gtk_combo_box_get_model(GTK_COMBO_BOX(control));
                GtkTreeIter option; int index=0;
                for (gboolean valid=gtk_tree_model_get_iter_first(options,&option);valid;valid=gtk_tree_model_iter_next(options,&option),index++) {
                    gchar *text=NULL; gtk_tree_model_get(options,&option,0,&text,-1);
                    gboolean match=g_strcmp0(text,value)==0; g_free(text);
                    if (match) { gtk_combo_box_set_active(GTK_COMBO_BOX(control),index); break; }
                }
            } else if (GTK_IS_FILE_CHOOSER(control)) {
                gchar *absolute=g_path_is_absolute(value) ? g_strdup(value) : g_build_filename(a->project,value,NULL);
                gtk_file_chooser_set_filename(GTK_FILE_CHOOSER(control),absolute); g_free(absolute);
            }
            else if (GTK_IS_TOGGLE_BUTTON(control)) gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(control),g_strcmp0(value,"true")==0);
            else if (GTK_IS_FONT_CHOOSER(control)) gtk_font_chooser_set_font(GTK_FONT_CHOOSER(control),value);
            g_free(value);
        }
        if(group_index==1){gchar *vertices=g_key_file_get_value(file,"Settings","Mask vertices",NULL);g_object_set_data_full(G_OBJECT(a->resource_grid),"mask-vertices",vertices,g_free);}
        SpriteEditor *sprite=g_object_get_data(G_OBJECT(a->settings),"sprite-editor");
        if (sprite) {
            if (!g_key_file_has_key(file,"Settings","Row (starts at 1)",NULL) &&
                g_key_file_has_key(file,"Settings","First frame",NULL)) {
                sprite->legacy_first=g_key_file_get_integer(file,"Settings","First frame",NULL);
                sprite->legacy_last=g_key_file_get_integer(file,"Settings","Last frame (0 for all)",NULL);
                sprite->legacy_pending=TRUE;
            }
            sprite_image_changed(GTK_FILE_CHOOSER(sprite->chooser),sprite);
            sprite_apply_legacy(sprite);
        }
        if (g_str_equal(resource_types[group_index],"Level") && a->background_layers) {
            if (g_key_file_has_key(file,"Backgrounds","Count",NULL)) {
                int count=g_key_file_get_integer(file,"Backgrounds","Count",NULL);
                for (int i=1;i<=count && i<=1000;i++) {
                    gchar *section=g_strdup_printf("Background %d",i);
                    gchar *background=g_key_file_get_string(file,section,"Name",NULL);
                    add_background_layer(a,background); g_free(background); g_free(section);
                }
            } else {
                gchar *legacy=g_key_file_get_string(file,"Settings","Background",NULL);
                if (legacy && !g_str_equal(legacy,"None")) add_background_layer(a,legacy);
                g_free(legacy);
            }
        }
        status(a,"Editing saved item. Change settings and choose Save Changes.");
    }
    g_key_file_unref(file); g_free(path); g_free(filename); g_free(group); g_free(name);
}
#include "project_context_menu.h"

static gboolean run_icon_draw(GtkWidget *widget,cairo_t *cr,gpointer data) {
    (void)data;gboolean enabled=gtk_widget_is_sensitive(widget);
    cairo_move_to(cr,4,3);cairo_line_to(cr,17,10);cairo_line_to(cr,4,17);cairo_close_path(cr);
    cairo_set_source_rgba(cr,0,0,0,enabled?.35:.12);cairo_fill(cr);
    cairo_move_to(cr,3,1.5);cairo_line_to(cr,16,8.5);cairo_line_to(cr,3,15.5);cairo_close_path(cr);
    cairo_pattern_t *gradient=cairo_pattern_create_linear(0,1,0,16);
    if(enabled){cairo_pattern_add_color_stop_rgb(gradient,0,.55,1,.69);cairo_pattern_add_color_stop_rgb(gradient,.45,.15,.86,.38);cairo_pattern_add_color_stop_rgb(gradient,1,.06,.57,.23);}else{cairo_pattern_add_color_stop_rgb(gradient,0,.45,.51,.47);cairo_pattern_add_color_stop_rgb(gradient,1,.29,.34,.31);}
    cairo_set_source(cr,gradient);cairo_fill_preserve(cr);cairo_pattern_destroy(gradient);cairo_set_line_width(cr,.8);cairo_set_source_rgba(cr,.65,1,.78,enabled?.8:.15);cairo_stroke(cr);
    cairo_move_to(cr,4,3);cairo_line_to(cr,12,7.2);cairo_set_source_rgba(cr,1,1,1,enabled?.45:.08);cairo_stroke(cr);return FALSE;
}
static gboolean workspace_pattern_draw(GtkWidget *widget,cairo_t *cr,gpointer data) {
    App *app=data;int w=gtk_widget_get_allocated_width(widget),h=gtk_widget_get_allocated_height(widget);
    if(app->dark_theme)cairo_set_source_rgb(cr,36/255.0,40/255.0,48/255.0);else cairo_set_source_rgb(cr,235/255.0,238/255.0,243/255.0);
    cairo_paint(cr);cairo_set_line_width(cr,.85);
    if(app->dark_theme)cairo_set_source_rgba(cr,1,1,1,.075);else cairo_set_source_rgba(cr,.15,.21,.30,.085);
    /* Quiet diamond lattice; drawn behind the welcome content only. */
    for(int x=-h*2;x<w+h*2;x+=96){cairo_move_to(cr,x,0);cairo_line_to(cr,x+h*2,h);cairo_move_to(cr,x,0);cairo_line_to(cr,x-h*2,h);}cairo_stroke(cr);
    if(app->dark_theme)cairo_set_source_rgba(cr,.70,.78,.94,.18);else cairo_set_source_rgba(cr,.20,.28,.42,.15);
    for(int y=24;y<h;y+=48)for(int x=((y/48)%2)?72:24;x<w;x+=96){cairo_arc(cr,x,y,.9,0,2*G_PI);cairo_fill(cr);}
    return FALSE;
}
static void set_theme(GtkToggleButton *toggle,gpointer data) {
    if (!gtk_toggle_button_get_active(toggle)) return;
    App *a=data; gboolean dark=GPOINTER_TO_INT(g_object_get_data(G_OBJECT(toggle),"dark"));
    a->dark_theme=dark;
    const char *css=dark ?
        "window, menu, menubar, .background {background-color:#202329;color:#e9ebee;} "
        "box.sidebar, box.inspector {background-color:#282c33;} "
        "treeview, textview, entry, spinbutton {background-color:#242830;color:#f1f3f6;} "
        "spinbutton entry, spinbutton text {color:#f1f3f6;background-color:#242830;} "
        "menubar menuitem, menubar menuitem label, menu menuitem, menu menuitem label {color:#f1f3f6;} "
        ".settings-view, .settings-view viewport, .settings-view viewport > box {background-color:#242830;color:#f1f3f6;} "
        ".settings-view label {color:#f1f3f6;} .settings-view .secondary {color:#b8c1ce;} "
        ".workspace {background-color:#1c1f25;} .secondary {color:#b1b9c5;} .title {color:#f3f5f8;} button {background-image:none;background-color:#353a43;color:#eef0f5;border:1px solid #505762;} button:hover {background-color:#444b56;} button:disabled {color:#777f8b;background-color:#2b3037;}" :
        "window, menu, menubar, .background {background-color:#f5f6f8;color:#252a33;} "
        "box.sidebar, box.inspector {background-color:#fafbfc;} "
        "treeview, textview, entry, spinbutton {background-color:#ffffff;color:#252a33;} "
        "spinbutton entry, spinbutton text {color:#252a33;background-color:#ffffff;} "
        "menubar menuitem, menubar menuitem label, menu menuitem, menu menuitem label {color:#252a33;} "
        ".settings-view, .settings-view viewport, .settings-view viewport > box {background-color:#f8f9fb;color:#252a33;} "
        ".settings-view label {color:#252a33;} .settings-view .secondary {color:#667080;} "
        ".workspace {background-color:#eef0f3;} .secondary {color:#667080;} .title {color:#283240;} button {background-image:none;background-color:#ffffff;color:#29313d;border:1px solid #d2d7df;} button:hover {background-color:#e9edf3;} button:disabled {color:#a4aab3;background-color:#f2f3f5;}";
    const char *common=" * {font-family: sans-serif; font-size: 13px;} "
        "button {border-radius:5px; padding:6px 12px; box-shadow:none; text-shadow:none;} "
        "button:checked {background-image:none;background-color:#5869c9;color:white;border-color:#5869c9;} "
        "button:checked label {color:white;} "
        "button:disabled label, .settings-view button:disabled label {color:#969eaa;} "
        "menubar > menuitem {padding:6px 9px;} treeview {border:0;} "
        ".title {font-size:23px;font-weight:600;} .heading {font-size:12px;font-weight:700;letter-spacing:0.5px;}";
    const char *button_theme=dark?
        "button {background-image:linear-gradient(to bottom,#3e4550,#333943);border-color:#505966;border-top-color:#626c7b;border-bottom-color:#222730;box-shadow:inset 0 1px rgba(255,255,255,0.07),0 1px 2px rgba(0,0,0,0.22);} "
        "button:hover {background-image:linear-gradient(to bottom,#4a5360,#3d4550);border-top-color:#788496;} "
        "button:active {background-image:linear-gradient(to bottom,#2e343d,#363e49);border-color:#242a33;box-shadow:inset 0 1px 2px rgba(0,0,0,0.35);} "
        "button:checked {background-image:linear-gradient(to bottom,#5261b7,#46559f);border-color:#3b4888;border-top-color:#7281cf;box-shadow:inset 0 1px 2px rgba(0,0,0,0.23);} "
        "button:disabled {background-image:none;background-color:#2b3037;border-color:#3b424d;box-shadow:none;}":
        "button {background-image:linear-gradient(to bottom,#ffffff,#edf0f5);border-color:#c4cbd6;border-top-color:#e0e5ed;border-bottom-color:#aeb8c7;box-shadow:inset 0 1px rgba(255,255,255,0.9),0 1px 2px rgba(24,36,58,0.12);} "
        "button:hover {background-image:linear-gradient(to bottom,#ffffff,#e4eaf4);border-color:#aab9cf;} "
        "button:active {background-image:linear-gradient(to bottom,#dce3ee,#edf1f7);border-color:#aab5c6;box-shadow:inset 0 1px 2px rgba(24,36,58,0.18);} "
        "button:checked {background-image:linear-gradient(to bottom,#6273d4,#5061ba);border-color:#4657a7;border-top-color:#8795e3;box-shadow:inset 0 1px 2px rgba(24,36,58,0.18);} "
        "button:disabled {background-image:none;background-color:#f2f3f5;border-color:#d9dee6;box-shadow:none;}";
    const char *scroll_theme=dark?
        ".project-browser treeview:selected, .project-browser treeview:selected:backdrop {background-color:#405b88;color:#ffffff;} scrollbar, scrollbar trough {background-color:#242830;} scrollbar slider {background-color:#505b6b;} scrollbar slider:hover {background-color:#708097;}":
        ".project-browser treeview:selected, .project-browser treeview:selected:backdrop {background-color:#cfdef5;color:#172d4d;} scrollbar, scrollbar trough {background-color:#fafbfc;} scrollbar slider {background-color:#b5bdca;} scrollbar slider:hover {background-color:#8d9aae;}";
    const char *scroll_style=
        ".project-browser {border:0;box-shadow:none;} .project-browser treeview {border:0;outline-width:0;} "
        "scrollbar {-GtkScrollbar-has-backward-stepper:false;-GtkScrollbar-has-forward-stepper:false;-GtkScrollbar-has-secondary-backward-stepper:false;-GtkScrollbar-has-secondary-forward-stepper:false;border:0;padding:0;margin:0;background-image:none;} "
        "scrollbar trough {border:0;padding:0;background-image:none;} "
        "scrollbar button {min-width:0;min-height:0;padding:0;margin:0;border:0;background-image:none;box-shadow:none;-gtk-icon-source:none;} "
        "scrollbar slider {border:0;border-radius:4px;margin:2px;background-image:none;} "
        "scrollbar.vertical, scrollbar.vertical trough {min-width:10px;} "
        "scrollbar.vertical slider {min-width:6px;min-height:32px;} "
        "scrollbar.horizontal, scrollbar.horizontal trough {min-height:10px;} "
        "scrollbar.horizontal slider {min-height:6px;min-width:32px;}";
    const char *run_style=dark?
        "button.run-action {background-image:linear-gradient(to bottom,#405547,#2d3e34);border-color:#466653;border-top-color:#6e987b;border-bottom-color:#1b2c21;box-shadow:inset 0 1px rgba(190,255,210,0.12),0 2px 3px rgba(0,0,0,0.3);} button.run-action:hover {background-image:linear-gradient(to bottom,#4b6954,#354d3d);} button.run-action:active {background-image:linear-gradient(to bottom,#293e30,#354d3c);box-shadow:inset 0 2px 3px rgba(0,0,0,0.3);} button.run-action:disabled {background-image:none;background-color:#2b3037;border-color:#3b424d;box-shadow:none;}":
        "button.run-action {background-image:linear-gradient(to bottom,#f1fff5,#dceee2);border-color:#a6c6b0;border-top-color:#d1e8d8;border-bottom-color:#86aa92;box-shadow:inset 0 1px rgba(255,255,255,0.9),0 2px 3px rgba(24,65,38,0.16);} button.run-action:hover {background-image:linear-gradient(to bottom,#f5fff8,#cce7d5);} button.run-action:active {background-image:linear-gradient(to bottom,#c5ddce,#dceee2);box-shadow:inset 0 2px 3px rgba(24,65,38,0.18);} button.run-action:disabled {background-image:none;background-color:#f2f3f5;border-color:#d9dee6;box-shadow:none;}";
    const char *titlebar_style=dark?
        "headerbar {background-image:none;background-color:#202329;border-bottom:1px solid #15181d;box-shadow:none;} headerbar label {color:#e9ebee;}":
        "headerbar {background-image:none;background-color:#f5f6f8;border-bottom:1px solid #d2d7df;box-shadow:none;} headerbar label {color:#252a33;}";
    gchar *combined=g_strconcat(css,common,button_theme,run_style,scroll_style,scroll_theme,titlebar_style," headerbar {padding:4px 8px;min-height:30px;} headerbar .engine-title {font-size:13px;font-weight:600;} headerbar button.titlebutton {padding:3px;min-width:24px;min-height:24px;}",NULL);
    gtk_css_provider_load_from_data(a->css,combined,-1,NULL); g_free(combined);
    if(a->workspace_pattern)gtk_widget_queue_draw(a->workspace_pattern);
    status(a,dark ? "Dark theme selected." : "Light theme selected.");
}
static GtkWidget *text_label(const char *text,const char *css_class) {
    GtkWidget *label=gtk_label_new(text); gtk_widget_set_halign(label,GTK_ALIGN_START);
    if(css_class) gtk_style_context_add_class(gtk_widget_get_style_context(label),css_class);
    if(g_strcmp0(css_class,"heading")==0){gtk_widget_set_halign(label,GTK_ALIGN_FILL);gtk_label_set_xalign(GTK_LABEL(label),0.5f);}
    return label;
}
static void quit_app(GtkWidget *w,gpointer data) { (void)w; gtk_window_close(GTK_WINDOW(((App *)data)->window)); }
static void editor_settings_dialog(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    GtkWidget *dialog=gtk_dialog_new_with_buttons("Settings",GTK_WINDOW(a->window),GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT,"Close",GTK_RESPONSE_CLOSE,NULL);
    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12); gtk_container_set_border_width(GTK_CONTAINER(box),20);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(dialog))),box,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(box),gtk_label_new("Theme"),FALSE,FALSE,0);
    GtkWidget *light=gtk_radio_button_new_with_label(NULL,"Light"),*dark=gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(light),"Dark");
    g_object_set_data(G_OBJECT(dark),"dark",GINT_TO_POINTER(1));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(a->dark_theme ? dark : light),TRUE);
    g_signal_connect(light,"toggled",G_CALLBACK(set_theme),a); g_signal_connect(dark,"toggled",G_CALLBACK(set_theme),a);
    gtk_box_pack_start(GTK_BOX(box),light,FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(box),dark,FALSE,FALSE,0);
    gtk_widget_show_all(dialog); gtk_dialog_run(GTK_DIALOG(dialog)); gtk_widget_destroy(dialog);
}

#include "multiplayer_editor.h"

static void game_settings_dialog(GtkWidget *widget,gpointer data) {
    (void)widget; App *a=data;
    if(!a->project) { error_dialog(a,"Open or create a game first."); return; }
    GameSettings s=game_settings_load(a->project);
    GtkWidget *d=gtk_dialog_new_with_buttons("Game Settings",GTK_WINDOW(a->window),GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT,"Cancel",GTK_RESPONSE_CANCEL,"Save",GTK_RESPONSE_ACCEPT,NULL);
    GtkWidget *grid=gtk_grid_new(); gtk_container_set_border_width(GTK_CONTAINER(grid),18); gtk_grid_set_row_spacing(GTK_GRID(grid),10); gtk_grid_set_column_spacing(GTK_GRID(grid),18);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(d))),grid,TRUE,TRUE,0);
    GtkWidget *title=gtk_entry_new(); gtk_entry_set_text(GTK_ENTRY(title),s.title);
    GtkWidget *width=number(320,8192,1,s.width),*height=number(240,8192,1,s.height),*fps=number(0,1000,1,s.fps);
    GtkWidget *full=gtk_check_button_new(),*resize=gtk_check_button_new(),*vsync=gtk_check_button_new();
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(full),s.fullscreen); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(resize),s.resizable); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(vsync),s.vsync);
    GtkWidget *scaling=gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(scaling),"Keep aspect ratio"); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(scaling),"Stretch to window"); gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(scaling),"Whole-pixel scaling"); gtk_combo_box_set_active(GTK_COMBO_BOX(scaling),s.scaling);
    setting_row(GTK_GRID(grid),0,"Game title",title); setting_row(GTK_GRID(grid),1,"Window width (pixels)",width); setting_row(GTK_GRID(grid),2,"Window height (pixels)",height); setting_row(GTK_GRID(grid),3,"Frame limit (FPS; 0 = unlimited)",fps); setting_row(GTK_GRID(grid),4,"VSync",vsync); setting_row(GTK_GRID(grid),5,"Start fullscreen",full); setting_row(GTK_GRID(grid),6,"Allow window resizing",resize); setting_row(GTK_GRID(grid),7,"Level display",scaling);
    gtk_widget_show_all(d);
    while(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT) {
        const char *t=gtk_entry_get_text(GTK_ENTRY(title)); if(!*t) { error_dialog(a,"Enter a game title."); continue; }
        gchar *path=g_build_filename(a->project,"Game.ini",NULL); GKeyFile *k=g_key_file_new(); g_key_file_load_from_file(k,path,G_KEY_FILE_KEEP_COMMENTS,NULL);
        g_key_file_set_string(k,"Game","Title",t);
        g_key_file_set_integer(k,"Game","Width",gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(width))); g_key_file_set_integer(k,"Game","Height",gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(height))); g_key_file_set_integer(k,"Game","FPS",gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(fps)));
        g_key_file_set_integer(k,"Game","Scaling",gtk_combo_box_get_active(GTK_COMBO_BOX(scaling)));
        g_key_file_set_boolean(k,"Game","Fullscreen",gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(full))); g_key_file_set_boolean(k,"Game","Resizable",gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(resize))); g_key_file_set_boolean(k,"Game","VSync",gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(vsync)));
        GError *e=NULL; gboolean ok=g_key_file_save_to_file(k,path,&e); g_key_file_unref(k); g_free(path);
        if(!ok) { error_dialog(a,e->message); g_clear_error(&e); continue; }
        status(a,"Game settings saved. Apply on next Run."); break;
    }
    g_free(s.title); gtk_widget_destroy(d);
}

static GtkWidget *menu_item(GtkWidget *menu,const char *name,GCallback callback,App *a) {
    GtkWidget *item=gtk_menu_item_new_with_label(name); gtk_menu_shell_append(GTK_MENU_SHELL(menu),item);
    if(callback) g_signal_connect(item,"activate",callback,a); else gtk_widget_set_sensitive(item,FALSE);
    return item;
}
static GtkWidget *tool(const char *text,GCallback cb,App *a) {
    GtkWidget *b=gtk_button_new_with_label(text); if(cb) g_signal_connect(b,"clicked",cb,a); else gtk_widget_set_sensitive(b,FALSE);
    return b;
}
static void editor_destroyed(GtkWidget *window,gpointer data) {
    (void)data; App *a=g_object_get_data(G_OBJECT(window),"blastgfx-app");
    if(a && a->runner) g_subprocess_force_exit(a->runner);
    g_object_set_data(G_OBJECT(window),"blastgfx-app",NULL); gtk_main_quit();
}
static void open_help(GtkWidget *widget,gpointer data){
 (void)widget;App *app=data;gchar *path=g_build_filename(BlastGFX_PROJECT_ROOT,"docs","help","index.html",NULL);
 if(!g_file_test(path,G_FILE_TEST_IS_REGULAR)){g_free(path);path=g_build_filename(BlastGFX_PROJECT_ROOT,"Help",NULL);}
 gchar *uri=g_filename_to_uri(path,NULL,NULL);GError *error=NULL;
 if(!uri||!gtk_show_uri_on_window(GTK_WINDOW(app->window),uri,GDK_CURRENT_TIME,&error)){error_dialog(app,error?error->message:"Could not open the help manual.");g_clear_error(&error);}g_free(uri);g_free(path);
}
int main(int argc,char **argv) {
    g_set_prgname("blastgfx");g_set_application_name("BlastGFX Engine");gdk_set_program_class("BlastGFX");
    gdk_set_allowed_backends("x11");
    gtk_init(&argc,&argv); App app={0};
    app.window=gtk_window_new(GTK_WINDOW_TOPLEVEL); gtk_window_set_title(GTK_WINDOW(app.window),"BlastGFX Engine");
    gtk_window_set_icon_from_file(GTK_WINDOW(app.window),BlastGFX_PROJECT_ROOT "/Assets/Branding/blastgfx-emblem-v3.png",NULL);
    GtkWidget *titlebar=gtk_header_bar_new();gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(titlebar),TRUE);gtk_header_bar_set_decoration_layout(GTK_HEADER_BAR(titlebar),":minimize,maximize,close");
    GtkWidget *brand_title=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,8);GdkPixbuf *brand_pixbuf=gdk_pixbuf_new_from_file_at_scale(BlastGFX_PROJECT_ROOT "/Assets/Branding/blastgfx-emblem-v3.png",26,26,TRUE,NULL);if(brand_pixbuf){GtkWidget *brand_icon=gtk_image_new_from_pixbuf(brand_pixbuf);gtk_box_pack_start(GTK_BOX(brand_title),brand_icon,FALSE,FALSE,0);g_object_unref(brand_pixbuf);}
    GtkWidget *brand_label=gtk_label_new(NULL);gtk_style_context_add_class(gtk_widget_get_style_context(brand_label),"engine-title");gtk_label_set_ellipsize(GTK_LABEL(brand_label),PANGO_ELLIPSIZE_END);g_object_bind_property(app.window,"title",brand_label,"label",G_BINDING_SYNC_CREATE);gtk_box_pack_start(GTK_BOX(brand_title),brand_label,FALSE,FALSE,0);gtk_header_bar_set_custom_title(GTK_HEADER_BAR(titlebar),brand_title);gtk_window_set_titlebar(GTK_WINDOW(app.window),titlebar);
    g_object_set_data(G_OBJECT(app.window),"blastgfx-app",&app);
    gtk_window_set_default_size(GTK_WINDOW(app.window),1200,760); gtk_widget_set_size_request(app.window,820,520);
    g_signal_connect(app.window,"destroy",G_CALLBACK(editor_destroyed),NULL);
    app.css=gtk_css_provider_new(); gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(app.css),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    GtkWidget *root=gtk_box_new(GTK_ORIENTATION_VERTICAL,0); gtk_container_add(GTK_CONTAINER(app.window),root);
    GtkWidget *bar=gtk_menu_bar_new(); gtk_box_pack_start(GTK_BOX(root),bar,FALSE,FALSE,0);
    const char *menus[]={"File","Edit","View","Create","Game","Tools","Help"};
    for(int i=0;i<7;i++) {
        GtkWidget *top=gtk_menu_item_new_with_label(menus[i]), *menu=gtk_menu_new();
        gtk_menu_item_set_submenu(GTK_MENU_ITEM(top),menu); gtk_menu_shell_append(GTK_MENU_SHELL(bar),top);
        if(i==0) { menu_item(menu,"New Project...",G_CALLBACK(new_game),&app); menu_item(menu,"Open Project...",G_CALLBACK(open_game),&app); menu_item(menu,"Save",NULL,&app); gtk_menu_shell_append(GTK_MENU_SHELL(menu),gtk_separator_menu_item_new()); menu_item(menu,"Quit",G_CALLBACK(quit_app),&app); }
        else if(i==1) menu_item(menu,"Settings...",G_CALLBACK(editor_settings_dialog),&app);
        else if(i==4) { menu_item(menu,"Run Level",G_CALLBACK(run_level),&app); menu_item(menu,"Game Settings...",G_CALLBACK(game_settings_dialog),&app); menu_item(menu,"Multiplayer...",G_CALLBACK(multiplayer_dialog),&app); }
        else if(i==5) menu_item(menu,"Open Code",G_CALLBACK(open_code),&app);
        else if(i==6) menu_item(menu,"User Manual",G_CALLBACK(open_help),&app);
        else menu_item(menu,"Coming soon",NULL,&app);
    }
    GtkWidget *toolbar=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,6); gtk_container_set_border_width(GTK_CONTAINER(toolbar),8);
    gtk_box_pack_start(GTK_BOX(root),toolbar,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(toolbar),tool("New Project",G_CALLBACK(new_game),&app),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(toolbar),tool("Open",G_CALLBACK(open_game),&app),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(toolbar),tool("Save",NULL,&app),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(toolbar),gtk_separator_new(GTK_ORIENTATION_VERTICAL),FALSE,FALSE,4);
    app.run_button=tool("Run",G_CALLBACK(run_level),&app);gtk_style_context_add_class(gtk_widget_get_style_context(app.run_button),"run-action");GtkWidget *play_icon=gtk_drawing_area_new();gtk_widget_set_size_request(play_icon,19,18);g_signal_connect(play_icon,"draw",G_CALLBACK(run_icon_draw),NULL);gtk_button_set_image(GTK_BUTTON(app.run_button),play_icon);gtk_button_set_always_show_image(GTK_BUTTON(app.run_button),TRUE); gtk_box_pack_start(GTK_BOX(toolbar),app.run_button,FALSE,FALSE,0);
    app.stop_button=tool("Stop",G_CALLBACK(stop_level),&app); gtk_widget_set_sensitive(app.stop_button,FALSE); gtk_box_pack_start(GTK_BOX(toolbar),app.stop_button,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(toolbar),tool("Multiplayer",G_CALLBACK(multiplayer_dialog),&app),FALSE,FALSE,0);
    GtkWidget *spacer=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0); gtk_box_pack_start(GTK_BOX(toolbar),spacer,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(root),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,0);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0); gtk_box_pack_start(GTK_BOX(root),body,TRUE,TRUE,0);
    GtkWidget *sidebar=gtk_box_new(GTK_ORIENTATION_VERTICAL,8); gtk_widget_set_size_request(sidebar,240,-1); gtk_style_context_add_class(gtk_widget_get_style_context(sidebar),"sidebar"); gtk_container_set_border_width(GTK_CONTAINER(sidebar),14);
    gtk_box_pack_start(GTK_BOX(body),sidebar,FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(sidebar),text_label("PROJECT", "heading"),FALSE,FALSE,0);
    GtkTreeStore *store=gtk_tree_store_new(1,G_TYPE_STRING);
    const char *resources[]={"Levels","Entities","Sprites","Sounds","Scripts","Backgrounds","Fonts","Particle Effects","Paths"};
    for(int i=0;i<9;i++){ GtkTreeIter iter; gtk_tree_store_append(store,&iter,NULL); gtk_tree_store_set(store,&iter,0,resources[i],-1); }
    app.tree=gtk_tree_view_new_with_model(GTK_TREE_MODEL(store)); g_object_unref(store); gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(app.tree),FALSE);
    g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(app.tree)),"changed",G_CALLBACK(select_project_item),&app);
    gtk_widget_add_events(app.tree,GDK_BUTTON_PRESS_MASK);g_signal_connect(app.tree,"button-press-event",G_CALLBACK(project_context_click),&app);g_signal_connect(app.tree,"popup-menu",G_CALLBACK(project_context_keyboard),&app);
    GtkCellRenderer *cell=gtk_cell_renderer_text_new();GtkTreeViewColumn *project_column=gtk_tree_view_column_new();gtk_tree_view_column_pack_start(project_column,cell,TRUE);gtk_tree_view_column_set_cell_data_func(project_column,cell,project_tree_cell,&app,NULL);gtk_tree_view_append_column(GTK_TREE_VIEW(app.tree),project_column);
    gtk_tree_view_set_level_indentation(GTK_TREE_VIEW(app.tree),12);gtk_tree_view_set_show_expanders(GTK_TREE_VIEW(app.tree),TRUE);
    GtkWidget *project_scroll=editor_scroll_new();gtk_style_context_add_class(gtk_widget_get_style_context(project_scroll),"project-browser");gtk_scrolled_window_set_overlay_scrolling(GTK_SCROLLED_WINDOW(project_scroll),TRUE);gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(project_scroll),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(project_scroll),GTK_SHADOW_NONE);gtk_container_add(GTK_CONTAINER(project_scroll),app.tree);gtk_box_pack_start(GTK_BOX(sidebar),project_scroll,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(body),gtk_separator_new(GTK_ORIENTATION_VERTICAL),FALSE,FALSE,0);
    GtkWidget *workspace=gtk_box_new(GTK_ORIENTATION_VERTICAL,0); gtk_style_context_add_class(gtk_widget_get_style_context(workspace),"workspace"); gtk_box_pack_start(GTK_BOX(body),workspace,TRUE,TRUE,0);
    GtkWidget *tabs=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0); gtk_container_set_border_width(GTK_CONTAINER(tabs),12);
    gtk_box_pack_start(GTK_BOX(tabs),text_label("Welcome",NULL),FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(workspace),tabs,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(workspace),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,0);
    GtkWidget *center=gtk_box_new(GTK_ORIENTATION_VERTICAL,12); gtk_widget_set_halign(center,GTK_ALIGN_CENTER); gtk_widget_set_valign(center,GTK_ALIGN_CENTER);
    app.workspace_stack=gtk_stack_new();
    gtk_box_pack_start(GTK_BOX(workspace),app.workspace_stack,TRUE,TRUE,0);
    GtkWidget *welcome_surface=gtk_overlay_new();app.workspace_pattern=gtk_drawing_area_new();gtk_widget_set_hexpand(app.workspace_pattern,TRUE);gtk_widget_set_vexpand(app.workspace_pattern,TRUE);g_signal_connect(app.workspace_pattern,"draw",G_CALLBACK(workspace_pattern_draw),&app);gtk_container_add(GTK_CONTAINER(welcome_surface),app.workspace_pattern);gtk_overlay_add_overlay(GTK_OVERLAY(welcome_surface),center);
    gtk_stack_add_named(GTK_STACK(app.workspace_stack),welcome_surface,"welcome");
    GtkWidget *modebar=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_style_context_add_class(gtk_widget_get_style_context(modebar),"linked");
    app.mode_2d=gtk_radio_button_new_with_label(NULL,"2D");
    GtkWidget *mode3d=gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(app.mode_2d),"3D");
    gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(app.mode_2d),FALSE); gtk_toggle_button_set_mode(GTK_TOGGLE_BUTTON(mode3d),FALSE);
    g_object_set_data(G_OBJECT(mode3d),"mode-3d",GINT_TO_POINTER(1));
    gtk_box_pack_start(GTK_BOX(modebar),app.mode_2d,FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(modebar),mode3d,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(toolbar),modebar,FALSE,FALSE,8);
    GtkWidget *future3d=gtk_label_new("3D — Not available yet");
    gtk_stack_add_named(GTK_STACK(app.workspace_stack),future3d,"3d");
    g_signal_connect(app.mode_2d,"toggled",G_CALLBACK(workspace_mode_changed),&app); g_signal_connect(mode3d,"toggled",G_CALLBACK(workspace_mode_changed),&app);

    app.heading=gtk_label_new("Welcome to BlastGFX"); gtk_style_context_add_class(gtk_widget_get_style_context(app.heading),"title");
    app.detail=gtk_label_new(""); gtk_style_context_add_class(gtk_widget_get_style_context(app.detail),"secondary");
    gtk_box_pack_start(GTK_BOX(center),app.heading,FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(center),app.detail,FALSE,FALSE,0);
    app.start=tool("Create New Project",G_CALLBACK(new_game),&app); gtk_widget_set_halign(app.start,GTK_ALIGN_CENTER); gtk_box_pack_start(GTK_BOX(center),app.start,FALSE,FALSE,8);
    gtk_box_pack_start(GTK_BOX(body),gtk_separator_new(GTK_ORIENTATION_VERTICAL),FALSE,FALSE,0);
    GtkWidget *inspector=gtk_box_new(GTK_ORIENTATION_VERTICAL,8); gtk_widget_set_size_request(inspector,205,-1); gtk_style_context_add_class(gtk_widget_get_style_context(inspector),"inspector"); gtk_container_set_border_width(GTK_CONTAINER(inspector),14);
    gtk_box_pack_start(GTK_BOX(body),inspector,FALSE,FALSE,0); gtk_box_pack_start(GTK_BOX(inspector),text_label("CREATE NEW","heading"),FALSE,FALSE,0);
    const char *types[]={"Level","Entity","Sprite","Sound","Script","Background","Font","Particle Effect","Path"};
    for(int i=0;i<9;i++) {
        GtkWidget *button=gtk_button_new_with_label(types[i]);
        g_object_set_data(G_OBJECT(button),"resource-type",(gpointer)types[i]);
        g_signal_connect(button,"clicked",i==8 ? G_CALLBACK(path_editor_new) : G_CALLBACK(new_resource),&app);
        gtk_box_pack_start(GTK_BOX(inspector),button,FALSE,FALSE,0);
    }
    gtk_box_pack_start(GTK_BOX(root),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,0);
    app.status=text_label("Ready", "secondary"); gtk_widget_set_margin_start(app.status,12); gtk_widget_set_margin_top(app.status,6); gtk_widget_set_margin_bottom(app.status,6); gtk_box_pack_start(GTK_BOX(root),app.status,FALSE,FALSE,0);
    GtkWidget *initial_theme=gtk_check_button_new();g_object_set_data(G_OBJECT(initial_theme),"dark",GINT_TO_POINTER(1)); gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(initial_theme),TRUE);
    set_theme(GTK_TOGGLE_BUTTON(initial_theme),&app); g_object_ref_sink(initial_theme); g_object_unref(initial_theme);
    gtk_widget_show_all(app.window);
    if (argc>1) {
        gchar *script=g_build_filename(argv[1],"Program.cs",NULL);
        if (g_file_test(script,G_FILE_TEST_IS_REGULAR)) {
            app.project=g_strdup(argv[1]); app.script=g_strdup(script);
            gchar *name=g_path_get_basename(argv[1]);
            gchar *title=g_strdup_printf("BlastGFX Engine - %s",name);
            gtk_window_set_title(GTK_WINDOW(app.window),title);
            gtk_label_set_text(GTK_LABEL(app.heading),name);
            gtk_label_set_text(GTK_LABEL(app.detail),"");
            gtk_widget_hide(app.start); refresh_resources(&app); gtk_tree_view_expand_all(GTK_TREE_VIEW(app.tree)); status(&app,"Project open.");
            g_free(title); g_free(name);
        }
        g_free(script);
    }
    if(app.project && argc>2 && !strcmp(argv[2],"--multiplayer"))multiplayer_dialog(NULL,&app);
    if(app.project && argc>3 && !strcmp(argv[2],"--entity"))project_select_resource(&app,1,argv[3]);
    if(app.project && argc>3 && !strcmp(argv[2],"--sprite"))project_select_resource(&app,2,argv[3]);
    if(app.project && argc>3 && !strcmp(argv[2],"--path")) path_editor_open(&app,argv[3]);
    if(app.project && argc>3 && !strcmp(argv[2],"--run-level")){app.level_path=g_build_filename(app.project,"Resources","Levels",argv[3],NULL);run_level(NULL,&app);}
    gtk_main();
    g_clear_object(&app.runner); g_free(app.before_3d); g_free(app.project); g_free(app.script); g_free(app.edit_path); g_free(app.level_path); g_object_unref(app.css); return 0;
}
