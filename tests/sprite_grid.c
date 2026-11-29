#include <math.h>
#include <gdk-pixbuf/gdk-pixbuf.h>
#include "../src/sprite_grid.h"
int main(int argc,char **argv) {
    g_assert_cmpint(argc,==,2);
    GdkPixbuf *im=gdk_pixbuf_new_from_file(argv[1],NULL); g_assert_nonnull(im);
    int w=gdk_pixbuf_get_width(im),h=gdk_pixbuf_get_height(im),stride=gdk_pixbuf_get_rowstride(im),ch=gdk_pixbuf_get_n_channels(im);
    int *x=g_new0(int,w),*y=g_new0(int,h),fw=0,fh=0;
    const guchar *p=gdk_pixbuf_read_pixels(im);
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) if(p[j*stride+i*ch+3]>=128) { x[i]++; y[j]++; }
    g_assert_true(sprite_grid_axis(x,w,&fw)); g_assert_true(sprite_grid_axis(y,h,&fh));
    g_assert_cmpint(fw,==,137); g_assert_cmpint(fh,==,136);
    int empty[128]={0}; g_assert_false(sprite_grid_axis(empty,128,&fw));
    for(int i=0;i<128;i++) empty[i]=20;
    g_assert_false(sprite_grid_axis(empty,128,&fw));
    int varied[240]={0};
    for(int k=0;k<6;k++) for(int i=k*40+8;i<k*40+30+(k%3);i++) varied[i]=25;
    g_assert_true(sprite_grid_axis(varied,240,&fw)); g_assert_cmpint(fw,==,40);
    g_free(x); g_free(y); g_object_unref(im); return 0;
}
