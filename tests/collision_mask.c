#include <glib.h>
#include "../src/collision_physics.h"
int main(int argc,char **argv) {
    g_assert_cmpint(argc,==,2);GdkPixbuf *p=gdk_pixbuf_new_from_file(argv[1],NULL);g_assert_nonnull(p);
    CollisionMask m=collision_mask_build(p,0,0,350,350,FALSE);
    g_assert_nonnull(m.bits);g_assert_false(m.bits[0]);g_assert_true(m.bits[180*350+180]);
    g_assert_true(collision_masks_overlap(&m,0,0,&m,0,0));g_assert_false(collision_masks_overlap(&m,0,0,&m,350,0));
    g_assert_false(collision_masks_overlap(&m,0,0,&m,290,290));
    b2Polygon polygon=mask_physics_polygon(&m);g_assert_cmpint(polygon.count,>=,3);g_assert_cmpint(polygon.count,<=,8);
    CollisionMask half=collision_mask_scaled(&m,.5f),twice=collision_mask_scaled(&m,2);
    g_assert_cmpint(half.width,==,175);g_assert_cmpint(twice.width,==,700);g_assert_true(half.bits[90*175+90]);g_assert_false(half.bits[0]);g_assert_true(twice.bits[360*700+360]);
    CollisionMask bad=collision_mask_scaled(&m,0);g_assert_null(bad.bits);bad=collision_mask_scaled(&m,NAN);g_assert_null(bad.bits);
    collision_mask_free(&half);collision_mask_free(&twice);
    GKeyFile *settings=g_key_file_new();g_key_file_set_string(settings,"Settings","Collision mask","Rectangle");g_key_file_set_integer(settings,"Settings","Mask left",50);g_key_file_set_integer(settings,"Settings","Mask top",60);g_key_file_set_integer(settings,"Settings","Mask right",150);g_key_file_set_integer(settings,"Settings","Mask bottom",160);
    CollisionMask custom=collision_mask_build_config(p,0,0,350,350,settings);g_assert_cmpint(custom.left,==,50);g_assert_cmpint(custom.top,==,60);g_assert_cmpint(custom.right,==,150);g_assert_cmpint(custom.bottom,==,160);g_assert_true(custom.bits[60*350+50]);g_assert_false(custom.bits[59*350+50]);collision_mask_free(&custom);
    g_key_file_set_string(settings,"Settings","Collision mask","Ellipse");custom=collision_mask_build_config(p,0,0,350,350,settings);g_assert_false(custom.bits[60*350+50]);g_assert_true(custom.bits[110*350+100]);b2Polygon custom_poly=mask_physics_polygon(&custom);g_assert_cmpint(custom_poly.count,>=,3);for(int i=0;i<custom_poly.count;i++){g_assert_cmpfloat(custom_poly.vertices[i].x,>=,.5f);g_assert_cmpfloat(custom_poly.vertices[i].x,<=,1.5f);}collision_mask_free(&custom);
    g_key_file_set_string(settings,"Settings","Collision mask","Alpha");custom=collision_mask_build_config(p,0,0,350,350,settings);for(int y=0;y<350;y++)for(int x=0;x<350;x++)g_assert_cmpint(custom.bits[y*350+x],==,(x>=50&&x<150&&y>=60&&y<160)?m.bits[y*350+x]:0);collision_mask_free(&custom);g_key_file_unref(settings);
    b2WorldDef wd=b2DefaultWorldDef();wd.gravity=(b2Vec2){0,9.81f};b2WorldId w=b2CreateWorld(&wd);
    b2BodyDef bd=b2DefaultBodyDef();bd.position=(b2Vec2){0,5};b2BodyId ground=b2CreateBody(w,&bd);
    b2ShapeDef sd=b2DefaultShapeDef();b2Polygon floor=b2MakeOffsetBox(10,.1f,(b2Vec2){1.75f,0},b2Rot_identity);b2CreatePolygonShape(ground,&sd,&floor);
    bd.type=b2_dynamicBody;bd.position=(b2Vec2){0,0};bd.fixedRotation=true;b2BodyId berry=b2CreateBody(w,&bd);b2CreatePolygonShape(berry,&sd,&polygon);
    for(int i=0;i<360;i++) b2World_Step(w,1.0f/60,4);
    b2Vec2 pos=b2Body_GetPosition(berry);g_assert_cmpfloat(pos.y,>,.5f);g_assert_cmpfloat(pos.y,<,4.0f);
    g_assert_cmpfloat(fabsf(b2Body_GetLinearVelocity(berry).y),<,.05f);
    b2MouseJointDef grab=b2DefaultMouseJointDef();grab.bodyIdA=ground;grab.bodyIdB=berry;grab.target=(b2Vec2){pos.x+1.75f,pos.y+1.75f};grab.maxForce=1000*b2Body_GetMass(berry);grab.hertz=5;grab.dampingRatio=.9f;
    b2JointId joint=b2CreateMouseJoint(w,&grab);b2Body_SetAwake(berry,true);b2MouseJoint_SetTarget(joint,(b2Vec2){pos.x+1.75f,pos.y-.5f});
    for(int i=0;i<120;i++)b2World_Step(w,1.0f/60,4);
    g_assert_cmpfloat(b2Body_GetPosition(berry).y,<,pos.y-1);b2DestroyJoint(joint);float lifted=b2Body_GetPosition(berry).y;
    for(int i=0;i<60;i++)b2World_Step(w,1.0f/60,4);
    g_assert_cmpfloat(b2Body_GetPosition(berry).y,>,lifted+.5f);
    b2DestroyWorld(w);collision_mask_free(&m);g_object_unref(p);g_print("PASS: PNG alpha mask, overlap, convex physics hull and resting contact\n");return 0;
}
