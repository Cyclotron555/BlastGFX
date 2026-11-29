#ifndef BlastGFX_SPRITE_GRID_H
#define BlastGFX_SPRITE_GRID_H
#include <glib.h>
#include <math.h>
/* Infer full cells rather than the changing silhouette bounds of a walk cycle.
   Strong alpha projections suppress faint generation/export fringes. */
static gboolean sprite_grid_axis(const int *density,int length,int *cell) {
    int peak=0; for(int i=0;i<length;i++) peak=MAX(peak,density[i]);
    if(!peak) return FALSE;
    double best=0; int winner=0;
    for(int n=2;n<=64;n++) {
        if(length%n) continue;
        int step=length/n; if(step<8) continue;
        double score=0; gboolean valid=TRUE;
        for(int k=0;k<n;k++) {
            int first=-1,last=-1,mass=0;
            for(int i=k*step;i<(k+1)*step;i++) {
                mass+=density[i];
                if(density[i]>MAX(1,peak/30)) { if(first<0) first=i; last=i; }
            }
            if(first<0 || mass<peak*2) { valid=FALSE; break; }
            double center=(first+last+1)*0.5;
            double error=fabs(center-(k+0.5)*step)/step;
            if(error>0.22) { valid=FALSE; break; }
            score+=1.0-error*3.0;
        }
        if(!valid) continue;
        for(int k=1;k<n;k++) {
            int boundary=k*step, radius=MAX(1,step/80),sum=G_MAXINT;
            /* Hand-packed and generated art may drift slightly inside a cell. */
            for(int shift=-step/6;shift<=step/6;shift++) {
                int local=0;
                for(int j=boundary+shift-radius;j<=boundary+shift+radius;j++) local+=density[j];
                sum=MIN(sum,local);
            }
            double ratio=(double)sum/((radius*2+1)*peak);
            if(ratio>0.12) { valid=FALSE; break; }
            score-=ratio*4;
        }
        score/=n;
        if(valid && score>=best-0.12) { best=score; winner=step; }
    }
    if(!winner || best<0.45) return FALSE;
    *cell=winner; return TRUE;
}
#endif
