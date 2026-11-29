#ifndef BLASTGFX_GAMEPAD_INPUT_H
#define BLASTGFX_GAMEPAD_INPUT_H
static GHashTable *open_gamepads;
static void gamepad_close(gpointer pointer){SDL_CloseGamepad(pointer);}
static void gamepad_shutdown(void){if(open_gamepads){g_hash_table_unref(open_gamepads);open_gamepads=NULL;}}
static void gamepad_snapshot(GString *frame){
    if(!open_gamepads)open_gamepads=g_hash_table_new_full(g_direct_hash,g_direct_equal,NULL,gamepad_close);
    GHashTableIter iter;gpointer key,value;g_hash_table_iter_init(&iter,open_gamepads);while(g_hash_table_iter_next(&iter,&key,&value))if(!SDL_GamepadConnected(value))g_hash_table_iter_remove(&iter);
    int count=0;SDL_JoystickID *ids=SDL_GetGamepads(&count);
    for(int i=0;ids&&i<count;i++){SDL_Gamepad *pad=g_hash_table_lookup(open_gamepads,GUINT_TO_POINTER(ids[i]));if(!pad){pad=SDL_OpenGamepad(ids[i]);if(pad)g_hash_table_insert(open_gamepads,GUINT_TO_POINTER(ids[i]),pad);}if(!pad)continue;
        const char *name=SDL_GetGamepadName(pad);if(!name)name="Gamepad";gchar *encoded=g_base64_encode((const guchar*)name,strlen(name));Uint32 buttons=0;for(int b=0;b<SDL_GAMEPAD_BUTTON_COUNT&&b<32;b++)if(SDL_GetGamepadButton(pad,b))buttons|=1u<<b;
        g_string_append_printf(frame," GP:%u:%s:%u",ids[i],encoded,buttons);g_free(encoded);
        for(int axis=0;axis<SDL_GAMEPAD_AXIS_COUNT;axis++){int raw=SDL_GetGamepadAxis(pad,axis);double normalized=axis>=SDL_GAMEPAD_AXIS_LEFT_TRIGGER?MAX(0,raw)/32767.0:raw<0?raw/32768.0:raw/32767.0;gchar number[G_ASCII_DTOSTR_BUF_SIZE];g_ascii_dtostr(number,sizeof(number),normalized);g_string_append_printf(frame,":%s",number);}
    }SDL_free(ids);
}
#endif
