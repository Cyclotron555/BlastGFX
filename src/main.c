#include "blastgfx.h"
#include <stdio.h>
#include <SDL3/SDL.h>

int main(void)
{
    if (!blastgfx_open("BlastGFX Engine", 960, 600)) {
        fprintf(stderr, "Could not open window: %s\n", blastgfx_error());
        return 1;
    }
    while (blastgfx_poll()) SDL_Delay(16);
    blastgfx_close();
    return 0;
}
