#include "blastgfx.h"
#include <SDL3/SDL.h>

static SDL_Window *window;
static int running;

int blastgfx_open(const char *title, int width, int height)
{
    if (window) {
        SDL_SetError("A BlastGFX window is already open");
        return 0;
    }
    if (!title || width <= 0 || height <= 0) {
        SDL_SetError("A title and positive window dimensions are required");
        return 0;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) return 0;
    window = SDL_CreateWindow(title, width, height, SDL_WINDOW_RESIZABLE);
    if (!window) {
        SDL_Quit();
        return 0;
    }
    running = 1;
    return 1;
}

int blastgfx_poll(void)
{
    SDL_Event event;
    if (!window) return 0;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED)
            running = 0;
    }
    return running;
}

void blastgfx_close(void)
{
    if (!window) return;
    SDL_DestroyWindow(window);
    window = NULL;
    running = 0;
    SDL_Quit();
}

const char *blastgfx_error(void) { return SDL_GetError(); }
