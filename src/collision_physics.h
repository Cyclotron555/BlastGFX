#ifndef BLASTGFX_COLLISION_PHYSICS_H
#define BLASTGFX_COLLISION_PHYSICS_H
#include <box2d/box2d.h>
#include "collision_mask.h"
static b2Polygon mask_physics_polygon(const CollisionMask *m) {
    if(m->vertex_count>=3){b2Vec2 v[8];for(int i=0;i<m->vertex_count;i++)v[i]=(b2Vec2){m->vertices[2*i]/100,m->vertices[2*i+1]/100};b2Hull h=b2ComputeHull(v,m->vertex_count);if(h.count>=3)return b2MakePolygon(&h,0);}
    b2Vec2 points[8]={0}; float best[8]; for(int k=0;k<8;k++) best[k]=-1e30f;
    const float dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};
    for(int y=0;y<m->height;y++) for(int x=0;x<m->width;x++) if(m->bits[y*m->width+x]) {
        for(int k=0;k<8;k++) {
            float px=x+(dx[k]>0 ? 1 : 0),py=y+(dy[k]>0 ? 1 : 0),v=px*dx[k]+py*dy[k];
            if(v>best[k]) { best[k]=v;points[k]=(b2Vec2){px/100,py/100}; }
        }
    }
    b2Hull hull=b2ComputeHull(points,8);
    if(hull.count>=3) return b2MakePolygon(&hull,0);
    return b2MakeOffsetBox(MAX(1,m->right-m->left)/200.0f,MAX(1,m->bottom-m->top)/200.0f,(b2Vec2){(m->left+m->right)/200.0f,(m->top+m->bottom)/200.0f},b2Rot_identity);
}
#endif
