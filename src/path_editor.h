#ifndef BLASTGFX_PATH_EDITOR_H
#define BLASTGFX_PATH_EDITOR_H
#include <math.h>
typedef struct {double x,y;} RoutePoint;
typedef struct {
    App *app; GtkWidget *dialog,*canvas,*name,*level,*grid,*snap,*closed,*smooth,*list,*x,*y,*dimensions,*facing,*offset,*rows[4],*offset_label,*row_labels[4];
    GArray *points; gchar *original; int width,height,selected; gboolean editing; double scale,left,top;
} PathEditor;
static void path_points_refresh(PathEditor *p) {
    p->editing=TRUE;GtkListStore *store=GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(p->list)));gtk_list_store_clear(store);
    for(guint i=0;i<p->points->len;i++){RoutePoint v=g_array_index(p->points,RoutePoint,i);GtkTreeIter iter;gtk_list_store_append(store,&iter);gtk_list_store_set(store,&iter,0,(int)i+1,1,v.x,2,v.y,-1);}
    if(p->selected>=0 && p->selected<(int)p->points->len) {
        RoutePoint v=g_array_index(p->points,RoutePoint,p->selected);gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->x),v.x);gtk_spin_button_set_value(GTK_SPIN_BUTTON(p->y),v.y);
        GtkTreePath *row=gtk_tree_path_new_from_indices(p->selected,-1);gtk_tree_view_set_cursor(GTK_TREE_VIEW(p->list),row,NULL,FALSE);gtk_tree_path_free(row);
    }
    p->editing=FALSE;gtk_widget_queue_draw(p->canvas);
}
static RoutePoint path_sample(PathEditor *p,int segment,double t) {
    int count=p->points->len;gboolean closed=gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p->closed));
    int a=segment-1,b=segment,c=segment+1,d=segment+2;
    a=closed?(a+count)%count:MAX(0,a);c=closed?c%count:MIN(count-1,c);d=closed?d%count:MIN(count-1,d);
    RoutePoint v0=g_array_index(p->points,RoutePoint,a),v1=g_array_index(p->points,RoutePoint,b),v2=g_array_index(p->points,RoutePoint,c),v3=g_array_index(p->points,RoutePoint,d);
    double t2=t*t,t3=t2*t;
    RoutePoint v={.5*((2*v1.x)+(-v0.x+v2.x)*t+(2*v0.x-5*v1.x+4*v2.x-v3.x)*t2+(-v0.x+3*v1.x-3*v2.x+v3.x)*t3),.5*((2*v1.y)+(-v0.y+v2.y)*t+(2*v0.y-5*v1.y+4*v2.y-v3.y)*t2+(-v0.y+3*v1.y-3*v2.y+v3.y)*t3)};
    v.x=CLAMP(v.x,0,p->width);v.y=CLAMP(v.y,0,p->height);return v;
}
static gboolean path_canvas_draw(GtkWidget *widget,cairo_t *cr,gpointer data) {
    PathEditor *p=data;double w=gtk_widget_get_allocated_width(widget),h=gtk_widget_get_allocated_height(widget);
    cairo_set_source_rgb(cr,.12,.14,.17);cairo_paint(cr);
    p->scale=MIN((w-30)/p->width,(h-30)/p->height);p->left=(w-p->width*p->scale)/2;p->top=(h-p->height*p->scale)/2;
    if(p->scale<=0)return FALSE;
    cairo_translate(cr,p->left,p->top);cairo_scale(cr,p->scale,p->scale);
    cairo_rectangle(cr,0,0,p->width,p->height);cairo_set_source_rgb(cr,.22,.25,.28);cairo_fill(cr);
    int grid=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->grid));int visible=grid;while(visible*p->scale<8)visible*=2;
    cairo_set_line_width(cr,1/p->scale);cairo_set_source_rgb(cr,.3,.34,.38);
    for(int x=0;x<=p->width;x+=visible){cairo_move_to(cr,x,0);cairo_line_to(cr,x,p->height);}for(int y=0;y<=p->height;y+=visible){cairo_move_to(cr,0,y);cairo_line_to(cr,p->width,y);}cairo_stroke(cr);
    cairo_set_source_rgb(cr,.9,.94,.98);cairo_rectangle(cr,0,0,p->width,p->height);cairo_stroke(cr);
    if(p->points->len){RoutePoint first=g_array_index(p->points,RoutePoint,0);cairo_move_to(cr,first.x,first.y);
        int segments=(int)p->points->len-1+(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p->closed))?1:0);
        for(int i=0;i<segments;i++){
            if(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p->smooth)) && p->points->len>2){for(int j=1;j<=16;j++){RoutePoint q=path_sample(p,i,j/16.0);cairo_line_to(cr,q.x,q.y);}}
            else{RoutePoint q=g_array_index(p->points,RoutePoint,(i+1)%p->points->len);cairo_line_to(cr,q.x,q.y);}
        }cairo_set_source_rgb(cr,1,.7,.2);cairo_set_line_width(cr,2/p->scale);cairo_stroke(cr);
        for(guint i=0;i<p->points->len;i++){RoutePoint v=g_array_index(p->points,RoutePoint,i);cairo_arc(cr,v.x,v.y,5/p->scale,0,6.283185);if((int)i==p->selected)cairo_set_source_rgb(cr,1,.3,.3);else cairo_set_source_rgb(cr,.2,1,.8);cairo_fill(cr);cairo_set_source_rgb(cr,1,1,1);cairo_set_font_size(cr,12/p->scale);cairo_move_to(cr,v.x+7/p->scale,v.y-5/p->scale);char label[16];g_snprintf(label,sizeof(label),"%u",i+1);cairo_show_text(cr,label);}
    }return FALSE;
}
static RoutePoint path_pointer(PathEditor *p,double x,double y){RoutePoint v={CLAMP((x-p->left)/p->scale,0,p->width),CLAMP((y-p->top)/p->scale,0,p->height)};if(gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p->snap))){int g=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p->grid));v.x=CLAMP(round(v.x/g)*g,0,p->width);v.y=CLAMP(round(v.y/g)*g,0,p->height);}return v;}
static gboolean path_click(GtkWidget *widget,GdkEventButton *event,gpointer data){(void)widget;PathEditor *p=data;if(p->scale<=0)return FALSE;if(event->x<p->left||event->y<p->top||event->x>p->left+p->width*p->scale||event->y>p->top+p->height*p->scale)return FALSE;
    RoutePoint v=path_pointer(p,event->x,event->y);int nearest=-1;double best=12/p->scale;
    for(guint i=0;i<p->points->len;i++){RoutePoint q=g_array_index(p->points,RoutePoint,i);double distance=hypot(q.x-v.x,q.y-v.y);if(distance<best){best=distance;nearest=i;}}
    if(event->button==3){if(nearest>=0){g_array_remove_index(p->points,nearest);p->selected=-1;}}
    else if(event->button==1){if(nearest<0 && p->points->len<4096){g_array_append_val(p->points,v);nearest=p->points->len-1;}p->selected=nearest;}
    path_points_refresh(p);return TRUE;
}
static gboolean path_drag(GtkWidget *widget,GdkEventMotion *event,gpointer data){(void)widget;PathEditor *p=data;if((event->state&GDK_BUTTON1_MASK)&&p->selected>=0){g_array_index(p->points,RoutePoint,p->selected)=path_pointer(p,event->x,event->y);path_points_refresh(p);}return TRUE;}
static void path_coordinate(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;if(p->editing||p->selected<0)return;g_array_index(p->points,RoutePoint,p->selected)=(RoutePoint){gtk_spin_button_get_value(GTK_SPIN_BUTTON(p->x)),gtk_spin_button_get_value(GTK_SPIN_BUTTON(p->y))};path_points_refresh(p);}
static void path_select(GtkTreeSelection *selection,gpointer data){PathEditor *p=data;if(p->editing)return;GtkTreeModel *model;GtkTreeIter iter;if(gtk_tree_selection_get_selected(selection,&model,&iter)){int index;gtk_tree_model_get(model,&iter,0,&index,-1);p->selected=index-1;path_points_refresh(p);}}
static void path_repaint(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;gtk_widget_queue_draw(p->canvas);}
static void path_remove(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;if(p->selected>=0){g_array_remove_index(p->points,p->selected);p->selected=-1;path_points_refresh(p);}}
static void path_add(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;if(p->points->len>=4096)return;RoutePoint q={gtk_spin_button_get_value(GTK_SPIN_BUTTON(p->x)),gtk_spin_button_get_value(GTK_SPIN_BUTTON(p->y))};g_array_append_val(p->points,q);p->selected=p->points->len-1;path_points_refresh(p);}
static void path_undo(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;if(p->points->len){g_array_remove_index(p->points,p->points->len-1);p->selected=-1;path_points_refresh(p);}}
static void path_level_changed(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;gchar *name=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(p->level));if(!name)return;gchar *filename=g_strconcat(name,".ini",NULL),*path=g_build_filename(p->app->project,"Resources","Levels",filename,NULL);GKeyFile *k=g_key_file_new();g_key_file_load_from_file(k,path,G_KEY_FILE_NONE,NULL);p->width=CLAMP(g_key_file_get_integer(k,"Settings","Width (pixels)",NULL),1,32768);p->height=CLAMP(g_key_file_get_integer(k,"Settings","Height (pixels)",NULL),1,32768);g_key_file_unref(k);g_free(path);g_free(filename);g_free(name);p->editing=TRUE;gtk_spin_button_set_range(GTK_SPIN_BUTTON(p->x),0,p->width);gtk_spin_button_set_range(GTK_SPIN_BUTTON(p->y),0,p->height);p->editing=FALSE;gchar *label=g_strdup_printf("%d × %d",p->width,p->height);gtk_label_set_text(GTK_LABEL(p->dimensions),label);g_free(label);gtk_widget_queue_draw(p->canvas);}
static void path_choose_level(GtkWidget *combo,const char *name) {
    GtkTreeModel *model=gtk_combo_box_get_model(GTK_COMBO_BOX(combo));GtkTreeIter iter;
    if(gtk_tree_model_get_iter_first(model,&iter))do{gchar *value=NULL;gtk_tree_model_get(model,&iter,0,&value,-1);gboolean match=g_strcmp0(value,name)==0;g_free(value);if(match){gtk_combo_box_set_active_iter(GTK_COMBO_BOX(combo),&iter);return;}}while(gtk_tree_model_iter_next(model,&iter));
}
static void path_cell_text(GtkTreeViewColumn *column,GtkCellRenderer *cell,GtkTreeModel *model,GtkTreeIter *iter,gpointer data) {
    (void)column;double value;gtk_tree_model_get(model,iter,GPOINTER_TO_INT(data),&value,-1);gchar text[40];g_ascii_formatd(text,sizeof(text),"%.2f",value);g_object_set(cell,"text",text,NULL);
}
static void path_facing_changed(GtkWidget *widget,gpointer data){(void)widget;PathEditor *p=data;int mode=gtk_combo_box_get_active(GTK_COMBO_BOX(p->facing));gtk_widget_set_visible(p->offset,mode==2);gtk_widget_set_visible(p->offset_label,mode==2);for(int i=0;i<4;i++){gtk_widget_set_visible(p->rows[i],mode==3);gtk_widget_set_visible(p->row_labels[i],mode==3);}}
static void path_editor_open(App *a,const char *existing){
    if(!a->project||a->runner){status(a,"Open a game and stop the preview first.");return;}
    PathEditor p={0};p.app=a;p.width=1280;p.height=720;p.selected=-1;p.original=g_strdup(existing);p.points=g_array_new(FALSE,FALSE,sizeof(RoutePoint));
    p.dialog=gtk_dialog_new_with_buttons("Path",GTK_WINDOW(a->window),GTK_DIALOG_MODAL|GTK_DIALOG_DESTROY_WITH_PARENT,"Cancel",GTK_RESPONSE_CANCEL,"Save",GTK_RESPONSE_ACCEPT,NULL);gtk_window_set_default_size(GTK_WINDOW(p.dialog),1120,650);
    GtkWidget *body=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12),*left=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);gtk_container_set_border_width(GTK_CONTAINER(body),12);gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(p.dialog))),body,TRUE,TRUE,0);gtk_box_pack_start(GTK_BOX(body),left,FALSE,FALSE,0);
    p.name=gtk_entry_new();gtk_entry_set_text(GTK_ENTRY(p.name),existing?existing:"path1");gtk_box_pack_start(GTK_BOX(left),gtk_label_new("Name"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),p.name,FALSE,FALSE,0);
    p.level=resource_choice(a,"Levels");gtk_box_pack_start(GTK_BOX(left),gtk_label_new("Level"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),p.level,FALSE,FALSE,0);p.dimensions=gtk_label_new("");gtk_box_pack_start(GTK_BOX(left),p.dimensions,FALSE,FALSE,0);
    p.grid=number(1,1024,1,32);p.snap=gtk_check_button_new_with_label("Snap");gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(p.snap),TRUE);gtk_box_pack_start(GTK_BOX(left),p.snap,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),p.grid,FALSE,FALSE,0);
    p.closed=gtk_check_button_new_with_label("Closed");p.smooth=gtk_check_button_new_with_label("Smooth");gtk_box_pack_start(GTK_BOX(left),p.closed,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),p.smooth,FALSE,FALSE,0);
    GtkListStore *store=gtk_list_store_new(3,G_TYPE_INT,G_TYPE_DOUBLE,G_TYPE_DOUBLE);p.list=gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));g_object_unref(store);const char *columns[]={"Point","X","Y"};for(int i=0;i<3;i++){GtkCellRenderer *cell=gtk_cell_renderer_text_new();gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(p.list),-1,columns[i],cell,"text",i,NULL);if(i)gtk_tree_view_column_set_cell_data_func(gtk_tree_view_get_column(GTK_TREE_VIEW(p.list),i),cell,path_cell_text,GINT_TO_POINTER(i),NULL);}
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL);gtk_widget_set_size_request(scroll,210,160);gtk_container_add(GTK_CONTAINER(scroll),p.list);gtk_box_pack_start(GTK_BOX(left),scroll,TRUE,TRUE,0);
    p.x=number(0,32768,1,0);p.y=number(0,32768,1,0);gtk_box_pack_start(GTK_BOX(left),gtk_label_new("X"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),p.x,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),gtk_label_new("Y"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(left),p.y,FALSE,FALSE,0);
    GtkWidget *buttons=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,4);gtk_box_pack_start(GTK_BOX(left),buttons,FALSE,FALSE,0);const char *names[]={"Add","Delete","Undo"};GCallback callbacks[]={G_CALLBACK(path_add),G_CALLBACK(path_remove),G_CALLBACK(path_undo)};for(int i=0;i<3;i++){GtkWidget *b=gtk_button_new_with_label(names[i]);gtk_box_pack_start(GTK_BOX(buttons),b,FALSE,FALSE,0);g_signal_connect(b,"clicked",callbacks[i],&p);}
    p.canvas=gtk_drawing_area_new();gtk_widget_set_size_request(p.canvas,400,350);gtk_widget_set_hexpand(p.canvas,TRUE);gtk_widget_set_vexpand(p.canvas,TRUE);gtk_box_pack_start(GTK_BOX(body),p.canvas,TRUE,TRUE,0);gtk_widget_add_events(p.canvas,GDK_BUTTON_PRESS_MASK|GDK_POINTER_MOTION_MASK);
    GtkWidget *right=gtk_box_new(GTK_ORIENTATION_VERTICAL,8);gtk_widget_set_size_request(right,185,-1);gtk_box_pack_start(GTK_BOX(body),right,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(right),gtk_label_new("Sprite Facing"),FALSE,FALSE,0);
    p.facing=gtk_combo_box_text_new();const char *facing_names[]={"Use entity setting","Keep facing","Rotate sprite","Directional rows","Flip left / right"};for(int i=0;i<5;i++)gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(p.facing),facing_names[i]);gtk_combo_box_set_active(GTK_COMBO_BOX(p.facing),0);gtk_box_pack_start(GTK_BOX(right),p.facing,FALSE,FALSE,0);
    p.offset_label=gtk_label_new("Rotation offset (°)");gtk_box_pack_start(GTK_BOX(right),p.offset_label,FALSE,FALSE,0);p.offset=number(-360,360,1,0);gtk_box_pack_start(GTK_BOX(right),p.offset,FALSE,FALSE,0);
    const char *row_names[]={"Down row","Left row","Right row","Up row"};for(int i=0;i<4;i++){p.row_labels[i]=gtk_label_new(row_names[i]);gtk_box_pack_start(GTK_BOX(right),p.row_labels[i],FALSE,FALSE,0);p.rows[i]=number(1,4096,1,i+1);gtk_box_pack_start(GTK_BOX(right),p.rows[i],FALSE,FALSE,0);}
    g_signal_connect(p.facing,"changed",G_CALLBACK(path_facing_changed),&p);
    g_signal_connect(p.canvas,"draw",G_CALLBACK(path_canvas_draw),&p);g_signal_connect(p.canvas,"button-press-event",G_CALLBACK(path_click),&p);g_signal_connect(p.canvas,"motion-notify-event",G_CALLBACK(path_drag),&p);g_signal_connect(p.level,"changed",G_CALLBACK(path_level_changed),&p);g_signal_connect(p.grid,"value-changed",G_CALLBACK(path_repaint),&p);g_signal_connect(p.closed,"toggled",G_CALLBACK(path_repaint),&p);g_signal_connect(p.smooth,"toggled",G_CALLBACK(path_repaint),&p);g_signal_connect(p.x,"value-changed",G_CALLBACK(path_coordinate),&p);g_signal_connect(p.y,"value-changed",G_CALLBACK(path_coordinate),&p);g_signal_connect(gtk_tree_view_get_selection(GTK_TREE_VIEW(p.list)),"changed",G_CALLBACK(path_select),&p);
    if(existing){gchar *filename=g_strconcat(existing,".ini",NULL),*path=g_build_filename(a->project,"Resources","Paths",filename,NULL);GKeyFile *k=g_key_file_new();g_key_file_load_from_file(k,path,G_KEY_FILE_NONE,NULL);int facing=g_key_file_has_key(k,"Sprite","Facing",NULL)?g_key_file_get_integer(k,"Sprite","Facing",NULL):-1;gtk_combo_box_set_active(GTK_COMBO_BOX(p.facing),CLAMP(facing+1,0,4));gtk_spin_button_set_value(GTK_SPIN_BUTTON(p.offset),g_key_file_get_double(k,"Sprite","Offset",NULL));const char *rk[]={"Down row","Left row","Right row","Up row"};for(int r=0;r<4;r++)if(g_key_file_has_key(k,"Sprite",rk[r],NULL))gtk_spin_button_set_value(GTK_SPIN_BUTTON(p.rows[r]),MAX(1,g_key_file_get_integer(k,"Sprite",rk[r],NULL)));gchar *level=g_key_file_get_string(k,"Settings","Level",NULL);if(level)path_choose_level(p.level,level);g_free(level);gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(p.closed),g_key_file_get_boolean(k,"Settings","Closed",NULL));gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(p.smooth),g_key_file_get_boolean(k,"Settings","Smooth",NULL));int grid=g_key_file_get_integer(k,"Settings","Grid",NULL);if(grid>0)gtk_spin_button_set_value(GTK_SPIN_BUTTON(p.grid),grid);int count=CLAMP(g_key_file_get_integer(k,"Settings","Count",NULL),0,4096);for(int i=1;i<=count;i++){gchar section[32];g_snprintf(section,sizeof(section),"Point %d",i);RoutePoint q={g_key_file_get_double(k,section,"X",NULL),g_key_file_get_double(k,section,"Y",NULL)};g_array_append_val(p.points,q);}g_key_file_unref(k);g_free(path);g_free(filename);}
    else if(a->level_path){gchar *base=g_path_get_basename(a->level_path);if(g_str_has_suffix(base,".ini"))base[strlen(base)-4]=0;path_choose_level(p.level,base);g_free(base);}
    if(gtk_combo_box_get_active(GTK_COMBO_BOX(p.level))==0)gtk_combo_box_set_active(GTK_COMBO_BOX(p.level),1);
    path_level_changed(NULL,&p);path_points_refresh(&p);gtk_widget_show_all(p.dialog);path_facing_changed(NULL,&p);
    while(gtk_dialog_run(GTK_DIALOG(p.dialog))==GTK_RESPONSE_ACCEPT){
        const char *name=gtk_entry_get_text(GTK_ENTRY(p.name));gchar *level=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(p.level));
        gboolean valid=valid_name(name)&&level&&strcmp(level,"None")&&p.points->len>=2;gboolean distinct=FALSE;
        for(guint i=0;i<p.points->len;i++){RoutePoint q=g_array_index(p.points,RoutePoint,i);if(!isfinite(q.x)||!isfinite(q.y)||q.x<0||q.y<0||q.x>p.width||q.y>p.height)valid=FALSE;if(i){RoutePoint first=g_array_index(p.points,RoutePoint,0);if(q.x!=first.x||q.y!=first.y)distinct=TRUE;}}
        if(!valid||!distinct){g_free(level);error_dialog(a,"Choose a name, a Level and at least two distinct points within its bounds.");continue;}
        gchar *dir=g_build_filename(a->project,"Resources","Paths",NULL),*filename=g_strconcat(name,".ini",NULL),*path=g_build_filename(dir,filename,NULL);
        if(g_file_test(path,G_FILE_TEST_EXISTS)&&g_strcmp0(name,p.original)){error_dialog(a,"A Path with this name already exists.");g_free(dir);g_free(filename);g_free(path);g_free(level);continue;}
        GKeyFile *k=g_key_file_new();g_key_file_set_string(k,"Resource","Name",name);g_key_file_set_string(k,"Resource","Type","Path");g_key_file_set_string(k,"Settings","Level",level);g_key_file_set_integer(k,"Settings","Count",p.points->len);g_key_file_set_integer(k,"Settings","Grid",gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p.grid)));g_key_file_set_boolean(k,"Settings","Closed",gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p.closed)));g_key_file_set_boolean(k,"Settings","Smooth",gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(p.smooth)));
        g_key_file_set_integer(k,"Sprite","Facing",gtk_combo_box_get_active(GTK_COMBO_BOX(p.facing))-1);g_key_file_set_double(k,"Sprite","Offset",gtk_spin_button_get_value(GTK_SPIN_BUTTON(p.offset)));const char *rk[]={"Down row","Left row","Right row","Up row"};for(int r=0;r<4;r++)g_key_file_set_integer(k,"Sprite",rk[r],gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(p.rows[r])));
        for(guint i=0;i<p.points->len;i++){gchar section[32];g_snprintf(section,sizeof(section),"Point %u",i+1);RoutePoint q=g_array_index(p.points,RoutePoint,i);g_key_file_set_double(k,section,"X",q.x);g_key_file_set_double(k,section,"Y",q.y);}
        GError *error=NULL;gboolean saved=g_mkdir_with_parents(dir,0755)==0&&g_key_file_save_to_file(k,path,&error);g_key_file_unref(k);g_free(dir);g_free(filename);g_free(path);g_free(level);
        if(!saved){error_dialog(a,error?error->message:"Could not save Path.");g_clear_error(&error);continue;}status(a,"Path saved.");break;
    }
    gtk_widget_destroy(p.dialog);g_array_unref(p.points);g_free(p.original);refresh_resources(a);gtk_tree_view_expand_all(GTK_TREE_VIEW(a->tree));
}
static void path_editor_new(GtkWidget *widget,gpointer data){(void)widget;path_editor_open(data,NULL);}
#endif
