#define main blastgfx_editor_main
#include "../src/editor_gtk.c"
#undef main
static gboolean capture(gpointer data) {
    (void)data;GList *windows=gtk_window_list_toplevels();
    for(GList *n=windows;n;n=n->next)if(GTK_IS_DIALOG(n->data)&&g_strcmp0(gtk_window_get_title(GTK_WINDOW(n->data)),"Path")==0){
        GtkWidget *w=n->data;GdkPixbuf *pix=gdk_pixbuf_get_from_window(gtk_widget_get_window(w),0,0,gtk_widget_get_allocated_width(w),gtk_widget_get_allocated_height(w));g_assert_nonnull(pix);gdk_pixbuf_save(pix,"/tmp/blastgfx-path-editor.png","png",NULL,NULL);g_object_unref(pix);gtk_dialog_response(GTK_DIALOG(w),GTK_RESPONSE_ACCEPT);g_list_free(windows);return G_SOURCE_REMOVE;
    }g_list_free(windows);return G_SOURCE_CONTINUE;
}
int main(int argc,char **argv){gdk_set_allowed_backends("x11");gtk_init(&argc,&argv);g_assert_cmpint(argc,==,2);App a={0};a.project=argv[1];a.window=gtk_window_new(GTK_WINDOW_TOPLEVEL);a.status=gtk_label_new("");GtkTreeStore *store=gtk_tree_store_new(1,G_TYPE_STRING);a.tree=gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));g_object_unref(store);g_timeout_add_seconds(2,capture,NULL);path_editor_open(&a,"patrol");g_assert_cmpstr(gtk_label_get_text(GTK_LABEL(a.status)),==,"Path saved.");gtk_widget_destroy(a.window);return 0;}
