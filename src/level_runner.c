#include "game_settings.h"
#include <SDL3/SDL.h>
#include <X11/Xlib.h>
#include <box2d/box2d.h>
#include "collision_mask.h"
#include "collision_physics.h"
#include <SDL3/SDL_main.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <glib.h>
#include <gio/gio.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <float.h>

typedef struct { SDL_Texture *texture; float width,height; char *mode,*name; } Layer;
typedef struct { CollisionMask mask,original_mask; float applied_scale; int draggable; int collision,physics,facing,down_row,left_row,right_row,up_row,gap_y,sheet_y,sheet_h; float bounciness;gboolean circle;float facing_offset; SDL_Texture *texture; int frame_w,frame_h,start_x,start_y,gap,row,first,last; double fps; gboolean loop; } Player;
typedef struct { char *name; float x,y; gboolean scripted,destroyed; gchar *entity_request,*sprite_request,*active_sprite,*background_request,*active_background; double animation,animation_speed;gboolean has_animation_speed; GKeyFile *facing_settings; gchar *facing_path; float sprite_scale,physics_scale;float entity_depth,sprite_alpha;gboolean has_sprite_alpha;float heading,facing_heading; gboolean path_facing,has_facing; int selected_row,selected_first,selected_last,active_row,active_first,active_last; int facing_override; float old_x,old_y; b2BodyId body; Player sprite; } Spawn;
typedef struct {Spawn *spawn;guint index;} DrawEntry;
static int draw_entry_compare(const void *a,const void *b){const DrawEntry *x=a,*y=b;if(x->spawn->entity_depth>y->spawn->entity_depth)return -1;if(x->spawn->entity_depth<y->spawn->entity_depth)return 1;return (x->index>y->index)-(x->index<y->index);}
static b2ShapeId player_shape_create(b2BodyId body,const Player *p){
 b2ShapeDef sd=b2DefaultShapeDef();sd.isSensor=p->collision==2;sd.material.restitution=p->bounciness;
 const CollisionMask *m=&p->mask;
 if(p->circle && m->right-m->left==m->bottom-m->top){b2Circle circle={{(m->left+m->right)/200.0f,(m->top+m->bottom)/200.0f},(m->right-m->left)/200.0f};return b2CreateCircleShape(body,&sd,&circle);}
 b2Polygon polygon=mask_physics_polygon(m);return b2CreatePolygonShape(body,&sd,&polygon);
}
static void player_masks_free(Player *p){collision_mask_free(&p->mask);collision_mask_free(&p->original_mask);}
static void spawn_animation_tick(Spawn *s,double seconds){
 double rate=s->has_animation_speed?s->animation_speed:1;Player *p=&s->sprite;
 if(seconds<=0||!isfinite(seconds)||rate==0||!isfinite(p->fps)||p->fps<=0||p->last<p->first)return;
 double period=(p->last-p->first+1)/p->fps;if(!isfinite(period)||period<=0)return;
 double elapsed=s->animation+seconds*rate;
 s->animation=p->loop?fmod(elapsed,period):MIN(elapsed,period);
}
static void spawn_free(gpointer data) { Spawn *s=data; g_free(s->facing_path);if(s->facing_settings)g_key_file_unref(s->facing_settings); if(s->sprite.texture) SDL_DestroyTexture(s->sprite.texture); player_masks_free(&s->sprite); g_free(s->entity_request);g_free(s->sprite_request);g_free(s->active_sprite);g_free(s->background_request);g_free(s->active_background); g_free(s->name); g_free(s); }
/* A persistent C# host owns Entity instances; the native loop supplies input. */
static GPtrArray *collision_query_spawns;
static gboolean collision_query_floor;
static int collision_query_width,collision_query_height;
static gboolean place_free_native(GPtrArray *spawns,Spawn *self,float x,float y){
    for(guint i=0;i<spawns->len;i++){Spawn *other=g_ptr_array_index(spawns,i);if(!other->destroyed&&other!=self&&other->sprite.collision==1&&collision_masks_overlap(&self->sprite.mask,x,y,&other->sprite.mask,other->x,other->y))return FALSE;}
    CollisionMask *m=&self->sprite.mask;
    if(collision_query_floor && m->bits){int ox=(int)floorf(x),oy=(int)floorf(y);for(int py=MAX(m->top,collision_query_height-24-oy);py<MIN(m->bottom,collision_query_height-oy);py++)for(int px=MAX(m->left,-ox);px<MIN(m->right,collision_query_width-ox);px++)if(m->bits[py*m->width+px])return FALSE;}
    return TRUE;
}
#include "collision_commands.h"
static gchar *script_background_name;
static gboolean script_game_end;
static double script_rendered_fps;
static int script_level_speed=-1;
#include "gamepad_input.h"
#include "display_commands.h"
#include "window_commands.h"
#include "resource_commands.h"
static GSubprocess *script_process;
static GString *script_buffer;
static void stop_scripts(void) {
    if (script_process) { g_subprocess_force_exit(script_process); g_subprocess_wait(script_process,NULL,NULL); g_clear_object(&script_process); }
    collision_query_spawns=NULL;
    if (script_buffer) { g_string_free(script_buffer,TRUE); script_buffer=NULL; }
}
static gchar *script_line(GError **error) {
    gint64 deadline=g_get_monotonic_time()+10000000;
    while (TRUE) {
        char *newline=strchr(script_buffer->str,'\n');
        if (newline) {
            gsize n=(gsize)(newline-script_buffer->str);
            char *line=g_strndup(script_buffer->str,n); g_string_erase(script_buffer,0,n+1);
            if(g_str_has_prefix(line,"RESOURCE ")){gchar *answer=resource_answer(line);g_free(line);gboolean sent=g_output_stream_write_all(g_subprocess_get_stdin_pipe(script_process),answer,strlen(answer),NULL,NULL,error);g_free(answer);if(!sent)return NULL;continue;}
            if(g_str_has_prefix(line,"WINDOW ")){gchar *answer=window_answer(line);g_free(line);gboolean sent=g_output_stream_write_all(g_subprocess_get_stdin_pipe(script_process),answer,strlen(answer),NULL,NULL,error);g_free(answer);if(!sent)return NULL;continue;}
            if(g_str_has_prefix(line,"DISPLAY ")){gchar *answer=display_answer(line);g_free(line);gboolean sent=g_output_stream_write_all(g_subprocess_get_stdin_pipe(script_process),answer,strlen(answer),NULL,NULL,error);g_free(answer);if(!sent)return NULL;continue;}
            if(g_str_has_prefix(line,"QUERY ")){gchar *answer=collision_answer(line);g_free(line);gboolean sent=g_output_stream_write_all(g_subprocess_get_stdin_pipe(script_process),answer,strlen(answer),NULL,NULL,error);g_free(answer);if(!sent)return NULL;continue;}
            if(g_str_has_prefix(line,"PLACE ")){
                unsigned int index;double x,y;char extra;const char *answer="PLACE ERROR\n";
                if(sscanf(line,"PLACE %u %lf %lf%c",&index,&x,&y,&extra)==3 && isfinite(x)&&isfinite(y)&&fabs(x)<=100000000&&fabs(y)<=100000000 && collision_query_spawns && index<collision_query_spawns->len){Spawn *entity=g_ptr_array_index(collision_query_spawns,index);if(entity->sprite.mask.bits)answer=place_free_native(collision_query_spawns,entity,x,y)?"PLACE 1\n":"PLACE 0\n";}
                g_free(line);if(!g_output_stream_write_all(g_subprocess_get_stdin_pipe(script_process),answer,strlen(answer),NULL,NULL,error))return NULL;continue;
            }
            if (g_str_has_prefix(line,"ERROR ")) {
                gsize size=0; guchar *bytes=g_base64_decode(line+6,&size);
                char *message=g_strndup((char *)bytes,size);
                g_set_error(error,G_IO_ERROR,G_IO_ERROR_FAILED,"Entity script failed: %s",message);
                g_free(bytes); g_free(message); g_free(line); return NULL;
            }
            return line;
        }
        if (script_buffer->len>1048576 || g_get_monotonic_time()>deadline) {
            g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_TIMED_OUT,"Entity script did not respond within 10 seconds."); return NULL;
        }
        char bytes[4096]; GError *read_error=NULL;
        gssize n=g_pollable_input_stream_read_nonblocking(G_POLLABLE_INPUT_STREAM(g_subprocess_get_stdout_pipe(script_process)),bytes,sizeof(bytes),NULL,&read_error);
        if (n>0) g_string_append_len(script_buffer,bytes,n);
        else if (n==0) { g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_CLOSED,"The Entity script host stopped unexpectedly."); return NULL; }
        else if (g_error_matches(read_error,G_IO_ERROR,G_IO_ERROR_WOULD_BLOCK)) { g_clear_error(&read_error); g_usleep(1000); }
        else { g_propagate_error(error,read_error); return NULL; }
    }
}
static gboolean body_grounded(b2BodyId body) {
    int capacity=b2Body_GetContactCapacity(body);if(capacity<=0)return FALSE;
    b2ContactData *contacts=g_new(b2ContactData,capacity);int count=b2Body_GetContactData(body,contacts,capacity);gboolean grounded=FALSE;
    for(int i=0;i<count;i++){b2ContactData *c=&contacts[i];b2BodyId a=b2Shape_GetBody(c->shapeIdA);float support=c->manifold.normal.y*(B2_ID_EQUALS(a,body)?1:-1);if(c->manifold.pointCount>0 && support>.5f && !b2Shape_IsSensor(c->shapeIdA) && !b2Shape_IsSensor(c->shapeIdB)){grounded=TRUE;break;}}
    g_free(contacts);return grounded;
}
static gboolean script_frame(GPtrArray *spawns,double dt,gboolean reset,const char *events,GError **error) {
    if (!script_process) return TRUE;
    collision_query_spawns=spawns;
    char number[G_ASCII_DTOSTR_BUF_SIZE]; g_ascii_dtostr(number,sizeof(number),dt);
    GString *pose=g_string_new(events);if(SDL_WasInit(SDL_INIT_GAMEPAD))gamepad_snapshot(pose);char fps_text[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(fps_text,sizeof(fps_text),script_rendered_fps);g_string_append_printf(pose," T:%s",fps_text);gchar *encoded_background=g_base64_encode((const guchar*)(script_background_name?script_background_name:""),strlen(script_background_name?script_background_name:""));g_string_append_printf(pose," G:%s",encoded_background);g_free(encoded_background);
    for(guint i=0;i<spawns->len;i++) { Spawn *s=g_ptr_array_index(spawns,i); char px[G_ASCII_DTOSTR_BUF_SIZE],py[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(px,sizeof(px),s->x);g_ascii_dtostr(py,sizeof(py),s->y);g_string_append_printf(pose," P:%u:%s:%s",i,px,py);if(s->sprite.physics==2 && B2_IS_NON_NULL(s->body)){b2Vec2 v=b2Body_GetLinearVelocity(s->body);char vx[G_ASCII_DTOSTR_BUF_SIZE],vy[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(vx,sizeof(vx),v.x*100);g_ascii_dtostr(vy,sizeof(vy),v.y*100);g_string_append_printf(pose,":%s:%s:%d",vx,vy,body_grounded(s->body));} }
    char *request=g_strdup_printf("FRAME %s %d%s\n",number,reset ? 1 : 0,pose->str); g_string_free(pose,TRUE);
    gboolean ok=g_output_stream_write_all(g_subprocess_get_stdin_pipe(script_process),request,strlen(request),NULL,NULL,error); g_free(request);
    if (!ok) return FALSE;
    char *line=script_line(error); if (!line) return FALSE;
    char *expected=g_strdup_printf("STATE %u",spawns->len); ok=!strcmp(line,expected); g_free(expected); g_free(line);
    if (!ok) { g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Invalid Entity state response."); return FALSE; }
    for (guint i=0;i<spawns->len;i++) {
        line=script_line(error); if (!line) return FALSE;
        char *end=NULL; double x=g_ascii_strtod(line,&end),y=0;
        ok=end!=line && *end=='\t';
        if (ok) { char *start=end+1; y=g_ascii_strtod(start,&end); ok=end!=start && (*end==0 || *end=='\t') && isfinite(x) && isfinite(y) && fabs(x)<1e10 && fabs(y)<1e10; }
        gchar *sprite_request=NULL,*background_request=NULL;
        if(ok && *end=='\t') {
            gchar **names=g_strsplit(end+1,"\t",14);gsize length=0;
            guchar *decoded=g_base64_decode(names[0],&length);sprite_request=g_strndup((char*)decoded,length);g_free(decoded);
            if(!g_utf8_validate(sprite_request,-1,NULL) || strlen(sprite_request)!=length) ok=FALSE;
            if(names[1]) {decoded=g_base64_decode(names[1],&length);background_request=g_strndup((char*)decoded,length);g_free(decoded);if(!g_utf8_validate(background_request,-1,NULL) || strlen(background_request)!=length)ok=FALSE;}
            if(g_strv_length(names)>=5) {
                Spawn *state=g_ptr_array_index(spawns,i);char *end_angle=NULL;double angle=g_ascii_strtod(names[2],&end_angle);
                int override=atoi(names[4]);
                if(end_angle==names[2]||*end_angle||!isfinite(angle)||override< -1||override>3)ok=FALSE;
                else {state->heading=angle;state->path_facing=strcmp(names[3],"1")==0;state->facing_override=override;if(names[5]){gsize route_length=0;guchar *route=g_base64_decode(names[5],&route_length);gchar *route_name=g_strndup((char*)route,route_length);if(g_strcmp0(route_name,state->facing_path)){if(state->facing_settings)g_key_file_unref(state->facing_settings);state->facing_settings=NULL;}g_free(state->facing_path);state->facing_path=route_name;g_free(route);}}
            }
            if(g_strv_length(names)>=7){Spawn *state=g_ptr_array_index(spawns,i);int row,first,last;char extra;if(sscanf(names[6],"%d:%d:%d%c",&row,&first,&last,&extra)!=3 || row<0 || first<0 || last<first)ok=FALSE;else{state->selected_row=row;state->selected_first=first;state->selected_last=last;}}
            if(g_strv_length(names)>=8){Spawn *state=g_ptr_array_index(spawns,i);state->destroyed=strcmp(names[7],"1")==0;}
            if(g_strv_length(names)>=9){Spawn *state=g_ptr_array_index(spawns,i);gsize size;guchar *decoded_name=g_base64_decode(names[8],&size);g_free(state->entity_request);state->entity_request=g_strndup((char*)decoded_name,size);g_free(decoded_name);}
            if(g_strv_length(names)>=10){char *end_alpha;double alpha=g_ascii_strtod(names[9],&end_alpha);if(end_alpha==names[9]||*end_alpha||!isfinite(alpha)||alpha<0||alpha>1)ok=FALSE;else{Spawn *state=g_ptr_array_index(spawns,i);state->sprite_alpha=(float)alpha;state->has_sprite_alpha=TRUE;}}
            if(g_strv_length(names)>=11){char *end_depth;double depth=g_ascii_strtod(names[10],&end_depth);if(end_depth==names[10]||*end_depth||!isfinite(depth)||fabs(depth)>FLT_MAX)ok=FALSE;else{Spawn *state=g_ptr_array_index(spawns,i);state->entity_depth=(float)depth;}}
            if(g_strv_length(names)>=12){char *end_scale;double scale=g_ascii_strtod(names[11],&end_scale);if(end_scale==names[11]||*end_scale||!isfinite(scale)||scale<.05||scale>FLT_MAX)ok=FALSE;else{Spawn *state=g_ptr_array_index(spawns,i);state->sprite_scale=(float)scale;}}
            if(g_strv_length(names)>=13){char *end_scale;double scale=g_ascii_strtod(names[12],&end_scale);if(end_scale==names[12]||*end_scale||!isfinite(scale)||scale<.05||scale>FLT_MAX)ok=FALSE;else{Spawn *state=g_ptr_array_index(spawns,i);state->physics_scale=(float)scale;}}
            if(g_strv_length(names)>=14){char *end_speed;double speed=g_ascii_strtod(names[13],&end_speed);if(end_speed==names[13]||*end_speed||!isfinite(speed)||speed<0||speed>FLT_MAX)ok=FALSE;else{Spawn *state=g_ptr_array_index(spawns,i);state->animation_speed=speed;state->has_animation_speed=TRUE;}}
            g_strfreev(names);
        }
        g_free(line);
        if (!ok) {g_free(sprite_request);g_free(background_request);g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Entity script returned invalid state.");return FALSE;}
        Spawn *spawn=g_ptr_array_index(spawns,i);
        g_free(spawn->sprite_request);spawn->sprite_request=sprite_request;
        g_free(spawn->background_request);spawn->background_request=background_request;
        if (spawn->scripted) { spawn->x=(float)x; spawn->y=(float)y; }
    }
    line=script_line(error); if (!line) return FALSE;
    if(g_str_has_prefix(line,"CLOCK ")){char *end=NULL;long value=strtol(line+6,&end,10);if(!end||*end||value<0||value>1000){g_free(line);g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Invalid levelSpeed response.");return FALSE;}script_level_speed=(int)value;g_free(line);line=script_line(error);if(!line)return FALSE;}
    if(g_str_has_prefix(line,"END ")){script_game_end=!strcmp(line,"END 1");g_free(line);line=script_line(error);if(!line)return FALSE;}
    ok=!strcmp(line,"READY"); g_free(line);
    if (!ok) g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Missing Entity frame terminator.");
    return ok;
}
static gchar *level_class_name(const char *name) {
    GString *s=g_string_new("Level_");
    for (const char *p=name;*p;p=g_utf8_next_char(p)) { gunichar c=g_utf8_get_char(p); if(c<128 && g_ascii_isalnum((gchar)c)) g_string_append_c(s,(gchar)c); else g_string_append_printf(s,"_u%04X_",c); }
    return g_string_free(s,FALSE);
}
static gboolean run_command(char **argv,char **output,GError **error) {
    gchar *out=NULL,*err=NULL; int status=0;
    gboolean started=g_spawn_sync(NULL,argv,NULL,G_SPAWN_DEFAULT,NULL,NULL,&out,&err,&status,error);
    if (started && !g_spawn_check_wait_status(status,NULL)) {
        g_set_error(error,G_IO_ERROR,G_IO_ERROR_FAILED,"%s",(err && *err) ? err : (out && *out) ? out : "The Level script failed."); started=FALSE;
    }
    if (output && started) *output=g_steal_pointer(&out);
    g_free(out); g_free(err); return started;
}
#include "event_source.h"
static gboolean level_creation_requests(const char *project,const char *name,GPtrArray *spawns,gboolean *has_script,GError **error) {
    if (!event_sources_generate(project,error)) return FALSE;
    gchar *file=g_strconcat(name,".cs",NULL), *script=g_build_filename(project,"Scripts","Levels",file,NULL);
    *has_script=g_file_test(script,G_FILE_TEST_IS_REGULAR); g_free(script); g_free(file);
    if (!*has_script) return TRUE;
    gchar *csproj=g_build_filename(project,"Game.csproj",NULL), *outdir=g_build_filename(project,"bin","BlastGFXPreview",NULL);
    gchar *assembly=g_build_filename(outdir,"Game.dll",NULL), *class_name=level_class_name(name), *output=NULL;
    char *build[]={BlastGFX_DOTNET,"build",csproj,"--nologo","--output",outdir,NULL};
    gboolean ok=run_command(build,NULL,error);
    gchar *host=g_build_filename(outdir,"LevelHost.dll",NULL);
    if(ok){char *build_host[]={BlastGFX_DOTNET,"build",BlastGFX_HOST_PROJECT,"--nologo","--no-incremental","--output",outdir,NULL};ok=run_command(build_host,NULL,error);}
    if (ok) {
        script_process=g_subprocess_new(G_SUBPROCESS_FLAGS_STDIN_PIPE|G_SUBPROCESS_FLAGS_STDOUT_PIPE,error,BlastGFX_DOTNET,host,assembly,class_name,"--live",project,name,NULL);
        ok=script_process!=NULL; script_buffer=g_string_new(NULL);
    }
    while (ok) {
        char *line=script_line(error);
        if (!line) { ok=FALSE; break; }
        if (!strcmp(line,"READY")) { g_free(line); break; }
        gchar **fields=g_strsplit(line,"\t",-1); g_free(line); gsize bytes=0;
        if (g_strv_length(fields)!=4) { g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Invalid response from Level script."); ok=FALSE; g_strfreev(fields); break; }
        guchar *decoded=g_base64_decode(fields[0],&bytes); gchar *entity=g_strndup((char *)decoded,bytes); g_free(decoded);
        char *endx=NULL,*endy=NULL; double x=g_ascii_strtod(fields[1],&endx),y=g_ascii_strtod(fields[2],&endy);
        if (!bytes || !g_utf8_validate(entity,-1,NULL) || !endx || endx==fields[1] || *endx || !endy || endy==fields[2] || *endy || !isfinite(x) || !isfinite(y) || fabs(x)>10000000 || fabs(y)>10000000 || (strcmp(fields[3],"0") && strcmp(fields[3],"1"))) {
            g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Invalid Entity or position in Level script."); g_free(entity); g_strfreev(fields); ok=FALSE; break;
        }
        Spawn *spawn=g_new0(Spawn,1); spawn->facing_override=-1;spawn->name=entity; spawn->x=(float)x; spawn->y=(float)y; spawn->scripted=!strcmp(fields[3],"1"); g_ptr_array_add(spawns,spawn); g_strfreev(fields);
    }
    g_free(host);g_free(output); g_free(class_name); g_free(assembly); g_free(outdir); g_free(csproj); return ok;
}
static GKeyFile *resource_file(const char *project,const char *group,const char *name) {
    if (!name || !*name || !strcmp(name,"None") || name[0]=='.' || strchr(name,'/') || strchr(name,'\\')) return NULL;
    char *filename=g_strconcat(name,".ini",NULL), *path=g_build_filename(project,"Resources",group,filename,NULL);
    GKeyFile *file=g_key_file_new();
    if (!g_key_file_load_from_file(file,path,G_KEY_FILE_NONE,NULL)) { g_key_file_unref(file); file=NULL; }
    g_free(path); g_free(filename); return file;
}
static int fail(const char *message) {
    fprintf(stderr,"BlastGFX: %s\n",message);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"BlastGFX Level",message,NULL);
    return 1;
}
static SDL_Texture *load_image(SDL_Renderer *renderer,const char *path,int *w,int *h) {
    GError *error=NULL; GdkPixbuf *pix=gdk_pixbuf_new_from_file(path,&error);
    if (!pix) { fprintf(stderr,"Image could not be loaded: %s\n",error ? error->message : path); g_clear_error(&error); return NULL; }
    *w=gdk_pixbuf_get_width(pix); *h=gdk_pixbuf_get_height(pix);
    SDL_PixelFormat format=gdk_pixbuf_get_has_alpha(pix) ? SDL_PIXELFORMAT_RGBA32 : SDL_PIXELFORMAT_RGB24;
    SDL_Surface *surface=SDL_CreateSurfaceFrom(*w,*h,format,gdk_pixbuf_get_pixels(pix),gdk_pixbuf_get_rowstride(pix));
    SDL_Texture *texture=surface ? SDL_CreateTextureFromSurface(renderer,surface) : NULL;
    if (surface) SDL_DestroySurface(surface);
    g_object_unref(pix);
    if (texture) SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);
    return texture;
}
static Player load_player_sprite_selected(SDL_Renderer *renderer,const char *project,const char *selected_name,const char *override_sprite,int selected_row,int selected_first,int selected_last) {
    Player p={0}; char *entity_name=g_strdup(selected_name);
    if (!entity_name || !*entity_name || !strcmp(entity_name,"None")) { g_free(entity_name); return p; }
    GKeyFile *entity=resource_file(project,"Entities",entity_name);
    if(entity) {
        char *c=g_key_file_get_string(entity,"Settings","Collision",NULL),*ph=g_key_file_get_string(entity,"Settings","Physics",NULL);
        p.collision=g_strcmp0(c,"Solid")==0 ? 1 : g_strcmp0(c,"Trigger")==0 ? 2 : 0;
        double bounce=g_key_file_get_double(entity,"Settings","Bounciness",NULL);p.bounciness=isfinite(bounce)?CLAMP(bounce,0,1):0;
        gchar *mask_kind=g_key_file_get_string(entity,"Settings","Collision mask",NULL);p.circle=g_strcmp0(mask_kind,"Ellipse")==0;g_free(mask_kind);
        p.draggable=g_key_file_get_boolean(entity,"Settings","Mouse draggable",NULL);
        p.physics=g_strcmp0(ph,"Dynamic")==0 ? 2 : g_strcmp0(ph,"Static")==0 ? 1 : 0;
        gchar *facing=g_key_file_get_string(entity,"Settings","Path facing",NULL);
        p.facing=g_strcmp0(facing,"Rotate")==0?1:g_strcmp0(facing,"Walking rows")==0?2:0;g_free(facing);
        p.down_row=MAX(1,g_key_file_get_integer(entity,"Settings","Down row",NULL));p.left_row=MAX(1,g_key_file_get_integer(entity,"Settings","Left row",NULL));p.right_row=MAX(1,g_key_file_get_integer(entity,"Settings","Right row",NULL));p.up_row=MAX(1,g_key_file_get_integer(entity,"Settings","Up row",NULL));
        if(!g_key_file_has_key(entity,"Settings","Left row",NULL))p.left_row=2;if(!g_key_file_has_key(entity,"Settings","Right row",NULL))p.right_row=3;if(!g_key_file_has_key(entity,"Settings","Up row",NULL))p.up_row=4;
        p.facing_offset=g_key_file_get_double(entity,"Settings","Facing offset (degrees)",NULL);
        if(!isfinite(p.facing_offset))p.facing_offset=0;
        g_free(c);g_free(ph);
    }
    char *sprite_name=override_sprite ? g_strdup(override_sprite) : entity ? g_key_file_get_string(entity,"Settings","Sprite",NULL) : NULL;
    GKeyFile *sprite=resource_file(project,"Sprites",sprite_name);
    if (sprite) {
        char *image=g_key_file_get_string(sprite,"Settings","Image or sprite sheet",NULL);
        if (image && *image) {
            char *path=g_path_is_absolute(image) ? g_strdup(image) : g_build_filename(project,image,NULL);
            int iw=0,ih=0; p.texture=load_image(renderer,path,&iw,&ih);
            p.frame_w=g_key_file_get_integer(sprite,"Settings","Frame width (pixels)",NULL);
            p.frame_h=g_key_file_get_integer(sprite,"Settings","Frame height (pixels)",NULL);
            p.start_x=g_key_file_get_integer(sprite,"Settings","Start X (pixels)",NULL);
            p.start_y=g_key_file_get_integer(sprite,"Settings","Start Y (pixels)",NULL);
            p.gap=g_key_file_get_integer(sprite,"Settings","Horizontal gap (pixels)",NULL);
            int gap_y=g_key_file_get_integer(sprite,"Settings","Vertical gap (pixels)",NULL);p.gap_y=gap_y;p.sheet_y=p.start_y;p.sheet_h=ih;
            int row=g_key_file_get_integer(sprite,"Settings","Row (starts at 1)",NULL);
            p.row=MAX(row,1); p.first=MAX(g_key_file_get_integer(sprite,"Settings","First column",NULL),1);
            p.last=g_key_file_get_integer(sprite,"Settings","Last column (0 for last)",NULL);
            if(selected_row>0){p.row=selected_row;p.first=selected_first;p.last=selected_last;}
            p.fps=g_key_file_get_double(sprite,"Settings","Speed (frames / sec)",NULL);
            p.loop=g_key_file_get_boolean(sprite,"Settings","Loop",NULL);
            if (p.frame_w<=0 || p.frame_h<=0 || p.start_x<0 || p.start_y<0 || p.gap<0 || gap_y<0 || (long long)p.start_y+(long long)(p.row-1)*(p.frame_h+gap_y)+p.frame_h>ih) { if(p.texture) SDL_DestroyTexture(p.texture); p.texture=NULL; }
            else {
                p.start_y+=(p.row-1)*(p.frame_h+gap_y);
                int cols=(iw-p.start_x+p.gap)/(p.frame_w+p.gap);
                if (p.last==0) p.last=cols;
                if (p.first>cols || p.last<p.first || p.last>cols) { if(p.texture) SDL_DestroyTexture(p.texture); p.texture=NULL; }
            }
            if(p.texture) {
                GdkPixbuf *mask_image=gdk_pixbuf_new_from_file(path,NULL);
                char *mode=g_key_file_get_string(entity,"Settings","Collision mask",NULL);
                p.mask=collision_mask_build_config(mask_image,p.start_x+(p.first-1)*(p.frame_w+p.gap),p.start_y,p.frame_w,p.frame_h,entity);
                g_free(mode); if(mask_image) g_object_unref(mask_image);
            }
            g_free(path);
        }
        g_free(image); g_key_file_unref(sprite);
    }
    if (!p.texture && !override_sprite) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,"BlastGFX Level","The selected player or sprite could not be loaded. Check the Player and Sprite settings.",NULL);
    if(entity) g_key_file_unref(entity); g_free(entity_name); g_free(sprite_name); return p;
}
static Player load_player_sprite(SDL_Renderer *renderer,const char *project,const char *name,const char *override_sprite){return load_player_sprite_selected(renderer,project,name,override_sprite,0,0,0);}
static Player load_player(SDL_Renderer *renderer,const char *project,const char *selected_name) { return load_player_sprite(renderer,project,selected_name,NULL); }
static void apply_entity_change(SDL_Renderer *renderer,const char *project,b2WorldId world,Spawn *s){
    if(!s->entity_request||!strcmp(s->entity_request,s->name))return;
    Player next=load_player(renderer,project,s->entity_request);b2Vec2 velocity={0};if(B2_IS_NON_NULL(s->body)){velocity=b2Body_GetLinearVelocity(s->body);b2DestroyBody(s->body);s->body=b2_nullBodyId;}
    if(s->sprite.texture)SDL_DestroyTexture(s->sprite.texture);player_masks_free(&s->sprite);s->sprite=next;g_free(s->name);s->name=g_strdup(s->entity_request);g_clear_pointer(&s->active_sprite,g_free);s->active_row=s->active_first=s->active_last=0;s->animation=0;s->has_facing=FALSE;
    if(next.physics && next.mask.bits&&next.mask.right>next.mask.left){b2BodyDef bd=b2DefaultBodyDef();bd.type=next.physics==2?b2_dynamicBody:b2_staticBody;bd.fixedRotation=true;bd.isBullet=next.physics==2;bd.position=(b2Vec2){s->x/100,s->y/100};bd.linearVelocity=velocity;s->body=b2CreateBody(world,&bd);player_shape_create(s->body,&s->sprite);}
}
static void apply_sprite_change(SDL_Renderer *renderer,const char *project,b2WorldId world,Spawn *s) {
    if(!s->sprite_request || !*s->sprite_request || (g_strcmp0(s->sprite_request,s->active_sprite)==0 && s->selected_row==s->active_row && s->selected_first==s->active_first && s->selected_last==s->active_last)) return;
    g_free(s->active_sprite);s->active_sprite=g_strdup(s->sprite_request);
    s->active_row=s->selected_row;s->active_first=s->selected_first;s->active_last=s->selected_last;
    Player next=load_player_sprite_selected(renderer,project,s->name,s->sprite_request,s->selected_row,s->selected_first,s->selected_last);
    if(!next.texture) {collision_mask_free(&next.mask);fprintf(stderr,"Sprite: unavailable Sprite resource '%s'\n",s->sprite_request);return;}
    if(s->sprite.texture)SDL_DestroyTexture(s->sprite.texture);player_masks_free(&s->sprite);s->sprite=next;s->animation=0;
    if(B2_IS_NON_NULL(s->body)) {
        b2Vec2 velocity=b2Body_GetLinearVelocity(s->body);b2DestroyBody(s->body);s->body=b2_nullBodyId;
        if(next.mask.bits && next.mask.right>next.mask.left) {
            b2BodyDef bd=b2DefaultBodyDef();bd.type=next.physics==2 ? b2_dynamicBody : b2_staticBody;bd.fixedRotation=true;bd.isBullet=next.physics==2;bd.position=(b2Vec2){s->x/100,s->y/100};bd.linearVelocity=velocity;
            s->body=b2CreateBody(world,&bd);player_shape_create(s->body,&s->sprite);
        }
    }
}
static gboolean apply_sprite_scale(b2WorldId world,Spawn *s){
 (void)world;Player *p=&s->sprite;float scale=s->physics_scale>0?s->physics_scale:1;
 if(p->applied_scale==scale)return TRUE;
 if(scale==1&&!p->original_mask.bits){p->applied_scale=1;return TRUE;}
 if(!p->mask.bits){p->applied_scale=scale;return TRUE;}
 const CollisionMask *source=p->original_mask.bits?&p->original_mask:&p->mask;
 CollisionMask next=collision_mask_scaled(source,scale);if(!next.bits)return FALSE;
 if(!p->original_mask.bits){p->original_mask=p->mask;p->mask=(CollisionMask){0};}else collision_mask_free(&p->mask);
 p->mask=next;p->applied_scale=scale;
 if(B2_IS_NON_NULL(s->body)){
 b2Vec2 velocity=b2Body_GetLinearVelocity(s->body);int count=b2Body_GetShapeCount(s->body);b2ShapeId *shapes=g_new(b2ShapeId,count);count=b2Body_GetShapes(s->body,shapes,count);for(int i=0;i<count;i++)b2DestroyShape(shapes[i],true);g_free(shapes);
 if(next.right>next.left){player_shape_create(s->body,p);}b2Body_SetLinearVelocity(s->body,velocity);}
 return TRUE;
}
static void apply_background_change(SDL_Renderer *renderer,const char *project,Spawn *s,Layer **layers,int *loaded) {
    if(!s->background_request || !*s->background_request || g_strcmp0(s->background_request,s->active_background)==0) return;
    g_free(s->active_background);s->active_background=g_strdup(s->background_request);
    GKeyFile *file=resource_file(project,"Backgrounds",s->background_request);
    if(!file) {fprintf(stderr,"ChangeBackground: unavailable Background '%s'\n",s->background_request);return;}
    char *image=g_key_file_get_string(file,"Settings","Image",NULL);char *path=image ? (g_path_is_absolute(image) ? g_strdup(image) : g_build_filename(project,image,NULL)) : NULL;
    int iw=0,ih=0;SDL_Texture *texture=path ? load_image(renderer,path,&iw,&ih) : NULL;g_free(path);g_free(image);
    if(texture) {
        double transparency=CLAMP(g_key_file_get_double(file,"Settings","Transparency (%)",NULL),0,100);
        SDL_SetTextureAlphaModFloat(texture,(float)(1-transparency/100));
        for(int i=0;i<*loaded;i++){SDL_DestroyTexture((*layers)[i].texture);g_free((*layers)[i].mode);g_free((*layers)[i].name);}g_free(*layers);
        g_free(script_background_name);script_background_name=g_strdup(s->background_request);
        *layers=g_new0(Layer,1);(*layers)[0]=(Layer){texture,(float)iw,(float)ih,g_key_file_get_string(file,"Settings","Display",NULL),g_strdup(s->background_request)};*loaded=1;
    } else fprintf(stderr,"ChangeBackground: image unavailable for '%s'\n",s->background_request);
    g_key_file_unref(file);
}
static gboolean blocked_by_solid(GPtrArray *spawns,Spawn *s,float x,float y) {
    for(guint i=0;i<spawns->len;i++) { Spawn *other=g_ptr_array_index(spawns,i);
        if(!other->destroyed && other!=s && other->sprite.collision==1 && collision_masks_overlap(&s->sprite.mask,x,y,&other->sprite.mask,other->x,other->y)) return TRUE;
    }
    return FALSE;
}
static void resolve_regular(GPtrArray *spawns,Spawn *s) {
    if(s->sprite.physics || s->sprite.collision!=1) return;
    float dx=s->x-s->old_x,dy=s->y-s->old_y;s->x=s->old_x;s->y=s->old_y;
    int steps=(int)MIN(2048.0,MAX(1.0,ceil(MAX(fabs((double)dx),fabs((double)dy)))));
    for(int j=0;j<steps;j++) {
        float x=s->x+dx/steps,y=s->y+dy/steps;
        if(!blocked_by_solid(spawns,s,x,s->y)) s->x=x;
        if(!blocked_by_solid(spawns,s,s->x,y)) s->y=y;
    }
}
int main(int argc,char **argv) {
    atexit(stop_scripts);
    gboolean embedded=argc==5 && strcmp(argv[3],"--embed")==0;
    if (argc!=3 && !embedded) return fail("Choose a saved Level in the editor before pressing Run.");
    resource_project=argv[1];
    const char *project=argv[1],*level_path=argv[2]; GError *error=NULL;
    GKeyFile *level=g_key_file_new();
    if (!g_key_file_load_from_file(level,level_path,G_KEY_FILE_NONE,&error)) { char *msg=g_strdup_printf("Could not read the level: %s",error->message); int rc=fail(msg); g_free(msg); g_clear_error(&error); g_key_file_unref(level); return rc; }
    int width=g_key_file_get_integer(level,"Settings","Width (pixels)",NULL),height=g_key_file_get_integer(level,"Settings","Height (pixels)",NULL);
    gboolean parallax=g_key_file_get_boolean(level,"Settings","Parallax",NULL);
    gboolean physics_floor=g_key_file_get_boolean(level,"Settings","Physics floor",NULL);
    collision_query_floor=physics_floor;collision_query_width=width;collision_query_height=height;
    double speed_x=g_key_file_get_double(level,"Settings","Horizontal speed (pixels/sec)",NULL);
    double speed_y=g_key_file_get_double(level,"Settings","Vertical speed (pixels/sec)",NULL);
    if (!isfinite(speed_x)) speed_x=0;
    if (!isfinite(speed_y)) speed_y=0;
    if (width<1 || height<1 || width>32768 || height>32768) { g_key_file_unref(level); return fail("The saved level dimensions are invalid."); }
    if (!SDL_SetHint(SDL_HINT_GPU_DRIVER,"vulkan") || !SDL_Init(SDL_INIT_VIDEO)) { g_key_file_unref(level); return fail(SDL_GetError()); }
    if(!SDL_InitSubSystem(SDL_INIT_GAMEPAD))fprintf(stderr,"Gamepad detection unavailable: %s\n",SDL_GetError());
    char *name=g_key_file_get_string(level,"Resource","Name",NULL);
    if (!name || !*name || !g_utf8_validate(name,-1,NULL) || strchr(name,'/') || strchr(name,'\\') || name[0]=='.') { g_free(name); g_key_file_unref(level); SDL_Quit(); return fail("The Level name is invalid."); }
    GPtrArray *spawns=g_ptr_array_new_with_free_func(spawn_free); gboolean has_script=FALSE;
    if (!level_creation_requests(project,name,spawns,&has_script,&error)) {
        int rc=fail(error ? error->message : "Could not run Level creation code."); g_clear_error(&error); g_ptr_array_unref(spawns); g_free(name); g_key_file_unref(level); SDL_Quit(); return rc;
    }
    if (!has_script) {
        gchar *selected=g_key_file_get_string(level,"Settings","Player",NULL);
        if (selected && *selected && strcmp(selected,"None")!=0) { Spawn *spawn=g_new0(Spawn,1); spawn->facing_override=-1;spawn->name=selected; spawn->x=(width-64)/2.0f; spawn->y=height*0.65f; g_ptr_array_add(spawns,spawn); }
        else g_free(selected);
    }
    GameSettings settings=game_settings_load(project);
    char *title=g_strdup(settings.title); g_free(settings.title);
    SDL_WindowFlags flags=(settings.resizable ? SDL_WINDOW_RESIZABLE : 0) | (settings.fullscreen ? SDL_WINDOW_FULLSCREEN : 0);
    Window embed_parent=0;
    if(embedded) {
        gchar *end=NULL; embed_parent=(Window)g_ascii_strtoull(argv[4],&end,10);
        if(!embed_parent || !end || *end) { g_free(title); g_free(name); g_key_file_unref(level); g_ptr_array_unref(spawns); SDL_Quit(); return fail("Invalid editor preview surface."); }
    }
    SDL_Window *window=SDL_CreateWindow(title,settings.width,settings.height,embedded ? SDL_WINDOW_HIDDEN|SDL_WINDOW_BORDERLESS : flags);
    g_free(title); g_free(name);
    if (!window) { g_ptr_array_unref(spawns); g_key_file_unref(level); int rc=fail(SDL_GetError()); SDL_Quit(); return rc; }
    display_attach(window,embedded);
    Display *embed_display=NULL; Window embed_child=0;
    if(embedded) {
        SDL_PropertiesID props=SDL_GetWindowProperties(window);
        embed_display=SDL_GetPointerProperty(props,SDL_PROP_WINDOW_X11_DISPLAY_POINTER,NULL);
        embed_child=(Window)SDL_GetNumberProperty(props,SDL_PROP_WINDOW_X11_WINDOW_NUMBER,0);
        if(!embed_display || !embed_child) { SDL_DestroyWindow(window); SDL_Quit(); return fail("Embedded preview requires X11/XWayland."); }
        XReparentWindow(embed_display,embed_child,embed_parent,0,0);
        XWindowAttributes attr; XGetWindowAttributes(embed_display,embed_parent,&attr);
        SDL_SetWindowSize(window,MAX(1,attr.width),MAX(1,attr.height));
        SDL_ShowWindow(window); XMoveWindow(embed_display,embed_child,0,0); XFlush(embed_display);
    }
    SDL_Renderer *renderer=SDL_CreateRenderer(window,"gpu");
    if (!renderer) { g_ptr_array_unref(spawns); g_key_file_unref(level); int rc=fail(SDL_GetError()); SDL_DestroyWindow(window); SDL_Quit(); return rc; }
    SDL_GPUDevice *device=SDL_GetPointerProperty(SDL_GetRendererProperties(renderer),SDL_PROP_RENDERER_GPU_DEVICE_POINTER,NULL);
    const char *driver=device ? SDL_GetGPUDeviceDriver(device) : NULL;
    if (!driver || strcmp(driver,"vulkan")!=0) { int rc=fail("The Vulkan renderer could not be started on this computer."); g_ptr_array_unref(spawns); g_key_file_unref(level); SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return rc; }
    window_renderer=renderer;window_level_width=width;window_level_height=height;
    fprintf(stderr,"BlastGFX Level renderer: Vulkan\n");
    SDL_SetRenderLogicalPresentation(renderer,width,height,(settings.scaling==1 ? SDL_LOGICAL_PRESENTATION_STRETCH : settings.scaling==2 ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE : SDL_LOGICAL_PRESENTATION_LETTERBOX));
    SDL_SetRenderVSync(renderer,settings.vsync ? 1 : 0);
    int count=CLAMP(g_key_file_get_integer(level,"Backgrounds","Count",NULL),0,1000);
    Layer *layers=g_new0(Layer,count); int loaded=0; gboolean missing=FALSE;
    for (int i=1;i<=count;i++) {
        char *section=g_strdup_printf("Background %d",i), *bgname=g_key_file_get_string(level,section,"Name",NULL); g_free(section);
        if (!bgname || !*bgname || strcmp(bgname,"None")==0) { g_free(bgname); continue; }
        if (strchr(bgname,'/') || strchr(bgname,'\\') || bgname[0]=='.') { missing=TRUE; g_free(bgname); continue; }
        char *filename=g_strconcat(bgname,".ini",NULL),*bgpath=g_build_filename(project,"Resources","Backgrounds",filename,NULL);
        GKeyFile *bg=g_key_file_new();
        if (g_key_file_load_from_file(bg,bgpath,G_KEY_FILE_NONE,NULL)) {
            char *image=g_key_file_get_string(bg,"Settings","Image",NULL);
            if (image && *image) {
                char *path=g_path_is_absolute(image) ? g_strdup(image) : g_build_filename(project,image,NULL);
                int iw=0,ih=0; SDL_Texture *texture=load_image(renderer,path,&iw,&ih);
                if (texture) {
                    double transparency=CLAMP(g_key_file_get_double(bg,"Settings","Transparency (%)",NULL),0.0,100.0);
                    SDL_SetTextureAlphaModFloat(texture,(float)(1.0-transparency/100.0));
                    if(loaded==0){g_free(script_background_name);script_background_name=g_strdup(bgname);}
                    layers[loaded++]=(Layer){texture,(float)iw,(float)ih,g_key_file_get_string(bg,"Settings","Display",NULL),g_strdup(bgname)};
                } else missing=TRUE;
                g_free(path);
            } else missing=TRUE;
            g_free(image);
        } else missing=TRUE;
        g_key_file_unref(bg); g_free(bgpath); g_free(filename); g_free(bgname);
    }
    for (guint i=0;i<spawns->len;i++) { Spawn *s=g_ptr_array_index(spawns,i); s->sprite=load_player(renderer,project,s->name); fprintf(stderr,"CreateEntity: %s at %.2f, %.2f%s\n",s->name,s->x,s->y,s->sprite.texture ? "" : " (sprite unavailable)"); }
    b2WorldDef physics_def=b2DefaultWorldDef();physics_def.gravity=(b2Vec2){0,9.81f};
    b2WorldId physics_world=b2CreateWorld(&physics_def);
    for(guint i=0;i<spawns->len;i++) {
        Spawn *s=g_ptr_array_index(spawns,i); CollisionMask *m=&s->sprite.mask;
        if(!s->sprite.physics || !m->bits || m->right<=m->left) continue;
        b2BodyDef bd=b2DefaultBodyDef();bd.type=s->sprite.physics==2 ? b2_dynamicBody : b2_staticBody;bd.fixedRotation=true;bd.isBullet=s->sprite.physics==2;bd.position=(b2Vec2){s->x/100,s->y/100};
        s->body=b2CreateBody(physics_world,&bd);player_shape_create(s->body,&s->sprite);
    }
    if(physics_floor) {
        b2BodyDef bd=b2DefaultBodyDef();bd.position=(b2Vec2){width/200.0f,(height-12)/100.0f};
        b2BodyId floor=b2CreateBody(physics_world,&bd);b2Polygon shape=b2MakeBox(width/200.0f,.12f);b2ShapeDef sd=b2DefaultShapeDef();b2CreatePolygonShape(floor,&sd,&shape);
    }
    b2BodyDef mouse_anchor_def=b2DefaultBodyDef();b2BodyId mouse_anchor=b2CreateBody(physics_world,&mouse_anchor_def);b2JointId mouse_joint=b2_nullJointId;
    double physics_accumulator=0;
    Spawn *controlled=spawns->len ? g_ptr_array_index(spawns,0) : NULL;
    g_key_file_unref(level);
    if (missing) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING,"BlastGFX Level","Some background images could not be loaded. Check the saved Backgrounds.",window);
    gboolean running=TRUE; Uint64 started=SDL_GetTicks(), previous=started; double player_x=0, animation=0;
    double initial_player_x=controlled ? controlled->x : 0;
    gboolean focused=TRUE; int result=0;Uint64 fps_sample_start=SDL_GetTicksNS();unsigned int rendered_frames=0;
    while (running) {
        Uint64 frame_started=SDL_GetTicksNS();
        if(embedded) {
            XMoveWindow(embed_display,embed_child,0,0);
            XWindowAttributes attr; XGetWindowAttributes(embed_display,embed_parent,&attr);
            int ww,hh; SDL_GetWindowSize(window,&ww,&hh);
            if(attr.width!=ww || attr.height!=hh) SDL_SetWindowSize(window,MAX(1,attr.width),MAX(1,attr.height));
        }
        SDL_SetRenderLogicalPresentation(renderer,width,height,(settings.scaling==1 ? SDL_LOGICAL_PRESENTATION_STRETCH : settings.scaling==2 ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE : SDL_LOGICAL_PRESENTATION_LETTERBOX));
        GString *key_events=g_string_new(NULL); gboolean reset_keys=FALSE;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) running=FALSE;
            if (event.type==SDL_EVENT_WINDOW_FOCUS_LOST || event.type==SDL_EVENT_WINDOW_FOCUS_GAINED) {
                if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST && B2_IS_NON_NULL(mouse_joint)){if(b2Joint_IsValid(mouse_joint))b2DestroyJoint(mouse_joint);mouse_joint=b2_nullJointId;SDL_CaptureMouse(false);}
                focused=event.type==SDL_EVENT_WINDOW_FOCUS_GAINED; if(!focused){reset_keys=TRUE;g_string_truncate(key_events,0);}
            }
            if(focused&&(event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN||event.type==SDL_EVENT_GAMEPAD_BUTTON_UP)){char stamp[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(stamp,sizeof(stamp),event.gbutton.timestamp/1000000000.0);g_string_append_printf(key_events," GB:%u:%d:%d:%s",event.gbutton.which,event.gbutton.button,event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN,stamp);}
            if (focused && (event.type==SDL_EVENT_KEY_DOWN || event.type==SDL_EVENT_KEY_UP) && !event.key.repeat) {
                char stamp[G_ASCII_DTOSTR_BUF_SIZE]; g_ascii_dtostr(stamp,sizeof(stamp),event.key.timestamp/1000000000.0);
                g_string_append_printf(key_events," %c:%d:%s",event.type==SDL_EVENT_KEY_DOWN ? 'D' : 'U',(int)event.key.scancode,stamp);
            }
            if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN || event.type==SDL_EVENT_MOUSE_BUTTON_UP) {
                char stamp[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(stamp,sizeof(stamp),event.button.timestamp/1000000000.0);g_string_append_printf(key_events," B:%d:%d:%s:%d",event.button.button,event.type==SDL_EVENT_MOUSE_BUTTON_DOWN,stamp,event.button.clicks);
                if(event.button.button==SDL_BUTTON_LEFT){
                    if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)SDL_CaptureMouse(false);
                    if(B2_IS_NON_NULL(mouse_joint)){if(b2Joint_IsValid(mouse_joint))b2DestroyJoint(mouse_joint);mouse_joint=b2_nullJointId;}
                    if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN){float mx,my;SDL_RenderCoordinatesFromWindow(renderer,event.button.x,event.button.y,&mx,&my);
                        for(int j=(int)spawns->len-1;j>=0;j--){Spawn *s=g_ptr_array_index(spawns,j);CollisionMask *m=&s->sprite.mask;int px=(int)floorf(mx-s->x),py=(int)floorf(my-s->y);
                            if(!s->destroyed && s->sprite.draggable && s->sprite.physics==2 && B2_IS_NON_NULL(s->body) && m->bits && px>=0&&py>=0&&px<m->width&&py<m->height&&m->bits[py*m->width+px]){
                                b2MouseJointDef jd=b2DefaultMouseJointDef();jd.bodyIdA=mouse_anchor;jd.bodyIdB=s->body;jd.target=(b2Vec2){mx/100,my/100};jd.hertz=5;jd.dampingRatio=.9f;jd.maxForce=1000*b2Body_GetMass(s->body);mouse_joint=b2CreateMouseJoint(physics_world,&jd);SDL_CaptureMouse(true);b2Body_SetAwake(s->body,true);break;
                            }
                        }
                    }
                }
            }
            if(focused&&event.type==SDL_EVENT_MOUSE_WHEEL){char xscroll[G_ASCII_DTOSTR_BUF_SIZE],yscroll[G_ASCII_DTOSTR_BUF_SIZE];double sign=event.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-1:1;g_ascii_dtostr(xscroll,sizeof(xscroll),event.wheel.x*sign);g_ascii_dtostr(yscroll,sizeof(yscroll),event.wheel.y*sign);g_string_append_printf(key_events," W:%s:%s",xscroll,yscroll);}
            if (embedded && event.type==SDL_EVENT_MOUSE_BUTTON_DOWN) { XSetInputFocus(embed_display,embed_child,RevertToParent,CurrentTime); XFlush(embed_display); }
            if (!embedded && event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT) {
                        int window_width=0,window_height=0; SDL_GetWindowSize(window,&window_width,&window_height);
                if (event.button.x>=window_width-48 && event.button.x<window_width-8 && event.button.y>=8 && event.button.y<48) running=FALSE;
            }
        }
        if (!running) { g_string_free(key_events,TRUE); break; }
        float wx,wy,mx,my;SDL_GetMouseState(&wx,&wy);
        if(embedded){Window root_return,child_return;int root_x,root_y,local_x,local_y;unsigned int buttons;if(XQueryPointer(embed_display,embed_child,&root_return,&child_return,&root_x,&root_y,&local_x,&local_y,&buttons)){wx=local_x;wy=local_y;}}
        SDL_RenderCoordinatesFromWindow(renderer,wx,wy,&mx,&my);
        char mxs[G_ASCII_DTOSTR_BUF_SIZE],mys[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(mxs,sizeof(mxs),mx);g_ascii_dtostr(mys,sizeof(mys),my);g_string_append_printf(key_events," M:%s:%s",mxs,mys);
        if(B2_IS_NON_NULL(mouse_joint)){if(b2Joint_IsValid(mouse_joint))b2MouseJoint_SetTarget(mouse_joint,(b2Vec2){mx/100,my/100});else mouse_joint=b2_nullJointId;}
        Uint64 now=SDL_GetTicks(); double dt=MIN((now-previous)/1000.0,0.1); previous=now;
        for(guint i=0;i<spawns->len;i++) { Spawn *s=g_ptr_array_index(spawns,i);s->old_x=s->x;s->old_y=s->y; }
        if (!script_frame(spawns,dt,reset_keys,key_events->str,&error)) {
            g_string_free(key_events,TRUE); result=fail(error ? error->message : "Entity script failed."); g_clear_error(&error); break;
        }
        g_string_free(key_events,TRUE);
        if(script_game_end)break;
        if(script_level_speed>=0)settings.fps=script_level_speed;
        gboolean scales_ok=TRUE;
        for(guint i=0;i<spawns->len;i++){Spawn *s=g_ptr_array_index(spawns,i);if(s->destroyed)continue;apply_entity_change(renderer,project,physics_world,s);apply_sprite_change(renderer,project,physics_world,s);if(!apply_sprite_scale(physics_world,s)){scales_ok=FALSE;break;}}
        if(!scales_ok){result=fail("physicsScale: scaled collision mask exceeds 8192 pixels per axis or 16 million pixels.");break;}
        const bool *keys=SDL_GetKeyboardState(NULL);
        if (controlled && !controlled->scripted && focused) {
            int direction=(keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D])-(keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]);
            controlled->x+=direction*200.0*dt;
        }
        for(guint i=0;i<spawns->len;i++) {
            Spawn *s=g_ptr_array_index(spawns,i);if(s->destroyed){if(B2_IS_NON_NULL(s->body)){b2DestroyBody(s->body);s->body=b2_nullBodyId;}continue;}resolve_regular(spawns,s);
            if(B2_IS_NON_NULL(s->body)) {
                if(s->sprite.physics==2 && dt>0 && (s->scripted || s->x!=s->old_x || s->y!=s->old_y))
                    b2Body_SetLinearVelocity(s->body,(b2Vec2){(s->x-s->old_x)/(100*dt),(s->y-s->old_y)/(100*dt)});
                else if(s->sprite.physics==1) b2Body_SetTransform(s->body,(b2Vec2){s->x/100,s->y/100},b2Rot_identity);
            }
        }
        physics_accumulator+=dt;
        while(physics_accumulator>=1.0/60) { b2World_Step(physics_world,1.0f/60,4);physics_accumulator-=1.0/60; }
        for(guint i=0;i<spawns->len;i++) { Spawn *s=g_ptr_array_index(spawns,i);if(B2_IS_NON_NULL(s->body)) {b2Vec2 p=b2Body_GetPosition(s->body);s->x=p.x*100;s->y=p.y*100;} }
        for(guint i=0;i<spawns->len;i++) {Spawn *s=g_ptr_array_index(spawns,i);if(s->destroyed)continue;apply_background_change(renderer,project,s,&layers,&loaded);if(s->path_facing){s->facing_heading=s->heading;s->has_facing=TRUE;}spawn_animation_tick(s,dt);}
        player_x=controlled ? controlled->x-initial_player_x : 0;
        animation+=dt;
        SDL_SetRenderLogicalPresentation(renderer,width,height,(settings.scaling==1 ? SDL_LOGICAL_PRESENTATION_STRETCH : settings.scaling==2 ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE : SDL_LOGICAL_PRESENTATION_LETTERBOX));
        window_update_region();
        SDL_SetRenderDrawColor(renderer,(window_color>>24)&255,(window_color>>16)&255,(window_color>>8)&255,window_color&255); SDL_RenderClear(renderer);
        SDL_SetRenderDrawColor(renderer,34,38,44,255); SDL_FRect room_color={0,0,(float)width,(float)height};SDL_RenderFillRect(renderer,&room_color);
        for (int i=0;i<loaded;i++) {
            background_apply_alpha(&layers[i]);
            SDL_FRect rect={0,0,layers[i].width,layers[i].height};
            if (parallax && (speed_x!=0 || speed_y!=0 || controlled)) {
                double seconds=(SDL_GetTicks()-started)/1000.0;
                float tile_w=g_strcmp0(layers[i].mode,"Stretch")==0 ? (float)width : layers[i].width;
                float tile_h=g_strcmp0(layers[i].mode,"Stretch")==0 ? (float)height : layers[i].height;
                float x=(float)SDL_fmod(seconds*speed_x-player_x*0.5,tile_w), y=(float)SDL_fmod(seconds*speed_y,tile_h);
                if (x>0) x-=tile_w;
                if (y>0) y-=tile_h;
                gboolean tiled=g_strcmp0(layers[i].mode,"Tile")==0;
                float right=(speed_x!=0 || controlled || tiled) ? (float)width : tile_w;
                float bottom=(speed_y!=0 || tiled) ? (float)height : tile_h;
                for (float row=y;row<bottom;row+=tile_h)
                    for (float col=x;col<right;col+=tile_w) {
                        SDL_FRect tile={col,row,tile_w,tile_h};
                        SDL_RenderTexture(renderer,layers[i].texture,NULL,&tile);
                    }
            }
            else if (g_strcmp0(layers[i].mode,"Stretch")==0) { rect.w=(float)width; rect.h=(float)height; SDL_RenderTexture(renderer,layers[i].texture,NULL,&rect); }
            else if (g_strcmp0(layers[i].mode,"Tile")==0) { rect.w=(float)width; rect.h=(float)height; SDL_RenderTextureTiled(renderer,layers[i].texture,NULL,1.0f,&rect); }
            else SDL_RenderTexture(renderer,layers[i].texture,NULL,&rect);
        }
        if(physics_floor) {SDL_SetRenderDrawColor(renderer,90,110,125,255);SDL_FRect floor={0,(float)height-24,(float)width,24};SDL_RenderFillRect(renderer,&floor);}
        DrawEntry *draw_order=g_new(DrawEntry,spawns->len);for(guint i=0;i<spawns->len;i++)draw_order[i]=(DrawEntry){g_ptr_array_index(spawns,i),i};qsort(draw_order,spawns->len,sizeof(DrawEntry),draw_entry_compare);
        for (guint i=0;i<spawns->len;i++) { Spawn *spawn=draw_order[i].spawn;if(spawn->destroyed)continue; Player player=spawn->sprite;
          if (player.texture) {
            SDL_SetTextureAlphaModFloat(player.texture,spawn->has_sprite_alpha?spawn->sprite_alpha:1);
            int frames=player.last-player.first+1;
            double frame_time=spawn->animation*MAX(0.0,player.fps);
            int frame=player.loop ? (int)SDL_fmod(frame_time,frames) : (int)MIN(frame_time,frames-1);
            SDL_FRect src={(float)(player.start_x+(player.first-1+frame)*(player.frame_w+player.gap)),(float)player.start_y,(float)player.frame_w,(float)player.frame_h};
            float draw_scale=spawn->sprite_scale>0?spawn->sprite_scale:1;
            SDL_FRect dst={spawn->x,spawn->y,player.frame_w*draw_scale,player.frame_h*draw_scale};
            int facing=player.facing;
            if(spawn->facing_path && *spawn->facing_path && !strchr(spawn->facing_path,'/') && !strchr(spawn->facing_path,'\\')) {
                if(!spawn->facing_settings)spawn->facing_settings=resource_file(project,"Paths",spawn->facing_path);GKeyFile *route=spawn->facing_settings;
                if(g_key_file_has_key(route,"Sprite","Facing",NULL)){int mode=g_key_file_get_integer(route,"Sprite","Facing",NULL);if(mode>=0&&mode<=3){facing=mode;player.facing_offset=g_key_file_get_double(route,"Sprite","Offset",NULL);player.down_row=MAX(1,g_key_file_get_integer(route,"Sprite","Down row",NULL));player.left_row=MAX(1,g_key_file_get_integer(route,"Sprite","Left row",NULL));player.right_row=MAX(1,g_key_file_get_integer(route,"Sprite","Right row",NULL));player.up_row=MAX(1,g_key_file_get_integer(route,"Sprite","Up row",NULL));}}

            }
            if(spawn->facing_override>=0)facing=spawn->facing_override;
            if(spawn->has_facing && facing==2) {
                float angle=SDL_fmodf(spawn->facing_heading+360,360);int row=angle<45||angle>=315?player.right_row:angle<135?player.up_row:angle<225?player.left_row:player.down_row;
                int sy=player.sheet_y+(row-1)*(player.frame_h+player.gap_y);
                if(sy>=0 && sy+player.frame_h<=player.sheet_h)src.y=sy;
            }
            if(spawn->has_facing && facing==1) SDL_RenderTextureRotated(renderer,player.texture,&src,&dst,-spawn->facing_heading-player.facing_offset,NULL,SDL_FLIP_NONE);
            else if(spawn->has_facing && facing==3) SDL_RenderTextureRotated(renderer,player.texture,&src,&dst,0,NULL,SDL_cosf(spawn->facing_heading*0.0174532925f)<0?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
            else SDL_RenderTexture(renderer,player.texture,&src,&dst);
          }
        }
        g_free(draw_order);
        int window_width=0,window_height=0; SDL_GetWindowSize(window,&window_width,&window_height);
        if (!embedded && window_width>0 && window_height>0) {
            SDL_SetRenderViewport(renderer,NULL);SDL_SetRenderScale(renderer,1,1);
            SDL_SetRenderLogicalPresentation(renderer,window_width,window_height,SDL_LOGICAL_PRESENTATION_STRETCH);
            SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(renderer,35,38,44,220);
            SDL_FRect close_button={(float)window_width-48,8,40,40}; SDL_RenderFillRect(renderer,&close_button);
            SDL_SetRenderDrawColor(renderer,255,255,255,255);
            for (int offset=-1;offset<=1;offset++) {
                SDL_RenderLine(renderer,(float)window_width-36,(float)(20+offset),(float)window_width-20,(float)(36+offset));
                SDL_RenderLine(renderer,(float)window_width-20,(float)(20+offset),(float)window_width-36,(float)(36+offset));
            }
        }
        SDL_RenderPresent(renderer);SDL_SetRenderLogicalPresentation(renderer,width,height,(settings.scaling==1?SDL_LOGICAL_PRESENTATION_STRETCH:settings.scaling==2?SDL_LOGICAL_PRESENTATION_INTEGER_SCALE:SDL_LOGICAL_PRESENTATION_LETTERBOX));window_update_region();rendered_frames++;Uint64 present_time=SDL_GetTicksNS();double sample_seconds=(present_time-fps_sample_start)/1000000000.0;if(sample_seconds>=.5){script_rendered_fps=rendered_frames/sample_seconds;rendered_frames=0;fps_sample_start=present_time;}
        if (running && settings.fps>0) {
            Uint64 budget=1000000000ULL/(Uint64)settings.fps, elapsed=SDL_GetTicksNS()-frame_started;
            if(elapsed<budget) SDL_DelayPrecise(budget-elapsed);
        }
    }
    for (int i=0;i<loaded;i++) { SDL_DestroyTexture(layers[i].texture); g_free(layers[i].mode);g_free(layers[i].name); }
    b2DestroyWorld(physics_world);
    g_clear_pointer(&script_background_name,g_free);g_free(layers); g_ptr_array_unref(spawns);gamepad_shutdown();g_clear_pointer(&background_alphas,g_hash_table_unref);SDL_SetCursor(NULL);SDL_DestroyCursor(window_cursor);window_cursor=NULL;window_renderer=NULL;display_window=NULL; SDL_DestroyRenderer(renderer); SDL_DestroyWindow(window); SDL_Quit(); return result;
}
