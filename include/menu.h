//
// Created by Benjamin on 28/11/2026.
//

#ifndef P1_PROJECT_MENU_H
#define P1_PROJECT_MENU_H

#define ZOOM_MIN 0.1f
#define ZOOM_MAX 32.0f
#define PAN_PADDING 0.0f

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

typedef struct
{
    int initialized;
    int node_count;
    struct nk_vec2* node_positions;
    struct nk_rect node_bounds;
    float node_radius;
    struct nk_color node_colors[3];
    struct nk_vec2 pan;
    float zoom;
    nk_bool is_panning;
    nk_bool zoom_radius_effect;
} graph_menu_t;
extern graph_menu_t simulation_menu_state;

struct nk_vec2 to_screen(struct nk_context* ctx, struct nk_vec2 world, const graph_menu_t* menu);
struct nk_vec2 to_world(struct nk_context* ctx, struct nk_vec2 screen, const graph_menu_t* menu);

void simulation_menu(struct gui *gui);
void parameters_menu(struct gui *gui);
void controls_menu(struct gui *gui);
void initialize_simulation_state();
void graph_view_build(graph_menu_t* menu, model_parameters_t* parameters, struct nk_rect area);
void graph_view_free(graph_menu_t* menu);
#endif //P1_PROJECT_MENU_H
