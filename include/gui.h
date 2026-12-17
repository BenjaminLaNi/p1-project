//
// Created by Benjamin on 28/11/2026.
//

#ifndef P1_PROJECT_GUI_H
#define P1_PROJECT_GUI_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "model.h"
#include "nuklear_config.h"
#include "playback.h"

typedef struct gui {
    SDL_Texture *group_texts[AGE_GROUP_AMOUNT];
    struct nk_colorf bg;
    SDL_Window *window;
    SDL_Renderer *renderer;
    TTF_TextEngine* text_engine;
    TTF_Font* sdl_font;
    struct nk_context *ctx;
    model_parameters_t *model_params;
    struct nk_font* regular_font;
    struct nk_font* larger_font;
    playback_t playback;
    float pinch_scale;
    enum nk_anti_aliasing aa;
    nk_bool multiplier_popup;
    nk_bool space_down;
    nk_bool space_handled;
} gui_t;

static TTF_Font* open_ui_font(float ptsize);
gui_t *gui_create(void);
void gui_destroy(gui_t *gui);
/* Returns 0 when the window should close. */
int gui_handle_event(gui_t *gui, SDL_Event *event);
void gui_frame(gui_t *gui);

#endif //P1_PROJECT_GUI_H
