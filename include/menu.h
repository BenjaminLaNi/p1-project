//
// Created by Benjamin on 28/11/2026.
//
#include <SDL3_ttf/SDL_ttf.h>
#ifndef P1_PROJECT_MENU_H
#define P1_PROJECT_MENU_H

#define ZOOM_MIN 0.1f
#define ZOOM_MAX 32.0f
#define PAN_PADDING 0.0f
#define CIRCLE_SEGMENTS 12
#define TEXTURE_SCALE 2.0f
#define DRAG_THRESHOLD 20.f

struct gui;
typedef struct
{
    struct nk_rect bounds;
    node_t* node;
    struct nk_color color;
    unsigned int id;
    int edge_count;
} graph_node_t;

typedef struct
{
    struct nk_vec2 node_a_pos;
    struct nk_vec2 node_b_pos;
    edge_t* edge;
    struct nk_color color;
    unsigned int id;
    int node_a_id;
    int node_b_id;
} graph_edge_t;


typedef enum
{
    SELECTION_NONE,
    SELECTION_NODE,
    SELECTION_EDGE
} selection_kind_e;

typedef struct
{
    struct nk_rect node_bounds;
    struct nk_rect tex_world;
    struct nk_color node_colors[3];
    struct nk_color edge_gradient_color[2];
    struct nk_color edge_default_color;
    struct nk_color edge_transmission_color;
    struct nk_vec2* node_positions;
    SDL_Texture* tex;
    struct nk_vec2 pan;
    struct nk_vec2 press_pos;
    float node_radius;
    float zoom;
    int initialized;
    int node_count;
    int selected_id;
    selection_kind_e selection_kind;
    unsigned last_tick;
    nk_bool is_panning;
    nk_bool zoom_radius_effect;
    nk_bool should_rebuild_texture;
    nk_bool show_text;
} graph_menu_t;
extern graph_menu_t simulation_menu_state;

struct nk_vec2 to_screen(struct nk_context* ctx, struct nk_vec2 world, const graph_menu_t* menu);
struct nk_vec2 to_world(struct nk_context* ctx, struct nk_vec2 screen, const graph_menu_t* menu);
struct nk_vec2 world_to_tex(struct nk_vec2 world, const graph_menu_t* menu);
selection_kind_e get_selection(struct gui* gui, struct nk_vec2 pos, float radius, float thickness, struct nk_vec2* node_positions, size_t size, int* p_id);

SDL_FColor nk_color_to_sdl(struct nk_color from);
void sdl_draw_line(SDL_Renderer* renderer, float x1, float y1, float x2, float y2, float thickness, SDL_FColor color);
void sdl_draw_filled_circle(SDL_Renderer* renderer, float center_x, float center_y, float radius, SDL_FColor color, int segments);
/*void sdl_draw_text(SDL_Renderer* renderer, TTF_TextEngine* text_engine, TTF_Font* font, float x, float y, const char* text, size_t length, SDL_Color
                   foreground, SDL_Color background);*/
void sdl_draw_outlined_text_texture(SDL_Renderer* renderer, SDL_Texture* tex, float x, float y, float w, float h);
SDL_FColor sdl_color_lerp(SDL_FColor a, SDL_FColor b, float t);

void simulation_menu(struct gui *gui);
void parameters_menu(struct gui *gui);
void controls_menu(struct gui *gui);
void inspector_menu(struct gui* gui);
void initialize_simulation_state();
void build_simulation_texture(struct gui* gui, struct nk_rect total_space);
void graph_view_build(graph_menu_t* menu, model_parameters_t* parameters, struct nk_rect area);
void graph_view_free(graph_menu_t* menu);
#endif //P1_PROJECT_MENU_H
