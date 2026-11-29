#ifndef BlastGFX_PHYSICS2D_H
#define BlastGFX_PHYSICS2D_H
#include "blastgfx.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct blastgfx_world2d blastgfx_world2d;
/* The world owns its bodies; indices remain valid until the world is destroyed. */
BlastGFX_API blastgfx_world2d *blastgfx_world2d_create(float gravity_x, float gravity_y);
BlastGFX_API void blastgfx_world2d_destroy(blastgfx_world2d *world);
/* Returns a nonnegative body index, or -1 on invalid input/allocation failure. */
BlastGFX_API int blastgfx_world2d_add_box(blastgfx_world2d *world, float x, float y,
                                 float width, float height, int dynamic);
BlastGFX_API int blastgfx_world2d_step(blastgfx_world2d *world, float seconds);
BlastGFX_API int blastgfx_world2d_position(blastgfx_world2d *world, int body, float *x, float *y);
#ifdef __cplusplus
}
#endif
#endif
