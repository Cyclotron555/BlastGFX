static GHashTable *background_alphas;
static float background_all_alpha=-1;
static void background_apply_alpha(Layer *layer){float *alpha=background_alphas&&layer->name?g_hash_table_lookup(background_alphas,layer->name):NULL;if(alpha||background_all_alpha>=0)SDL_SetTextureAlphaModFloat(layer->texture,alpha?*alpha:background_all_alpha);}
static SDL_Renderer *window_renderer;
static int window_level_width,window_level_height;
static uint32_t window_color=0x22262cff;
static float window_region_scale=-1;
static int window_cursor_id;
static SDL_Cursor *window_cursor;
static gboolean window_scale_explicit;
static void window_update_region(void) {
    if(!window_renderer||!display_window||!window_scale_explicit)return;
    if(window_region_scale<=0){SDL_SetRenderViewport(window_renderer,NULL);SDL_SetRenderScale(window_renderer,1,1);SDL_SetRenderLogicalPresentation(window_renderer,window_level_width,window_level_height,window_region_scale==0?SDL_LOGICAL_PRESENTATION_STRETCH:SDL_LOGICAL_PRESENTATION_LETTERBOX);return;}
    int w,h;SDL_GetRenderOutputSize(window_renderer,&w,&h);float scale=window_region_scale*SDL_GetWindowPixelDensity(display_window);
    SDL_SetRenderLogicalPresentation(window_renderer,0,0,SDL_LOGICAL_PRESENTATION_DISABLED);
    SDL_Rect region={(int)((w-window_level_width*scale)/2),(int)((h-window_level_height*scale)/2),(int)ceil(window_level_width*scale),(int)ceil(window_level_height*scale)};
    SDL_SetRenderViewport(window_renderer,&region);SDL_SetRenderScale(window_renderer,scale,scale);
}
static gchar *window_command(const char *op,const char *args) {
    if(!strcmp(op,"backgroundAlpha")){const char *space=strchr(args,' ');if(!space)return g_strdup("0");gchar *encoded=g_strndup(args,space-args);gsize length;guchar *raw=g_base64_decode(encoded,&length);g_free(encoded);gchar *name=g_strndup((char*)raw,length);g_free(raw);char *end;double alpha=g_ascii_strtod(space+1,&end);gboolean valid=*name&&strlen(name)==length&&g_utf8_validate(name,-1,NULL)&&!*end&&isfinite(alpha)&&alpha>=0&&alpha<=1;
        if(valid){if(!strcmp(name,"*")){background_all_alpha=(float)alpha;if(background_alphas)g_hash_table_remove_all(background_alphas);}else{if(!background_alphas)background_alphas=g_hash_table_new_full(g_str_hash,g_str_equal,g_free,g_free);float *stored=g_new(float,1);*stored=(float)alpha;g_hash_table_replace(background_alphas,g_strdup(name),stored);}}g_free(name);return g_strdup(valid?"1":"0");}
    if(!display_window)return g_strdup(!strcmp(op,"captionGet")?"":"0");
    SDL_WindowFlags flags=SDL_GetWindowFlags(display_window);int a=0,b=0,c=0,d=0;gboolean ok=FALSE;
    if(!strcmp(op,"mouseX")||!strcmp(op,"mouseY")){float x,y;SDL_GetMouseState(&x,&y);char value[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(value,sizeof(value),!strcmp(op,"mouseX")?x:y);return g_strdup(value);}
    if(!strcmp(op,"mouseSet")){char *end;double x=g_ascii_strtod(args,&end);double y=g_ascii_strtod(end,NULL);if(!isfinite(x)||!isfinite(y)||fabs(x)>100000000||fabs(y)>100000000)return g_strdup("0");SDL_WarpMouseInWindow(display_window,(float)x,(float)y);return g_strdup("1");}
    if(!strcmp(op,"captionGet")){const char *title=SDL_GetWindowTitle(display_window);return g_base64_encode((const guchar*)title,strlen(title));}
    if(!strcmp(op,"captionSet")){gsize n;guchar *decoded=g_base64_decode(args,&n);gchar *title=g_strndup((char*)decoded,n);g_free(decoded);if(n<=16384&&g_utf8_validate((char*)title,n,NULL)&&!memchr(title,0,n))ok=SDL_SetWindowTitle(display_window,(char*)title);g_free(title);}
    else if(!strcmp(op,"visibleGet"))ok=!(flags&SDL_WINDOW_HIDDEN);
    else if(!strcmp(op,"fullGet"))ok=(flags&SDL_WINDOW_FULLSCREEN)!=0;
    else if(!strcmp(op,"borderGet")||!strcmp(op,"iconsGet"))ok=!(flags&(SDL_WINDOW_BORDERLESS|SDL_WINDOW_FULLSCREEN));
    else if(!strcmp(op,"topGet"))ok=(flags&SDL_WINDOW_ALWAYS_ON_TOP)!=0;
    else if(!strcmp(op,"resizeGet"))ok=(flags&SDL_WINDOW_RESIZABLE)!=0;
    else if(!strcmp(op,"cursorGet"))return g_strdup_printf("%d",window_cursor_id);
    else if(!strcmp(op,"colorGet"))return g_strdup_printf("%u",window_color);
    else if(!strcmp(op,"colorSet")){char *end;guint64 value=g_ascii_strtoull(args,&end,10);if(*args&&!*end&&value<=UINT32_MAX){window_color=(uint32_t)value;ok=TRUE;}}
    else if(!strcmp(op,"scaleGet")){char value[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(value,sizeof(value),window_region_scale);return g_strdup(value);}
    else if(!strcmp(op,"scaleSet")){char *end;double scale=g_ascii_strtod(args,&end);int adapt=atoi(end);if(isfinite(scale)&&fabs(scale)<=100&&window_renderer){ok=TRUE;if(adapt&&scale>0&&!display_embedded)ok=SDL_SetWindowSize(display_window,MAX(1,(int)ceil(window_level_width*scale)),MAX(1,(int)ceil(window_level_height*scale)));window_region_scale=(float)scale;window_scale_explicit=TRUE;window_update_region();}}
    else if(!strcmp(op,"cursorSet")){a=atoi(args);if(a>=0&&a<SDL_SYSTEM_CURSOR_COUNT){SDL_Cursor *next=SDL_CreateSystemCursor((SDL_SystemCursor)a);if(next){if(SDL_SetCursor(next)){SDL_DestroyCursor(window_cursor);window_cursor=next;window_cursor_id=a;ok=TRUE;}else SDL_DestroyCursor(next);}}}
    else if(!strcmp(op,"x")||!strcmp(op,"y")){SDL_GetWindowPosition(display_window,&a,&b);return g_strdup_printf("%d",!strcmp(op,"x")?a:b);}
    else if(!strcmp(op,"width")||!strcmp(op,"height")){SDL_GetWindowSize(display_window,&a,&b);return g_strdup_printf("%d",!strcmp(op,"width")?a:b);}
    /* The editor owns its preview child's visibility, geometry and decorations. */
    else if(display_embedded)ok=FALSE;
    else if(!strcmp(op,"visibleSet"))ok=atoi(args)?SDL_ShowWindow(display_window):SDL_HideWindow(display_window);
    else if(!strcmp(op,"fullSet"))ok=SDL_SetWindowFullscreen(display_window,atoi(args)!=0);
    else if(!strcmp(op,"borderSet"))ok=SDL_SetWindowBordered(display_window,atoi(args)!=0);
    else if(!strcmp(op,"iconsSet"))ok=FALSE; /* SDL has no portable independent title-button control. */
    else if(!strcmp(op,"topSet"))ok=SDL_SetWindowAlwaysOnTop(display_window,atoi(args)!=0);
    else if(!strcmp(op,"resizeSet"))ok=SDL_SetWindowResizable(display_window,atoi(args)!=0);
    else if(!strcmp(op,"positionSet")&&sscanf(args,"%d %d",&a,&b)==2)ok=SDL_SetWindowPosition(display_window,a,b);
    else if(!strcmp(op,"sizeSet")&&sscanf(args,"%d %d",&a,&b)==2&&a>0&&b>0&&a<=32768&&b<=32768)ok=SDL_SetWindowSize(display_window,a,b);
    else if(!strcmp(op,"rectangleSet")&&sscanf(args,"%d %d %d %d",&a,&b,&c,&d)==4&&c>0&&d>0&&c<=32768&&d<=32768){int ox,oy,ow,oh;SDL_GetWindowPosition(display_window,&ox,&oy);SDL_GetWindowSize(display_window,&ow,&oh);ok=SDL_SetWindowSize(display_window,c,d)&&SDL_SetWindowPosition(display_window,a,b);if(!ok){SDL_SetWindowSize(display_window,ow,oh);SDL_SetWindowPosition(display_window,ox,oy);}}
    else if(!strcmp(op,"center"))ok=SDL_SetWindowPosition(display_window,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);
    else if(!strcmp(op,"default"))ok=SDL_SetWindowFullscreen(display_window,false)&&SDL_SetWindowSize(display_window,display_original_width,display_original_height)&&SDL_SetWindowPosition(display_window,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);
    return g_strdup(ok?"1":"0");
}
static gchar *window_answer(const char *line) {
    const char *start=line+7,*space=strchr(start,' ');gchar *op=space?g_strndup(start,space-start):g_strdup(start);gchar *result=window_command(op,space?space+1:"");g_free(op);gchar *answer=g_strconcat("WINDOW ",result,"\n",NULL);g_free(result);return answer;
}
