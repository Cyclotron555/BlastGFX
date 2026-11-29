#ifndef BLASTGFX_COLLISION_MASK_H
#define BLASTGFX_COLLISION_MASK_H
#include <gdk-pixbuf/gdk-pixbuf.h>
#include <math.h>
typedef struct { int width,height,left,top,right,bottom; guchar *bits; } CollisionMask;
static void collision_mask_free(CollisionMask *m) { g_free(m->bits); *m=(CollisionMask){0}; }
static CollisionMask collision_mask_build(GdkPixbuf *image,int ox,int oy,int width,int height,gboolean rectangle) {
    CollisionMask m={0}; if(!image || width<1 || height<1 || (gint64)width*height>16777216 || ox<0 || oy<0 || ox+width>gdk_pixbuf_get_width(image) || oy+height>gdk_pixbuf_get_height(image)) return m;
    m.width=width;m.height=height;m.left=width;m.top=height;m.bits=g_malloc0((gsize)width*height);
    int channels=gdk_pixbuf_get_n_channels(image),stride=gdk_pixbuf_get_rowstride(image);const guchar *pixels=gdk_pixbuf_read_pixels(image);
    for(int y=0;y<height;y++) for(int x=0;x<width;x++) {
        gboolean solid=rectangle || channels==3 || pixels[(oy+y)*stride+(ox+x)*channels+3]>=128;
        if(solid) { m.bits[y*width+x]=1;m.left=MIN(m.left,x);m.top=MIN(m.top,y);m.right=MAX(m.right,x+1);m.bottom=MAX(m.bottom,y+1); }
    }
    return m;
}
/* Editor and runner share these exact per-entity mask bounds/shapes. */
static CollisionMask collision_mask_build_config(GdkPixbuf *image,int ox,int oy,int width,int height,GKeyFile *settings){
    gchar *mode=settings?g_key_file_get_string(settings,"Settings","Collision mask",NULL):NULL;gboolean ellipse=g_strcmp0(mode,"Ellipse")==0;
    CollisionMask m=collision_mask_build(image,ox,oy,width,height,ellipse||g_strcmp0(mode,"Rectangle")==0);g_free(mode);if(!m.bits)return m;
    int left=settings?g_key_file_get_integer(settings,"Settings","Mask left",NULL):0,top=settings?g_key_file_get_integer(settings,"Settings","Mask top",NULL):0;
    int right=settings?g_key_file_get_integer(settings,"Settings","Mask right",NULL):0,bottom=settings?g_key_file_get_integer(settings,"Settings","Mask bottom",NULL):0;
    left=CLAMP(left,0,width);top=CLAMP(top,0,height);right=right<=0?width:CLAMP(right,left,width);bottom=bottom<=0?height:CLAMP(bottom,top,height);
    m.left=width;m.top=height;m.right=m.bottom=0;double rx=(right-left)/2.0,ry=(bottom-top)/2.0,cx=left+rx,cy=top+ry;
    for(int y=0;y<height;y++)for(int x=0;x<width;x++){gboolean solid=m.bits[y*width+x]&&x>=left&&x<right&&y>=top&&y<bottom;if(solid&&ellipse){double dx=(x+.5-cx)/rx,dy=(y+.5-cy)/ry;solid=dx*dx+dy*dy<=1;}m.bits[y*width+x]=solid;if(solid){m.left=MIN(m.left,x);m.top=MIN(m.top,y);m.right=MAX(m.right,x+1);m.bottom=MAX(m.bottom,y+1);}}
    return m;
}
static gboolean collision_masks_overlap(const CollisionMask *a,float ax,float ay,const CollisionMask *b,float bx,float by) {
    if(!a->bits || !b->bits || !isfinite(ax) || !isfinite(ay) || !isfinite(bx) || !isfinite(by)) return FALSE;
    if(fabsf(ax)>100000000 || fabsf(ay)>100000000 || fabsf(bx)>100000000 || fabsf(by)>100000000) return FALSE;
    int x1=(int)floorf(ax),y1=(int)floorf(ay),x2=(int)floorf(bx),y2=(int)floorf(by);
    int left=MAX(x1+a->left,x2+b->left),top=MAX(y1+a->top,y2+b->top),right=MIN(x1+a->right,x2+b->right),bottom=MIN(y1+a->bottom,y2+b->bottom);
    for(int y=top;y<bottom;y++) for(int x=left;x<right;x++) if(a->bits[(y-y1)*a->width+x-x1] && b->bits[(y-y2)*b->width+x-x2]) return TRUE;
    return FALSE;
}
#endif
