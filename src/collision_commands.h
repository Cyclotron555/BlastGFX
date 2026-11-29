#ifndef BLASTGFX_COLLISION_COMMANDS_H
#define BLASTGFX_COLLISION_COMMANDS_H
static gboolean query_target(Spawn *candidate,Spawn *self,const char *target,gboolean include_self) {
    if(candidate->destroyed)return FALSE;
    if(g_str_has_prefix(target,"I:")){int index=atoi(target+2);return index>=0&&collision_query_spawns&&(guint)index<collision_query_spawns->len&&candidate==g_ptr_array_index(collision_query_spawns,index);}
    if(!include_self&&candidate==self)return FALSE;
    if(g_str_has_prefix(target,"N:")){gsize n;guchar *bytes=g_base64_decode(target+2,&n);gchar *name=g_strndup((char*)bytes,n);gboolean match=!g_strcmp0(name,candidate->name);g_free(bytes);g_free(name);return match;}
    return !strcmp(target,"A");
}
static gboolean query_overlap(Spawn *self,float x,float y,gboolean solid,const char *target,gboolean include_self){
    for(guint i=0;i<collision_query_spawns->len;i++){Spawn *o=g_ptr_array_index(collision_query_spawns,i);if((!solid||o->sprite.collision==1)&&query_target(o,self,target,include_self)&&collision_masks_overlap(&self->sprite.mask,x,y,&o->sprite.mask,o->x,o->y))return TRUE;}
    if(!strcmp(target,"A")&&collision_query_floor){CollisionMask *m=&self->sprite.mask;int ox=(int)floorf(x),oy=(int)floorf(y);for(int py=MAX(m->top,collision_query_height-24-oy);py<MIN(m->bottom,collision_query_height-oy);py++)for(int px=MAX(m->left,-ox);px<MIN(m->right,collision_query_width-ox);px++)if(m->bits[py*m->width+px])return TRUE;}
    return FALSE;
}
static double query_area(Spawn *self,float x,float y,gboolean solid){
    CollisionMask *m=&self->sprite.mask;int ox=(int)floorf(x),oy=(int)floorf(y);double total=0;
    for(guint i=0;i<collision_query_spawns->len;i++){Spawn *o=g_ptr_array_index(collision_query_spawns,i);CollisionMask *n=&o->sprite.mask;if(o->destroyed||o==self||!n->bits||(solid&&o->sprite.collision!=1))continue;int bx=(int)floorf(o->x),by=(int)floorf(o->y);
        for(int py=MAX(oy+m->top,by+n->top);py<MIN(oy+m->bottom,by+n->bottom);py++)for(int px=MAX(ox+m->left,bx+n->left);px<MIN(ox+m->right,bx+n->right);px++)if(m->bits[(py-oy)*m->width+px-ox]&&n->bits[(py-by)*n->width+px-bx])total++;
    }
    if(collision_query_floor)for(int py=MAX(m->top,collision_query_height-24-oy);py<MIN(m->bottom,collision_query_height-oy);py++)for(int px=MAX(m->left,-ox);px<MIN(m->right,collision_query_width-ox);px++)if(m->bits[py*m->width+px])total++;
    return total;
}
static gchar *collision_answer(const char *request){
    gchar **t=g_strsplit(request," ",0);double r[4]={0};gboolean valid=g_strv_length(t)==8;unsigned int index=valid?(unsigned int)g_ascii_strtoull(t[1],NULL,10):G_MAXUINT;
    double a=0,b=0,c=0,d=0;if(valid){a=g_ascii_strtod(t[3],NULL);b=g_ascii_strtod(t[4],NULL);c=g_ascii_strtod(t[5],NULL);d=g_ascii_strtod(t[6],NULL);valid=isfinite(a)&&isfinite(b)&&isfinite(c)&&isfinite(d)&&fabs(a)<=100000000&&fabs(b)<=100000000;}
    if(!valid||!collision_query_spawns||index>=collision_query_spawns->len){g_strfreev(t);return g_strdup("RESULT ERROR\n");}
    Spawn *s=g_ptr_array_index(collision_query_spawns,index);CollisionMask *m=&s->sprite.mask;const char *op=t[2],*target=t[7];
    if(s->destroyed){g_strfreev(t);return g_strdup("RESULT ERROR\n");}
    if(!m->bits&&!g_str_has_prefix(op,"position")&&!g_str_has_prefix(op,"wrap")){g_strfreev(t);return g_strdup("RESULT ERROR\n");}
    if(!strcmp(op,"free")||!strcmp(op,"empty")||!strcmp(op,"meeting"))r[0]=!strcmp(op,"meeting")?query_overlap(s,a,b,FALSE,target,FALSE):!query_overlap(s,a,b,!strcmp(op,"free"),"A",FALSE);
    else if(g_str_has_prefix(op,"position")){
        gboolean hit=FALSE;for(guint i=0;i<collision_query_spawns->len;i++){Spawn *o=g_ptr_array_index(collision_query_spawns,i);CollisionMask *n=&o->sprite.mask;int px=(int)floor(a)-(int)floorf(o->x),py=(int)floor(b)-(int)floorf(o->y);if(query_target(o,s,target,TRUE)&&n->bits&&px>=0&&py>=0&&px<n->width&&py<n->height&&n->bits[py*n->width+px]){hit=TRUE;break;}}
        r[0]=!strcmp(op,"positionEmpty")?!hit:hit;
    }else if(!strcmp(op,"distancePoint")){
        double left=floorf(s->x)+m->left,right=floorf(s->x)+m->right,top=floorf(s->y)+m->top,bottom=floorf(s->y)+m->bottom;r[0]=hypot(MAX(MAX(left-a,0),a-right),MAX(MAX(top-b,0),b-bottom));
    }else if(!strcmp(op,"distanceObject")){
        r[0]=-1;for(guint i=0;i<collision_query_spawns->len;i++){Spawn *o=g_ptr_array_index(collision_query_spawns,i);CollisionMask *n=&o->sprite.mask;if(!n->bits||!query_target(o,s,target,FALSE))continue;double dx=MAX(MAX(floorf(o->x)+n->left-floorf(s->x)-m->right,0),floorf(s->x)+m->left-floorf(o->x)-n->right),dy=MAX(MAX(floorf(o->y)+n->top-floorf(s->y)-m->bottom,0),floorf(s->y)+m->top-floorf(o->y)-n->bottom),distance=hypot(dx,dy);if(r[0]<0||distance<r[0])r[0]=distance;}
    }else if(!strcmp(op,"random")){
        r[0]=a;r[1]=b;int cols=c>0?(int)floor(MAX(0,collision_query_width-m->right)/c)+1:0,rows=d>0?(int)floor(MAX(0,collision_query_height-m->bottom)/d)+1:0;
        if(cols>0&&rows>0&&m->right<=collision_query_width&&m->bottom<=collision_query_height)for(int attempt=0;attempt<256;attempt++){float x=g_random_int_range(0,cols)*c,y=g_random_int_range(0,rows)*d;if(!query_overlap(s,x,y,TRUE,"A",FALSE)){r[0]=x;r[1]=y;r[2]=1;break;}}
    }else if(g_str_has_prefix(op,"wrap")){
        r[0]=a;r[1]=b;double widths[2]={collision_query_width+2*c,collision_query_height+2*c};if(strcmp(op,"wrapY")&&strcmp(op,"wrapNone")&&(a< -c||a>collision_query_width+c))r[0]=fmod(fmod(a+c,widths[0])+widths[0],widths[0])-c;if(strcmp(op,"wrapX")&&strcmp(op,"wrapNone")&&(b< -c||b>collision_query_height+c))r[1]=fmod(fmod(b+c,widths[1])+widths[1],widths[1])-c;
    }else if(g_str_has_prefix(op,"contact")||g_str_has_prefix(op,"outside")){
        gboolean outside=g_str_has_prefix(op,"outside"),solid=g_str_has_suffix(op,"Solid"),blocked=query_overlap(s,a,b,solid,"A",FALSE);r[0]=a;r[1]=b;
        if(blocked==outside){double limit=d<0?65536:MIN(d,65536),angle=fmod(c,360)*G_PI/180,dx=cos(angle),dy=-sin(angle);for(double distance=MIN(1,limit);distance>0&&distance<=limit;){double x=a+dx*distance,y=b+dy*distance;gboolean hit=query_overlap(s,x,y,solid,"A",FALSE);if(!outside&&hit)break;r[0]=x;r[1]=y;if(outside&&!hit)break;if(distance==limit)break;distance=MIN(distance+1,limit);}}
    }else if(g_str_has_prefix(op,"bounce")){
        gboolean solid=strstr(op,"Solid")!=NULL,advanced=strstr(op,"Advanced")!=NULL;double dt=1.0/60,dx=c*dt,dy=d*dt;double scale=MAX(1,MAX(fabs(dx),fabs(dy))/16);dx/=scale;dy/=scale;r[0]=c;r[1]=d;
        if(query_overlap(s,a+dx,b+dy,solid,"A",FALSE)){
            r[2]=1;double nx=0,ny=0;if(advanced){nx=query_area(s,a+dx+1,b+dy,solid)-query_area(s,a+dx-1,b+dy,solid);ny=query_area(s,a+dx,b+dy+1,solid)-query_area(s,a+dx,b+dy-1,solid);}
            if(advanced&&hypot(nx,ny)>.0001){double length=hypot(nx,ny);nx/=length;ny/=length;double dot=c*nx+d*ny;r[0]=c-2*dot*nx;r[1]=d-2*dot*ny;}
            else{gboolean bx=query_overlap(s,a+dx,b,solid,"A",FALSE),by=query_overlap(s,a,b+dy,solid,"A",FALSE);if(bx||!by)r[0]=-c;if(by||!bx)r[1]=-d;}
        }
    }else{g_strfreev(t);return g_strdup("RESULT ERROR\n");}
    gchar values[4][G_ASCII_DTOSTR_BUF_SIZE];for(int i=0;i<4;i++)g_ascii_dtostr(values[i],sizeof(values[i]),r[i]);gchar *answer=g_strdup_printf("RESULT %s %s %s %s\n",values[0],values[1],values[2],values[3]);g_strfreev(t);return answer;
}
#endif
