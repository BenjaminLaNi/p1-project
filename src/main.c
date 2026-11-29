#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "gui.h"

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv)
{
    gui_t *gui;

    (void)argc;
    (void)argv;

    gui = gui_create();
    if (!gui) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to create GUI: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    *appstate = gui;
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (!gui_handle_event(appstate, event)) {
        return SDL_APP_SUCCESS;
    }
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    gui_frame(appstate);
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    (void)result;
    gui_destroy(appstate);
}
