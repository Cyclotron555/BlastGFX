/* Exercise the real native/C# bridge without opening a graphics window. */
#define main blastgfx_preview_main
#include "../src/level_runner.c"
#undef main

static void near(float actual,float expected) { g_assert_cmpfloat(fabsf(actual-expected),<,0.01f); }
int main(int argc,char **argv) {
    g_assert_cmpint(argc,==,2);
    GPtrArray *spawns=g_ptr_array_new_with_free_func(spawn_free);
    GError *error=NULL; gboolean has_script=FALSE;
    g_assert_true(level_creation_requests(argv[1],"l1",spawns,&has_script,&error));
    g_assert_no_error(error); g_assert_true(has_script); g_assert_cmpuint(spawns->len,==,1);
    Spawn *player=g_ptr_array_index(spawns,0); g_assert_true(player->scripted);
    near(player->x,100); near(player->y,250);
    g_assert_true(script_frame(spawns,.1,FALSE," D:79:1",&error)); near(player->x,120);g_assert_true(player->has_sprite_alpha);near(player->sprite_alpha,1);near(player->sprite_scale,.75f);near(player->physics_scale,.75f);g_assert_true(player->has_animation_speed);near(player->animation_speed,.5f);
    g_assert_true(script_frame(spawns,.1,FALSE,"",&error)); near(player->x,140);
    g_assert_true(script_frame(spawns,.1,FALSE," U:79:1.4 D:81:1.4",&error)); near(player->x,140); near(player->y,270);
    g_assert_true(script_frame(spawns,.1,TRUE,"",&error)); near(player->y,270);
    g_assert_true(script_frame(spawns,.1,FALSE," D:20:2 U:20:2.1",&error)); near(player->x,140);
    g_assert_no_error(error);
    // Native collision corrections must reach the script before the next Step.
    player->x=80;
    g_assert_true(script_frame(spawns,.1,TRUE,"",&error)); near(player->x,80);
    stop_scripts(); g_assert_null(script_process);
    GdkPixbuf *pix=gdk_pixbuf_new(GDK_COLORSPACE_RGB,TRUE,8,10,10);gdk_pixbuf_fill(pix,0xffffffff);
    Spawn *wall=g_new0(Spawn,1);wall->name=g_strdup("wall");wall->x=20;wall->sprite.collision=1;wall->sprite.mask=collision_mask_build(pix,0,0,10,10,FALSE);
    player->sprite.mask=collision_mask_build(pix,0,0,10,10,FALSE);player->sprite.collision=1;player->old_x=0;player->old_y=0;player->x=40;player->y=0;
    g_ptr_array_add(spawns,wall);resolve_regular(spawns,player);near(player->x,10);
    wall->sprite.collision=2;player->old_x=0;player->x=40;resolve_regular(spawns,player);near(player->x,40);
    collision_query_spawns=spawns;
    wall->sprite.collision=1;gchar *answer=collision_answer("QUERY 0 free 20 0 0 0 A");g_assert_true(g_str_has_prefix(answer,"RESULT 0 "));g_free(answer);
    answer=collision_answer("QUERY 0 meeting 20 0 0 0 I:1");g_assert_true(g_str_has_prefix(answer,"RESULT 1 "));g_free(answer);
    wall->sprite.collision=2;answer=collision_answer("QUERY 0 free 20 0 0 0 A");g_assert_true(g_str_has_prefix(answer,"RESULT 1 "));g_free(answer);
    answer=collision_answer("QUERY 0 empty 20 0 0 0 A");g_assert_true(g_str_has_prefix(answer,"RESULT 0 "));g_free(answer);
    wall->destroyed=TRUE;answer=collision_answer("QUERY 0 empty 20 0 0 0 A");g_assert_true(g_str_has_prefix(answer,"RESULT 1 "));g_free(answer);collision_query_spawns=NULL;
    g_object_unref(pix);
    g_ptr_array_unref(spawns);
    Spawn depth_front={.entity_depth=-10},depth_back={.entity_depth=100},depth_equal={.entity_depth=-10};DrawEntry order[]={{&depth_front,2},{&depth_back,0},{&depth_equal,1}};qsort(order,3,sizeof(DrawEntry),draw_entry_compare);g_assert_true(order[0].spawn==&depth_back);g_assert_true(order[1].spawn==&depth_equal);g_assert_true(order[2].spawn==&depth_front);
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");g_assert_true(SDL_Init(SDL_INIT_VIDEO));
    SDL_Window *test_window=SDL_CreateWindow("test",640,480,SDL_WINDOW_HIDDEN|SDL_WINDOW_RESIZABLE);g_assert_nonnull(test_window);display_attach(test_window,FALSE);
    gchar *reply=window_answer("WINDOW captionSet QmF0dGxlRHJvaWRz");g_assert_cmpstr(reply,==,"WINDOW 1\n");g_free(reply);g_assert_cmpstr(SDL_GetWindowTitle(test_window),==,"BattleDroids");
    reply=window_answer("WINDOW sizeSet 800 600");g_assert_cmpstr(reply,==,"WINDOW 1\n");g_free(reply);int ww,wh;SDL_GetWindowSize(test_window,&ww,&wh);g_assert_cmpint(ww,==,800);g_assert_cmpint(wh,==,600);
    SDL_Renderer *software=SDL_CreateRenderer(test_window,"software");g_assert_nonnull(software);SDL_Surface *white=SDL_CreateSurface(2,2,SDL_PIXELFORMAT_RGBA32);g_assert_nonnull(white);SDL_FillSurfaceRect(white,NULL,SDL_MapSurfaceRGBA(white,255,255,255,255));SDL_Texture *test_texture=SDL_CreateTextureFromSurface(software,white);g_assert_nonnull(test_texture);Layer alpha_layer={.texture=test_texture,.name="b1"};
    reply=window_answer("WINDOW backgroundAlpha YjE= 0.25");g_assert_cmpstr(reply,==,"WINDOW 1\n");g_free(reply);background_apply_alpha(&alpha_layer);float opacity;g_assert_true(SDL_GetTextureAlphaModFloat(test_texture,&opacity));near(opacity,.25f);
    reply=window_answer("WINDOW backgroundAlpha Kg== 1");g_assert_cmpstr(reply,==,"WINDOW 1\n");g_free(reply);background_apply_alpha(&alpha_layer);g_assert_true(SDL_GetTextureAlphaModFloat(test_texture,&opacity));near(opacity,1);
    reply=window_answer("WINDOW backgroundAlpha YjE= -1");g_assert_cmpstr(reply,==,"WINDOW 0\n");g_free(reply);g_clear_pointer(&background_alphas,g_hash_table_unref);background_all_alpha=-1;SDL_DestroyTexture(test_texture);SDL_DestroySurface(white);SDL_DestroyRenderer(software);
    display_embedded=TRUE;reply=window_answer("WINDOW sizeSet 900 700");g_assert_cmpstr(reply,==,"WINDOW 0\n");g_free(reply);g_assert_false(display_command("set",800,600,-1,-1));SDL_GetWindowSize(test_window,&ww,&wh);g_assert_cmpint(ww,==,800);
    reply=window_answer("WINDOW iconsSet 0");g_assert_cmpstr(reply,==,"WINDOW 0\n");g_free(reply);
    display_embedded=FALSE;g_assert_true(display_command("reset",0,0,0,0));SDL_GetWindowSize(test_window,&ww,&wh);g_assert_cmpint(ww,==,640);g_assert_cmpint(wh,==,480);
    SDL_DisplayMode mock={0};mock.w=1920;mock.h=1080;mock.format=SDL_PIXELFORMAT_XRGB8888;mock.refresh_rate=59.94f;
    g_assert_true(display_mode_matches(&mock,1920,1080,59.94,32));g_assert_false(display_mode_matches(&mock,1920,1080,60,32));g_assert_false(display_mode_matches(&mock,1920,1080,59.94,16));
    reply=display_answer("DISPLAY width nan 0 0 0");g_assert_cmpstr(reply,==,"DISPLAY ERROR\n");g_free(reply);
    SDL_DestroyWindow(test_window);display_window=NULL;SDL_Quit();
    GdkPixbuf *scale_pixels=gdk_pixbuf_new(GDK_COLORSPACE_RGB,TRUE,8,10,10);gdk_pixbuf_fill(scale_pixels,0xffffffff);
    b2WorldDef scaled_world_def=b2DefaultWorldDef();scaled_world_def.gravity=(b2Vec2){0,0};b2WorldId scaled_world=b2CreateWorld(&scaled_world_def);
    Spawn scaled={0};scaled.sprite.mask=collision_mask_build(scale_pixels,0,0,10,10,FALSE);scaled.sprite.physics=2;scaled.sprite_scale=2;scaled.physics_scale=1;
    b2BodyDef bd=b2DefaultBodyDef();bd.type=b2_dynamicBody;bd.fixedRotation=true;bd.position=(b2Vec2){2,3};bd.linearVelocity=(b2Vec2){4,5};scaled.body=b2CreateBody(scaled_world,&bd);b2ShapeDef sd=b2DefaultShapeDef();b2Polygon poly=mask_physics_polygon(&scaled.sprite.mask);b2CreatePolygonShape(scaled.body,&sd,&poly);float original_mass=b2Body_GetMass(scaled.body);
    g_assert_true(apply_sprite_scale(scaled_world,&scaled));g_assert_cmpint(scaled.sprite.mask.width,==,10);
    scaled.physics_scale=2;g_assert_true(apply_sprite_scale(scaled_world,&scaled));g_assert_cmpint(scaled.sprite.mask.width,==,20);near(b2Body_GetMass(scaled.body),original_mass*4);near(b2Body_GetPosition(scaled.body).x,2);near(b2Body_GetLinearVelocity(scaled.body).x,4);near(b2Body_GetLinearVelocity(scaled.body).y,5);
    scaled.physics_scale=.5f;g_assert_true(apply_sprite_scale(scaled_world,&scaled));g_assert_cmpint(scaled.sprite.mask.width,==,5);near(b2Body_GetMass(scaled.body),original_mass*.25f);
    scaled.physics_scale=1;g_assert_true(apply_sprite_scale(scaled_world,&scaled));g_assert_cmpint(scaled.sprite.mask.width,==,10);g_assert_cmpmem(scaled.sprite.mask.bits,100,scaled.sprite.original_mask.bits,100);
    scaled.sprite.circle=TRUE;scaled.sprite.bounciness=.85f;scaled.physics_scale=1.5f;g_assert_true(apply_sprite_scale(scaled_world,&scaled));
    b2ShapeId ball_shape;b2Body_GetShapes(scaled.body,&ball_shape,1);g_assert_cmpint(b2Shape_GetType(ball_shape),==,b2_circleShape);near(b2Shape_GetRestitution(ball_shape),.85f);
    b2Body_SetTransform(scaled.body,(b2Vec2){0,0},b2Rot_identity);b2Body_SetLinearVelocity(scaled.body,(b2Vec2){0,0});b2World_SetGravity(scaled_world,(b2Vec2){0,9.81f});
    b2BodyDef floor_def=b2DefaultBodyDef();floor_def.position=(b2Vec2){0,2};b2BodyId bounce_floor=b2CreateBody(scaled_world,&floor_def);b2Polygon floor_poly=b2MakeBox(3,.1f);b2CreatePolygonShape(bounce_floor,&sd,&floor_poly);
    gboolean fell=FALSE,bounced=FALSE;for(int frame=0;frame<240;frame++){b2World_Step(scaled_world,1.0f/60,4);float vy=b2Body_GetLinearVelocity(scaled.body).y;if(vy>1)fell=TRUE;if(fell&&vy<-.5f){bounced=TRUE;break;}}g_assert_true(bounced);
    player_masks_free(&scaled.sprite);b2DestroyWorld(scaled_world);g_object_unref(scale_pixels);
    Spawn animated={0};animated.sprite.first=1;animated.sprite.last=6;animated.sprite.fps=10;animated.sprite.loop=TRUE;animated.has_animation_speed=TRUE;animated.animation_speed=.5;
    spawn_animation_tick(&animated,.2);near(animated.animation,.1);animated.animation_speed=0;spawn_animation_tick(&animated,.2);near(animated.animation,.1);
    animated.animation_speed=2;spawn_animation_tick(&animated,.1);near(animated.animation,.3);animated.animation_speed=1;spawn_animation_tick(&animated,.4);near(animated.animation,.1);
    animated.sprite.loop=FALSE;animated.animation_speed=2;spawn_animation_tick(&animated,1);near(animated.animation,.6);spawn_animation_tick(&animated,1);near(animated.animation,.6);
    animated.sprite.loop=TRUE;animated.animation_speed=FLT_MAX;spawn_animation_tick(&animated,.1);g_assert_true(isfinite(animated.animation));g_assert_cmpfloat(animated.animation,<,.6);
    puts("PASS: native/C# startup, live movement, key release, focus reset and shutdown");
    return 0;
}
