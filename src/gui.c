//
// Created by Benjamin on 28/11/2026.
//

#define NK_IMPLEMENTATION
#include "gui.h"
#define NK_SDL3_RENDERER_IMPLEMENTATION
#include "demo/sdl3_renderer/nuklear_sdl3_renderer.h"

#include "menu.h"
#include <stdlib.h>

char *nk_sdl_dtoa(char *str, double d)
{
    SDL_assert(str);
    if (!str) {
        return NULL;
    }
    (void)SDL_snprintf(str, 64, "%.17g", d);
    return str;
}

#define WINDOW_WIDTH 1275
#define WINDOW_HEIGHT 800
#define WINDOW_TITLE "Epidemic Model"

static void gui_setup_font(gui_t *gui, float font_scale)
{
    struct nk_font_atlas *atlas;
    struct nk_font_config config = nk_font_config(0);

    atlas = nk_sdl_font_stash_begin(gui->ctx);
    gui->regular_font = nk_font_atlas_add_default(atlas, 13.0f * font_scale, &config);
    gui->larger_font = nk_font_atlas_add_default(atlas, 20 * font_scale, &config);
    nk_sdl_font_stash_end(gui->ctx);

    gui->regular_font->handle.height /= font_scale;
    gui->larger_font->handle.height /= font_scale;
    nk_style_set_font(gui->ctx, &gui->regular_font->handle);
    gui->aa = NK_ANTI_ALIASING_ON;
}

static void gui_draw(gui_t *gui)
{
    struct nk_context *ctx = gui->ctx;

    if (nk_begin(ctx, "Simulation", nk_rect(25, 25, 915, 625),
                 NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
                 NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE | NK_WINDOW_NO_SCROLLBAR))
    {
        simulation_menu(gui);
    }
    nk_end(ctx);

    if (nk_begin(ctx, "Configuration", nk_rect(950, 25, 300, 525),
                 NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
                 NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE))
    {
        parameters_menu(gui);
    }
    nk_end(ctx);

    if (nk_begin(ctx, "Statistics", nk_rect(950, 560, 300, 215), NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
                 NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE)) {
        statistics_menu(gui);
    }
    nk_end(ctx);

    if (nk_begin(ctx, "Simulation Controls", nk_rect(25, 660, 915, 115),NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
                 NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE))
    {
        controls_menu(gui);
    }
    nk_end(ctx);
}

gui_t *gui_create(void)
{
    gui_t *gui;
    float font_scale;
    int window_w;
    int window_h;

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS)) {
        return NULL;
    }

    gui = SDL_calloc(1, sizeof(*gui));
    if (!gui) {
        return NULL;
    }

    /* WINDOW_* are logical (Nuklear) sizes. Grow the OS window by the
     * display content scale so SetRenderScale still leaves a 1200x800 canvas. */
    font_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (font_scale <= 0.0f) {
        font_scale = 1.0f;
    }
    window_w = (int)SDL_lroundf((float)WINDOW_WIDTH * font_scale);
    window_h = (int)SDL_lroundf((float)WINDOW_HEIGHT * font_scale);

    if (!SDL_CreateWindowAndRenderer(WINDOW_TITLE, window_w, window_h,
                                     SDL_WINDOW_RESIZABLE, &gui->window, &gui->renderer)) {
        SDL_free(gui);
        return NULL;
    }

    if (!SDL_SetRenderVSync(gui->renderer, 1)) {
        SDL_Log("SDL_SetRenderVSync failed: %s", SDL_GetError());
    }

    font_scale = SDL_GetWindowDisplayScale(gui->window);
    if (font_scale <= 0.0f) {
        font_scale = 1.0f;
    }
    SDL_SetRenderScale(gui->renderer, font_scale, font_scale);

    gui->bg.r = 0.10f;
    gui->bg.g = 0.18f;
    gui->bg.b = 0.24f;
    gui->bg.a = 1.0f;

    gui->pinch_scale = 1.0f;

    gui->ctx = nk_sdl_init(gui->window, gui->renderer, nk_sdl_allocator());
    gui->playback = playback_create(SDL_GetTicksNS());
    gui->multiplier_popup = nk_false;
    gui_setup_font(gui, font_scale);
    nk_input_begin(gui->ctx);
    return gui;
}

void gui_destroy(gui_t *gui)
{
    if (!gui) {
        return;
    }
    graph_view_free(&simulation_menu_state);
    if (gui->model_params) {
        FreeModel(gui->model_params);
        free(gui->model_params);
        gui->model_params = NULL;
    }
    if (gui->ctx) {
        nk_input_end(gui->ctx);
        nk_sdl_shutdown(gui->ctx);
    }
    if (gui->renderer) {
        SDL_DestroyRenderer(gui->renderer);
    }
    if (gui->window) {
        SDL_DestroyWindow(gui->window);
    }
    if (gui->playback.checkpoint_count != 0)
    {
        for (int i = 0; i < gui->playback.checkpoint_count; i++)
        {
            FreeSnapshot(&gui->playback.checkpoints[i]);
        }
        FreeSnapshot(&gui->playback.frontier_snapshot);
    }
    free(gui->playback.checkpoints);
    gui->playback.checkpoints = NULL;
    SDL_free(gui);
}

int gui_handle_event(gui_t *gui, SDL_Event *event)
{
    gui->space_down = nk_false;
    switch (event->type) {
    case SDL_EVENT_QUIT:
        return 0;
    case SDL_EVENT_KEY_DOWN:
        if (event->key.key == SDLK_Q && (event->key.mod & SDL_KMOD_CTRL)) {
            return 0;
        }
        if (event->key.key == SDLK_SPACE)
            gui->space_down = nk_true;
        break;
    case SDL_EVENT_PINCH_UPDATE:
        if (event->pinch.scale > 0.f)
            gui->pinch_scale *= event->pinch.scale;
        break;
    default:
        break;
    }

    SDL_ConvertEventToRenderCoordinates(gui->renderer, event);
    nk_sdl_handle_event(gui->ctx, event);
    return 1;
}

void gui_frame(gui_t *gui)
{
    nk_input_end(gui->ctx);
    playback_update(gui->model_params, &gui->playback, SDL_GetTicksNS());
    gui_draw(gui);

    SDL_SetRenderDrawColorFloat(gui->renderer, gui->bg.r, gui->bg.g, gui->bg.b, gui->bg.a);
    SDL_RenderClear(gui->renderer);
    nk_sdl_render(gui->ctx, gui->aa);
    nk_sdl_update_TextInput(gui->ctx);
    SDL_RenderPresent(gui->renderer);

    nk_input_begin(gui->ctx);
}
