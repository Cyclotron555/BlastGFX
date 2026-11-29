#include "blastgfx_physics2d.h"
#include <box2d/box2d.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>

struct blastgfx_world2d {
    b2WorldId id;
    b2BodyId *bodies;
    int count;
    int capacity;
};

blastgfx_world2d *blastgfx_world2d_create(float gx, float gy)
{
    if (!isfinite(gx) || !isfinite(gy)) return NULL;
    blastgfx_world2d *world = calloc(1, sizeof(*world));
    if (!world) return NULL;
    b2WorldDef def = b2DefaultWorldDef();
    def.gravity = (b2Vec2){gx, gy};
    world->id = b2CreateWorld(&def);
    if (B2_IS_NULL(world->id)) { free(world); return NULL; }
    return world;
}

void blastgfx_world2d_destroy(blastgfx_world2d *world)
{
    if (!world) return;
    b2DestroyWorld(world->id);
    free(world->bodies);
    free(world);
}

int blastgfx_world2d_add_box(blastgfx_world2d *world, float x, float y, float width, float height, int dynamic)
{
    if (!world || !isfinite(x) || !isfinite(y) || !isfinite(width) ||
        !isfinite(height) || width <= 0 || height <= 0 || world->count == INT_MAX) return -1;
    if (world->count == world->capacity) {
        if (world->capacity > INT_MAX / 2) return -1;
        int capacity = world->capacity ? world->capacity * 2 : 16;
        b2BodyId *bodies = realloc(world->bodies, (size_t)capacity * sizeof(*bodies));
        if (!bodies) return -1;
        world->bodies = bodies;
        world->capacity = capacity;
    }
    b2BodyDef def = b2DefaultBodyDef();
    def.type = dynamic ? b2_dynamicBody : b2_staticBody;
    def.position = (b2Vec2){x, y};
    b2BodyId body = b2CreateBody(world->id, &def);
    b2Polygon polygon = b2MakeBox(width * 0.5f, height * 0.5f);
    b2ShapeDef shape = b2DefaultShapeDef();
    b2CreatePolygonShape(body, &shape, &polygon);
    world->bodies[world->count] = body;
    return world->count++;
}

int blastgfx_world2d_step(blastgfx_world2d *world, float seconds)
{
    if (!world || !isfinite(seconds) || seconds <= 0.0f || seconds > 1.0f) return 0;
    b2World_Step(world->id, seconds, 4);
    return 1;
}

int blastgfx_world2d_position(blastgfx_world2d *world, int body, float *x, float *y)
{
    if (!world || body < 0 || body >= world->count || !x || !y) return 0;
    b2Vec2 pos = b2Body_GetPosition(world->bodies[body]);
    *x = pos.x;
    *y = pos.y;
    return 1;
}
