/* SDL video calls stay on the runner's main thread. */
static SDL_Window *display_window;
static gboolean display_embedded;
static gboolean display_original_fullscreen;
static gboolean display_original_exclusive;
static SDL_DisplayMode display_original_mode;
static int display_original_width,display_original_height;
static void display_attach(SDL_Window *window,gboolean embedded) {
    display_window=window;display_embedded=embedded;
    display_original_fullscreen=(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0;
    const SDL_DisplayMode *mode=SDL_GetWindowFullscreenMode(window);
    display_original_exclusive=mode!=NULL;if(mode)display_original_mode=*mode;
    SDL_GetWindowSize(window,&display_original_width,&display_original_height);
}
static gboolean display_mode_matches(const SDL_DisplayMode *mode,double w,double h,double hz,double depth) {
    return (w==-1||mode->w==w)&&(h==-1||mode->h==h)&&(hz==-1||fabs(mode->refresh_rate-hz)<.01)&&(depth==-1||(SDL_BYTESPERPIXEL(mode->format)*8)==depth);
}
static double display_command(const char *op,double a,double b,double c,double d) {
    SDL_DisplayID id=display_window?SDL_GetDisplayForWindow(display_window):SDL_GetPrimaryDisplay();
    const SDL_DisplayMode *current=SDL_GetCurrentDisplayMode(id);
    if(!strcmp(op,"mouseX")||!strcmp(op,"mouseY")){float x=0,y=0;SDL_GetGlobalMouseState(&x,&y);return !strcmp(op,"mouseX")?x:y;}
    if(!strcmp(op,"mouseSet"))return SDL_WarpMouseGlobal((float)a,(float)b);
    if(!current)return 0;
    if(!strcmp(op,"width"))return current->w;
    if(!strcmp(op,"height"))return current->h;
    if(!strcmp(op,"depth"))return (SDL_BYTESPERPIXEL(current->format)*8);
    if(!strcmp(op,"frequency"))return current->refresh_rate;
    if(!strcmp(op,"reset")){
        if(!display_window||display_embedded)return FALSE;
        if(!SDL_SetWindowFullscreenMode(display_window,display_original_exclusive?&display_original_mode:NULL))return FALSE;
        if(!SDL_SetWindowFullscreen(display_window,display_original_fullscreen))return FALSE;
        return display_original_fullscreen||SDL_SetWindowSize(display_window,display_original_width,display_original_height);
    }
    if(strcmp(op,"test")&&strcmp(op,"set"))return 0;
    if((a!=-1&&(a<=0||a>32768||floor(a)!=a))||(b!=-1&&(b<=0||b>32768||floor(b)!=b))||(c!=-1&&c<=0)||(d!=-1&&(d<=0||floor(d)!=d)))return FALSE;
    /* -1 keeps the current display setting, rather than selecting any mode. */
    if(a==-1)a=current->w;if(b==-1)b=current->h;if(c==-1)c=current->refresh_rate;if(d==-1)d=(SDL_BYTESPERPIXEL(current->format)*8);
    int count=0;SDL_DisplayMode **modes=SDL_GetFullscreenDisplayModes(id,&count);SDL_DisplayMode selected={0};gboolean found=FALSE;
    for(int i=0;modes&&i<count;i++)if(display_mode_matches(modes[i],a,b,c,d)){selected=*modes[i];found=TRUE;break;}
    SDL_free(modes);
    if(!strcmp(op,"test"))return found;
    if(!found||!display_window||display_embedded)return FALSE;
    const SDL_DisplayMode *old=SDL_GetWindowFullscreenMode(display_window);SDL_DisplayMode previous={0};if(old)previous=*old;
    if(!SDL_SetWindowFullscreenMode(display_window,&selected))return FALSE;
    if(SDL_SetWindowFullscreen(display_window,true))return TRUE;
    SDL_SetWindowFullscreenMode(display_window,old?&previous:NULL);return FALSE;
}
static gchar *display_answer(const char *line) {
    char op[24],extra;double a,b,c,d;
    if(sscanf(line,"DISPLAY %23s %lf %lf %lf %lf%c",op,&a,&b,&c,&d,&extra)!=5||!isfinite(a)||!isfinite(b)||!isfinite(c)||!isfinite(d))return g_strdup("DISPLAY ERROR\n");
    double result=display_command(op,a,b,c,d);char value[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(value,sizeof(value),result);return g_strdup_printf("DISPLAY %s\n",value);
}
