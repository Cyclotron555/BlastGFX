#ifndef BlastGFX_GAME_SETTINGS_H
#define BlastGFX_GAME_SETTINGS_H
#include <glib.h>
typedef struct { gchar *title; int width,height,fps,scaling; gboolean fullscreen,resizable,vsync; } GameSettings;
static GameSettings game_settings_load(const char *project) {
    gchar *canonical=g_canonicalize_filename(project,NULL);
    gchar *project_name=g_path_get_basename(canonical); g_free(canonical);
    GameSettings s={project_name,1280,720,60,0,FALSE,TRUE,TRUE};
    gchar *path=g_build_filename(project,"Game.ini",NULL); GKeyFile *k=g_key_file_new();
    if(g_key_file_load_from_file(k,path,G_KEY_FILE_NONE,NULL)) {
        gchar *t=g_key_file_get_string(k,"Game","Title",NULL);
        if(t && *t) { g_free(s.title); s.title=t; } else g_free(t);
#define READ_INT(key,field,min,max) if(g_key_file_has_key(k,"Game",key,NULL)) { GError *e=NULL; int v=g_key_file_get_integer(k,"Game",key,&e); if(!e && v>=min && v<=max) s.field=v; g_clear_error(&e); }
        READ_INT("Width",width,320,8192); READ_INT("Height",height,240,8192);
        READ_INT("FPS",fps,0,1000); READ_INT("Scaling",scaling,0,2);
#undef READ_INT
#define READ_BOOL(key,field) if(g_key_file_has_key(k,"Game",key,NULL)) { GError *e=NULL; gboolean v=g_key_file_get_boolean(k,"Game",key,&e); if(!e) s.field=v; g_clear_error(&e); }
        READ_BOOL("Fullscreen",fullscreen); READ_BOOL("Resizable",resizable); READ_BOOL("VSync",vsync);
#undef READ_BOOL
    }
    g_key_file_unref(k); g_free(path); return s;
}
#endif
