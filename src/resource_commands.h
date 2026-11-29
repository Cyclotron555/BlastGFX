static const char *resource_project;
static gchar *resource_answer(const char *line) {
    gsize length=0;guchar *raw=g_base64_decode(line+9,&length);gchar *name=g_strndup((char*)raw,length);g_free(raw);int width=0,height=0;
    if(resource_project&&length&&strlen(name)==length&&g_utf8_validate(name,-1,NULL)&&name[0]!='.'&&!strchr(name,'/')&&!strchr(name,'\\')) {
        gchar *file=g_strconcat(name,".ini",NULL),*path=g_build_filename(resource_project,"Resources","Backgrounds",file,NULL);GKeyFile *config=g_key_file_new();
        if(g_key_file_load_from_file(config,path,G_KEY_FILE_NONE,NULL)){gchar *image=g_key_file_get_string(config,"Settings","Image",NULL);if(image&&*image){gchar *image_path=g_path_is_absolute(image)?g_strdup(image):g_build_filename(resource_project,image,NULL);if(!gdk_pixbuf_get_file_info(image_path,&width,&height))width=height=0;g_free(image_path);}g_free(image);}
        g_key_file_unref(config);g_free(path);g_free(file);
    }
    g_free(name);return g_strdup_printf("RESOURCE %d %d\n",width,height);
}
