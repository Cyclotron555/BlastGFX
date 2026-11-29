#ifndef BLASTGFX_ASSET_IMPORT_H
#define BLASTGFX_ASSET_IMPORT_H
#include <gio/gio.h>
#include <glib/gstdio.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <errno.h>
#include <string.h>
static gchar *asset_resource_name(const char *source){gchar *base=g_path_get_basename(source);char *dot=strrchr(base,'.');if(dot&&dot!=base)*dot=0;GString *name=g_string_new(NULL);for(const char *p=base;*p;p=g_utf8_next_char(p)){gunichar c=g_utf8_get_char_validated(p,-1);if(c==(gunichar)-1||c==(gunichar)-2)break;if(g_unichar_isalnum(c)||c=='_'||c=='-'||c==' ')g_string_append_unichar(name,c);else g_string_append_c(name,'_');if(g_utf8_strlen(name->str,-1)>=48)break;}g_free(base);g_strstrip(name->str);name->len=strlen(name->str);if(!name->len)g_string_assign(name,"Imported");return g_string_free(name,FALSE);}
/* Copy first, create the resource exclusively, and roll back only our own copy. */
static gchar *asset_import(const char *project,int group,const char *source,GError **error){
 const char *groups[]={"Levels","Entities","Sprites","Sounds","Scripts","Backgrounds","Fonts","Particle Effects","Paths"};
 const char *types[]={"Level","Entity","Sprite","Sound","Script","Background","Font","Particle Effect","Path"};
 if(group!=2&&group!=3&&group!=4&&group!=5){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_NOT_SUPPORTED,"This resource is created in the editor.");return NULL;}
 if(!g_file_test(source,G_FILE_TEST_IS_REGULAR)){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_ARGUMENT,"Choose a regular asset file.");return NULL;}
 int width=0,height=0;GKeyFile *resource=g_key_file_new();
 if(group==2||group==5){GdkPixbufFormat *format=gdk_pixbuf_get_file_info(source,&width,&height);gchar *kind=format?gdk_pixbuf_format_get_name(format):NULL;gboolean supported=group!=2||(kind&&(g_str_equal(kind,"png")||g_str_equal(kind,"webp")||g_str_equal(kind,"gif")));g_free(kind);if(!format||!supported||width<1||height<1||width>8192||height>8192){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Choose a readable image up to 8192 × 8192 pixels (PNG, WebP or GIF for Sprites).");g_key_file_unref(resource);return NULL;}if(group==5&&(width>8192||height>8192)){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Backgrounds must be at most 8192 × 8192 pixels.");g_key_file_unref(resource);return NULL;}}
 if(group==4){gchar *text=NULL;gsize length=0;if(!g_file_get_contents(source,&text,&length,error)){g_key_file_unref(resource);return NULL;}gboolean valid=length>0&&g_utf8_validate(text,length,NULL)&&!memchr(text,0,length);g_free(text);gchar *lower=g_ascii_strdown(source,-1);gboolean cs=g_str_has_suffix(lower,".cs");g_free(lower);if(!valid||!cs){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Choose a UTF-8 C# (.cs) file.");g_key_file_unref(resource);return NULL;}}
 if(group==3){gchar *lower=g_ascii_strdown(source,-1);gboolean audio=g_str_has_suffix(lower,".wav")||g_str_has_suffix(lower,".ogg")||g_str_has_suffix(lower,".mp3")||g_str_has_suffix(lower,".flac");g_free(lower);if(!audio){g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_INVALID_DATA,"Choose a WAV, OGG, MP3 or FLAC file.");g_key_file_unref(resource);return NULL;}}
 gchar *assets=g_build_filename(project,"Assets",groups[group],NULL),*resources=g_build_filename(project,"Resources",groups[group],NULL);
 if(g_mkdir_with_parents(assets,0755)||g_mkdir_with_parents(resources,0755)){g_set_error(error,G_IO_ERROR,g_io_error_from_errno(errno),"Could not create the asset folder: %s",g_strerror(errno));g_free(assets);g_free(resources);g_key_file_unref(resource);return NULL;}
 gchar *base=g_path_get_basename(source),*uuid=g_uuid_string_random(),*filename=g_strconcat(uuid,"-",base,NULL),*destination=g_build_filename(assets,filename,NULL),*relative=g_build_filename("Assets",groups[group],filename,NULL);g_free(base);g_free(uuid);
 GFile *from=g_file_new_for_path(source),*to=g_file_new_for_path(destination);gboolean copied=g_file_copy(from,to,G_FILE_COPY_NONE,NULL,NULL,NULL,error);g_object_unref(from);g_object_unref(to);g_free(assets);g_free(filename);if(!copied){g_free(resources);g_free(destination);g_free(relative);g_key_file_unref(resource);return NULL;}
 if(group==2){g_key_file_set_string(resource,"Settings","Image or sprite sheet",relative);g_key_file_set_integer(resource,"Settings","Frame width (pixels)",width);g_key_file_set_integer(resource,"Settings","Frame height (pixels)",height);g_key_file_set_integer(resource,"Settings","Speed (frames / sec)",0);g_key_file_set_boolean(resource,"Settings","Loop",TRUE);const char *zero[]={"Start X (pixels)","Start Y (pixels)","Horizontal gap (pixels)","Vertical gap (pixels)","Last column (0 for last)"};for(guint i=0;i<G_N_ELEMENTS(zero);i++)g_key_file_set_integer(resource,"Settings",zero[i],0);g_key_file_set_integer(resource,"Settings","Row (starts at 1)",1);g_key_file_set_integer(resource,"Settings","First column",1);}
 if(group==5){g_key_file_set_string(resource,"Settings","Image",relative);g_key_file_set_string(resource,"Settings","Display","Original size");g_key_file_set_integer(resource,"Settings","Transparency (%)",0);}
 if(group==3){g_key_file_set_string(resource,"Settings","Audio file",relative);g_key_file_set_integer(resource,"Settings","Volume (%)",100);g_key_file_set_boolean(resource,"Settings","Loop",FALSE);}
 if(group==4){g_key_file_set_string(resource,"Settings","Language","C#");g_key_file_set_string(resource,"Settings","File",relative);}
 gchar *stem=asset_resource_name(source),*name=NULL;gboolean ok=FALSE;
 for(int suffix=1;suffix<=10000;suffix++){g_free(name);name=suffix==1?g_strdup(stem):g_strdup_printf("%s_%d",stem,suffix);gchar *file=g_strconcat(name,".ini",NULL),*path=g_build_filename(resources,file,NULL);g_free(file);GFile *target=g_file_new_for_path(path);GError *local=NULL;GFileOutputStream *stream=g_file_create(target,G_FILE_CREATE_NONE,NULL,&local);g_object_unref(target);if(!stream){g_free(path);if(g_error_matches(local,G_IO_ERROR,G_IO_ERROR_EXISTS)){g_clear_error(&local);continue;}g_propagate_error(error,local);break;}
  g_key_file_set_string(resource,"Resource","Name",name);g_key_file_set_string(resource,"Resource","Type",types[group]);gsize n;gchar *contents=g_key_file_to_data(resource,&n,NULL);ok=g_output_stream_write_all(G_OUTPUT_STREAM(stream),contents,n,NULL,NULL,error);if(ok)ok=g_output_stream_close(G_OUTPUT_STREAM(stream),NULL,error);g_object_unref(stream);g_free(contents);if(!ok)g_unlink(path);g_free(path);break;
 }
 if(!ok){g_unlink(destination);g_clear_pointer(&name,g_free);if(error&&!*error)g_set_error_literal(error,G_IO_ERROR,G_IO_ERROR_EXISTS,"Too many assets have this name.");}
 g_free(stem);g_free(resources);g_free(destination);g_free(relative);g_key_file_unref(resource);return name;
}
#endif
