#define main blastgfx_editor_main
#include "../src/editor_gtk.c"
#undef main
static gboolean resize_preview(gpointer data) {
    App *a=data; gtk_window_resize(GTK_WINDOW(a->window),800,600); return G_SOURCE_REMOVE;
}
static gboolean finish(gpointer data) {
    App *a=data;
    g_assert_nonnull(a->runner);
    g_assert_cmpstr(gtk_stack_get_visible_child_name(GTK_STACK(a->workspace_stack)),==,"game");
    GdkWindow *w=gtk_widget_get_window(a->game_view);
    GdkPixbuf *pix=gdk_pixbuf_get_from_window(w,0,0,gdk_window_get_width(w),gdk_window_get_height(w));
    g_assert_cmpint(gdk_window_get_width(w),==,800);
    g_assert_cmpint(gdk_window_get_height(w),==,600);
    g_assert_nonnull(pix); gdk_pixbuf_save(pix,"/tmp/blastgfx-embedded-preview.png","png",NULL,NULL); g_object_unref(pix);
    stop_level(NULL,a); return G_SOURCE_REMOVE;
}
static gboolean check_stopped(gpointer data) {
    App *a=data; if(a->runner) return G_SOURCE_CONTINUE;
    g_assert_null(a->game_view);
    g_assert_cmpstr(gtk_stack_get_visible_child_name(GTK_STACK(a->workspace_stack)),==,"welcome");
    gtk_main_quit(); return G_SOURCE_REMOVE;
}
int main(int argc,char **argv) {
    gdk_set_allowed_backends("x11"); gtk_init(&argc,&argv); App a={0};
    a.project=argv[1]; if(argc>2) a.level_path=argv[2]; a.window=gtk_window_new(GTK_WINDOW_TOPLEVEL); gtk_window_set_default_size(GTK_WINDOW(a.window),640,480);
    g_object_set_data(G_OBJECT(a.window),"blastgfx-app",&a);
    a.workspace_stack=gtk_stack_new(); gtk_container_add(GTK_CONTAINER(a.window),a.workspace_stack);
    gtk_stack_add_named(GTK_STACK(a.workspace_stack),gtk_label_new("test"),"welcome");
    a.status=gtk_label_new(""); a.run_button=gtk_button_new(); a.stop_button=gtk_button_new();
    gtk_widget_show_all(a.window); run_level(NULL,&a);
    g_timeout_add_seconds(3,resize_preview,&a);
    g_timeout_add_seconds(8,finish,&a); g_timeout_add(100,check_stopped,&a); gtk_main();
    gtk_widget_destroy(a.window); return 0;
}
