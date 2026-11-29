#include <glib/gstdio.h>
#include "../src/game_settings.h"
int main(void) {
    gchar *dir=g_dir_make_tmp("blastgfx-settings-XXXXXX",NULL); g_assert_nonnull(dir);
    GameSettings s=game_settings_load(dir); gchar *expected=g_path_get_basename(dir); g_assert_cmpstr(s.title,==,expected); g_free(expected); g_assert_cmpint(s.fps,==,60); g_assert_true(s.vsync); g_free(s.title);
    gchar *path=g_build_filename(dir,"Game.ini",NULL);
    g_file_set_contents(path,"[Game]\nTitle=BattleDroids\nWidth=1920\nHeight=1080\nFPS=144\nFullscreen=true\nResizable=false\nVSync=false\nScaling=2\n",-1,NULL);
    s=game_settings_load(dir); g_assert_cmpstr(s.title,==,"BattleDroids"); g_assert_cmpint(s.width,==,1920); g_assert_cmpint(s.height,==,1080); g_assert_cmpint(s.fps,==,144); g_assert_true(s.fullscreen); g_assert_false(s.resizable); g_assert_false(s.vsync); g_assert_cmpint(s.scaling,==,2); g_free(s.title);
    g_file_set_contents(path,"[Game]\nWidth=-1\nFPS=wrong\nVSync=wrong\nScaling=99\n",-1,NULL);
    s=game_settings_load(dir); g_assert_cmpint(s.width,==,1280); g_assert_cmpint(s.fps,==,60); g_assert_true(s.vsync); g_assert_cmpint(s.scaling,==,0); g_free(s.title);
    g_remove(path); g_rmdir(dir); g_free(path); g_free(dir); return 0;
}
