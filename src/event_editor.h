#include "event_source.h"
/* Add Code opens a plain event body in VS Code; wrappers are generated at Run. */
static void open_event_code(GtkWidget *button,gpointer data) {
    App *a=data; gboolean level=g_str_equal(a->resource_type,"Level");
    const char *event=g_object_get_data(G_OBJECT(button),"event-name");
    const char *label=g_object_get_data(G_OBJECT(button),"event-label");
    if (!a->project || !a->edit_path) { error_dialog(a,"Save this item before adding code."); return; }
    const char *name=gtk_entry_get_text(GTK_ENTRY(a->resource_entry));
    char *expected=g_strconcat(name,".ini",NULL),*saved=g_path_get_basename(a->edit_path);
    gboolean same=valid_name(name) && !strcmp(expected,saved); g_free(expected); g_free(saved);
    if (!same) { error_dialog(a,"Save the resource name before adding code."); return; }
    char *program=g_find_program_in_path("code"); if (!program) program=g_find_program_in_path("code-insiders");
    if (!program) { error_dialog(a,"VS Code's command-line launcher was not found."); return; }
    const char *group=level ? "Levels" : "Entities";
    char *folder=g_build_filename(a->project,"Scripts","Events",group,NULL),*inifile=g_strconcat(name,".ini",NULL),*source=g_build_filename(folder,inifile,NULL);
    char *csfile=g_strconcat(name,".cs",NULL),*target=g_build_filename(a->project,"Scripts",group,csfile,NULL);
    GError *error=NULL; GKeyFile *events=g_key_file_new(); char *path=NULL;
    if (g_file_test(source,G_FILE_TEST_EXISTS)) {
        if (!g_key_file_load_from_file(events,source,G_KEY_FILE_NONE,&error)) goto failed;
    } else if (g_file_test(target,G_FILE_TEST_EXISTS)) {
        g_set_error_literal(&error,G_FILE_ERROR,G_FILE_ERROR_FAILED,"Existing full C# code was preserved. This script needs conversion before body-only editing."); goto failed;
    }
    char *key=g_strconcat(event,"File",NULL),*filename=g_key_file_get_string(events,"Events",key,NULL);
    if (!filename) {
        filename=g_strdup_printf("%s.%s.code",name,label);
        char *candidate=g_build_filename(folder,filename,NULL);
        if (g_file_test(candidate,G_FILE_TEST_EXISTS)) {
            char *id=g_uuid_string_random(); g_free(filename);
            filename=g_strdup_printf("%s.%s.%s.code",name,label,id); g_free(id);
        }
        g_free(candidate);
    }
    if (strchr(filename,'/') || strchr(filename,'\\') || filename[0]=='.') { g_set_error_literal(&error,G_FILE_ERROR,G_FILE_ERROR_INVAL,"Invalid event filename."); g_free(key); g_free(filename); goto failed; }
    path=g_build_filename(folder,filename,NULL);
    if (g_mkdir_with_parents(folder,0755)!=0) { g_set_error_literal(&error,G_FILE_ERROR,G_FILE_ERROR_FAILED,"Could not create event folder."); g_free(key); g_free(filename); goto failed; }
    if (!g_file_test(path,G_FILE_TEST_EXISTS)) {
        char *body=g_key_file_get_string(events,"Events",event,NULL);
        const char *initial=body ? body : !strcmp(event,"Step") ? "// Check input and update behavior here.\nif (KeyPressed(Key.Q))\n{\n    // Do something.\n}\n" : !strcmp(event,"Timer") ? "// name identifies the timer that finished.\n" : "// Set starting values here.\n";
        gboolean ok=g_file_set_contents(path,initial,-1,&error); g_free(body);
        if (!ok) { g_free(key); g_free(filename); goto failed; }
    }
    g_key_file_set_string(events,"Events",key,filename); g_free(key); g_free(filename);
    char *metadata=g_key_file_to_data(events,NULL,NULL);
    gboolean ok=g_file_set_contents(source,metadata,-1,&error); g_free(metadata);
    if (!ok || !event_sources_generate(a->project,&error)) goto failed;
    char *args[]={program,"--reuse-window","--goto",path,NULL};
    if (!g_spawn_async(NULL,args,NULL,G_SPAWN_SEARCH_PATH,NULL,NULL,NULL,&error)) goto failed;
    char *message=g_strdup_printf("%s code opened in VS Code. Save there, then Run.",label); status(a,message); g_free(message); goto done;
failed:
    error_dialog(a,error ? error->message : "Could not open event code."); g_clear_error(&error);
done:
    g_free(path); g_key_file_unref(events); g_free(program); g_free(folder); g_free(inifile); g_free(source); g_free(csfile); g_free(target);
}
static GtkWidget *event_code_button(App *a,const char *event,const char *label) {
    GtkWidget *button=gtk_button_new_with_label("Add Code");
    g_object_set_data_full(G_OBJECT(button),"event-name",g_strdup(event),g_free);
    g_object_set_data_full(G_OBJECT(button),"event-label",g_strdup(label),g_free);
    gtk_widget_set_halign(button,GTK_ALIGN_START);
    g_signal_connect(button,"clicked",G_CALLBACK(open_event_code),a); return button;
}
