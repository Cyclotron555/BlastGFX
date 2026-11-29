#ifndef BLASTGFX_WITH_STATEMENT_H
#define BLASTGFX_WITH_STATEMENT_H
/* Expand the explicit-target form of with in plain Entity event bodies. */
static gsize with_literal_end(const char *s,gsize i,gsize length){
    if(i+1<length&&s[i]=='/'&&s[i+1]=='/'){while(i<length&&s[i]!='\n')i++;return i;}
    if(i+1<length&&s[i]=='/'&&s[i+1]=='*'){i+=2;while(i+1<length&&!(s[i]=='*'&&s[i+1]=='/'))i++;return MIN(length,i+2);}
    if(s[i]=='"'||s[i]==39){char quote=s[i++];gboolean verbatim=i>=2&&s[i-2]=='@';while(i<length){if(s[i]==quote){if(verbatim&&i+1<length&&s[i+1]==quote){i+=2;continue;}return i+1;}if(!verbatim&&s[i]=='\\'&&i+1<length)i+=2;else i++;}return length;}
    return i;
}
static gsize with_matching(const char *s,gsize open,gsize length,char left,char right){
    int depth=1;for(gsize i=open+1;i<length;i++){gsize end=with_literal_end(s,i,length);if(end>i){i=end-1;continue;}if(s[i]==left)depth++;if(s[i]==right&&!--depth)return i;}return length;
}
static gchar *with_expand(const char *source,const char *receiver,int *counter){
    GString *out=g_string_new("");gsize length=strlen(source);
    for(gsize i=0;i<length;){gsize end=with_literal_end(source,i,length);if(end>i){g_string_append_len(out,source+i,end-i);i=end;continue;}
        if(g_ascii_isalpha(source[i])||source[i]=='_'){
            end=i+1;while(end<length&&(g_ascii_isalnum(source[end])||source[end]=='_'))end++;
            if(end-i==4&&!strncmp(source+i,"with",4)){
                gsize p=end;while(p<length&&g_ascii_isspace(source[p]))p++;
                if(p<length&&source[p]=='('){gsize close=with_matching(source,p,length,'(',')'),body=close+1;while(body<length&&g_ascii_isspace(source[body]))body++;
                    if(close<length&&body<length&&source[body]=='{'){gsize finish=with_matching(source,body,length,'{','}');if(finish<length){
                        char *argument=g_strndup(source+p+1,close-p-1),*rewritten_argument=with_expand(argument,receiver,counter),*contents=g_strndup(source+body+1,finish-body-1);char variable[64];g_snprintf(variable,sizeof(variable),"__blastgfxWith%d",(*counter)++);
                        char *rewritten_body=with_expand(contents,variable,counter);g_string_append_printf(out,"foreach (var %s in withTargets(%s, %s)) { if (%s.isDestroyed) continue; %s}",variable,receiver,rewritten_argument,variable,rewritten_body);g_free(argument);g_free(rewritten_argument);g_free(contents);g_free(rewritten_body);i=finish+1;continue;
                    }}
                }
            }
            if(receiver&&end-i==4&&!strncmp(source+i,"this",4))g_string_append(out,receiver);else g_string_append_len(out,source+i,end-i);i=end;
        }else{g_string_append_c(out,source[i]);i++;}
    }return g_string_free(out,FALSE);
}
#endif
