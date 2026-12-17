//
// Created by Benjamin on 28/11/2026.
//

#include "gui.h"
#include "menu.h"

#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "helper.h"

graph_menu_t simulation_menu_state;

typedef struct
{
    int initialized;
    model_config_t config;
} parameters_menu_t;

static parameters_menu_t parameters_menu_state;

static void initialize_parameters_state(void)
{
    parameters_menu_t *menu = &parameters_menu_state;
    if (menu->initialized) {
        return;
    }
    menu->config.age_group_multipliers [Child] = (age_group_multipliers_t){
        .transmission_multiplier = 1.25f,
        .recovery_multiplier = 1.5f,
        .edge_multiplier = 1.5f,
        .distance_multiplier = 1.5f
    };
    menu->config.age_group_multipliers [Young] = (age_group_multipliers_t){
        .transmission_multiplier = 1.15f,
        .recovery_multiplier = 1.25f,
        .edge_multiplier = 1.25f,
        .distance_multiplier = 1.2f
    };
    menu->config.age_group_multipliers [Adult] = (age_group_multipliers_t){
        .transmission_multiplier = 1.f,
        .recovery_multiplier = 1.f,
        .edge_multiplier = 1.f,
        .distance_multiplier = 1.0f
    };
    menu->config.age_group_multipliers [Senior] = (age_group_multipliers_t){
        .transmission_multiplier = 0.85f,
        .recovery_multiplier = 0.5f,
        .edge_multiplier = 0.5f,
        .distance_multiplier = 0.8f
    };
    menu->config.population_count = 50;
    menu->config.start_simulation_seed = 0;
    menu->config.transmission_probability = 100;
    menu->config.recovery_probability = 100;
    menu->config.min_ticks_infected = 5;
    menu->config.initial_edge_probability = 200;
    menu->config.edge_gain_probability = 100;
    menu->config.edge_loss_probability = 100;
    menu->config.min_edges = 5;
    menu->config.max_edges = 10;
    menu->config.min_distance = 5;
    menu->config.max_distance = 200;
    menu->config.distance_effect = 1.f;
    menu->config.patient_zero_count = 3;
    menu->initialized = 1;
}

void initialize_simulation_state()
{
    graph_menu_t* menu = &simulation_menu_state;
    if (!menu->initialized)
    {
        menu->node_count = 0;
        menu->pan = nk_vec2(0.f, 0.f);
        menu->press_pos = nk_vec2(-1, -1);
        menu->selected_id = -1;
        menu->selection_kind = SELECTION_NONE;
        menu->is_panning = nk_false;
        menu->zoom = 1.0f;
        menu->node_radius = 12.f;
        menu->initialized = 1;
        menu->last_tick = 0;
        menu->node_colors[Susceptible] = nk_rgb(0, 255, 0);
        menu->node_colors[Infected] = nk_rgb(255, 0, 0);
        menu->node_colors[Recovered] = nk_rgb(0, 0, 255);
        menu->edge_gradient_color[0] = nk_rgb(16, 163, 63);
        menu->edge_gradient_color[1] = nk_rgb(240, 50, 7);
        menu->edge_default_color = nk_rgb(100, 100, 100);
        menu->edge_transmission_color = nk_rgb(255,255,255);
        menu->node_positions = NULL;
        menu->node_bounds = nk_rect(0, 0, 0, 0);
        menu->zoom_radius_effect = nk_true;
        menu->tex = NULL;
        menu->should_rebuild_texture = nk_true;
        menu->show_text = nk_true;
    }
}

static void config_property(struct nk_context *ctx, const char *name, unsigned int *value, int min, int max, int step)
{
    int tmp = (int)*value;
    nk_property_int(ctx, name, min, &tmp, max, step, 1.0f);
    if (tmp < min) {
        tmp = min;
    }
    *value = (unsigned int)tmp;
}

static void config_property_float(struct nk_context *ctx, const char *name, float *value, float min, float max, float step)
{
    float tmp = (float)*value;
    nk_property_float(ctx, name, min, &tmp, max, step, 1.0f);
    if (tmp < min) {
        tmp = min;
    }
    *value = (float)tmp;
}


static void config_probability(struct nk_context *ctx, const char *name, unsigned int *value)
{
    float tmp = (float)*value / (float)PROBABILITY_FACTOR;
    nk_property_float(ctx, name, 0.0f, &tmp, 1.0f, 0.01f, 0.005f);
    if (tmp < 0.0f) {
        tmp = 0.0f;
    }
    if (tmp > 1.0f) {
        tmp = 1.0f;
    }
    *value = (unsigned int)(tmp * (float)PROBABILITY_FACTOR + 0.5f);
}

void simulation_menu(gui_t *gui)
{
    graph_menu_t* menu = &simulation_menu_state;
    initialize_simulation_state();
    struct nk_context *ctx = gui->ctx;
    const struct nk_input *in = &ctx->input;
    struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
    struct nk_rect total_space = nk_window_get_content_region(ctx);
    nk_bool context_press = nk_false;

    if (gui->model_params == NULL || gui->model_params->snapshot.node_count == 0)
    {
        nk_layout_row_dynamic(ctx, total_space.h, 1);
        nk_label(ctx, "Please Initialize Model...", NK_TEXT_CENTERED);
        return;
    }

    if (menu->tex && (menu->tex->h != (int)(TEXTURE_SCALE * total_space.h) || menu->tex->w != (int)(TEXTURE_SCALE * total_space.w)))
    {
        SDL_DestroyTexture(menu->tex);
        menu->tex = NULL;
    }

    if (menu->node_positions == NULL || menu->node_count != (int)gui->model_params->snapshot.node_count) {
        graph_view_build(menu, gui->model_params, total_space);
    }

    if (menu->tex == NULL)
    {
        menu->tex = SDL_CreateTexture(gui->renderer, SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_TARGET,  (int)(TEXTURE_SCALE * total_space.w), (int)(TEXTURE_SCALE * total_space.h));
        SDL_SetTextureBlendMode(menu->tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(menu->tex, SDL_SCALEMODE_LINEAR);
        menu->should_rebuild_texture = nk_true;
    }

    if (menu->last_tick != gui->playback.view_tick)
    {
        menu->should_rebuild_texture = nk_true;
    }

    if (menu->should_rebuild_texture)
    {
        build_simulation_texture(gui, total_space);
        menu->should_rebuild_texture = nk_false;
    }

    nk_layout_space_begin(ctx, NK_STATIC, total_space.h, 1);
    {
        if (menu->tex == NULL)
        {

        }
            struct nk_image img = nk_image_ptr(menu->tex);
        nk_draw_image(canvas, total_space, &img, nk_rgb(255, 255, 255));
        if (menu->selected_id != -1 && menu->selection_kind != SELECTION_NONE)
        {
            if (menu->selection_kind == SELECTION_NODE)
            {
                struct nk_vec2 center = world_to_tex(menu->node_positions[menu->selected_id], menu);
                center.x /= TEXTURE_SCALE;
                center.y /= TEXTURE_SCALE;
                center = nk_vec2_add(center, total_space);
                float r = menu->node_radius;
                if (menu->zoom_radius_effect)
                    r *= menu->zoom;
                nk_stroke_circle(canvas, nk_rect(center.x - r, center.y -r , r * 2.f, r * 2.f), 2.f, nk_rgb(255, 255, 255));
            }
            else if (menu->selection_kind == SELECTION_EDGE)
            {
                edge_t* edge = &gui->model_params->snapshot.edge_array[menu->selected_id];

                struct nk_vec2 a = world_to_tex(menu->node_positions[edge->node_a->id], menu);
                a.x /= TEXTURE_SCALE;
                a.y /= TEXTURE_SCALE;
                a = nk_vec2_add(a, total_space);
                struct nk_vec2 b = world_to_tex(menu->node_positions[edge->node_b->id], menu);
                b.x /= TEXTURE_SCALE;
                b.y /= TEXTURE_SCALE;
                b = nk_vec2_add(b, total_space);
                nk_stroke_line(canvas, a.x, a.y, b.x, b.y, 2.f, nk_rgb(255, 255, 255));
            }
        }

        if (nk_contextual_begin(ctx, 0, nk_vec2(200, 220), nk_window_get_bounds(ctx))) {
            nk_layout_row_dynamic(ctx, 25, 1);
            if (nk_contextual_item_symbol_label(ctx, menu->zoom_radius_effect ? NK_SYMBOL_X : NK_SYMBOL_NONE, " Zoom Affects Node Size", NK_TEXT_RIGHT))
            {
                menu->zoom_radius_effect = !menu->zoom_radius_effect;
                menu->should_rebuild_texture = nk_true;
                context_press = nk_true;
            }
            if (nk_contextual_item_symbol_label(ctx, menu->show_text ? NK_SYMBOL_X : NK_SYMBOL_NONE, "Show Node Group Label", NK_TEXT_RIGHT))
            {
                menu->show_text = !menu->show_text;
                menu->should_rebuild_texture = nk_true;
                context_press = nk_true;
            }
            nk_contextual_end(ctx);
        }
    }
    nk_layout_space_end(ctx);


    if (nk_input_is_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, total_space, 1) && !context_press)
    {
        if (menu->press_pos.x == -1 && menu->press_pos.y == -1)
            menu->press_pos = ctx->input.mouse.pos;
    }
    if (menu->press_pos.x != -1 || menu->press_pos.y != -1)
    {
        if (!menu->is_panning && (fabsf(menu->press_pos.x - ctx->input.mouse.pos.x) >= DRAG_THRESHOLD || fabsf(menu->press_pos.y - ctx->input.mouse.pos.y) >= DRAG_THRESHOLD))
            menu->is_panning = 1;
    }
    if (menu->is_panning)
    {
        if (!nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
        {
            menu->press_pos = nk_vec2(-1, -1);
            menu->is_panning = 0;
        }
        else
        {
            float r = menu->zoom_radius_effect ? menu->node_radius : menu->node_radius / menu->zoom;
            float left = menu->node_bounds.x - r;
            float top = menu->node_bounds.y - r;
            float right = left + menu->node_bounds.w + 2*r; //2*r to undo the first - r and apply + r;
            float bottom = top + menu->node_bounds.h + 2*r;
            menu->pan.x = clamp(menu->pan.x - in->mouse.delta.x,
                (left - PAN_PADDING) * menu->zoom - total_space.w,
                (right + PAN_PADDING) * menu->zoom);
            menu->pan.y = clamp(menu->pan.y - in->mouse.delta.y,
                (top - PAN_PADDING) * menu->zoom - total_space.h,
                (bottom + PAN_PADDING) * menu->zoom);
            menu->should_rebuild_texture = nk_true;
        }
    }
    else if (menu->press_pos.x != -1 && menu->press_pos.y != -1 )
    {
        if (!nk_input_is_mouse_down(in, NK_BUTTON_LEFT))
        {
            // Select
            struct nk_vec2 local = nk_vec2_sub(menu->press_pos, total_space);
            struct nk_vec2 world = nk_vec2(
                (local.x + menu->pan.x) / menu->zoom,
                (local.y + menu->pan.y) / menu->zoom);
            float thickness = (menu->zoom_radius_effect ? max(1.0f, menu->zoom) : 1.0f) * TEXTURE_SCALE;
            float radius = menu->zoom_radius_effect ? menu->node_radius : menu->node_radius / menu->zoom;

            int id;
            selection_kind_e kind = get_selection(gui, world, radius, thickness, menu->node_positions, gui->model_params->snapshot.node_count, &id);
            menu->selected_id = id;
            menu->selection_kind = kind;

            menu->press_pos = nk_vec2(-1, -1);
            menu->is_panning = 0;
        }
    }
    float zoom_factor = 1.0f;
    if (gui->pinch_scale != 1.0f)
    {
        zoom_factor *= gui->pinch_scale;
        gui->pinch_scale = 1.0f;
    }
    menu->last_tick = gui->playback.view_tick;

    if (!nk_input_is_mouse_hovering_rect(in, total_space))
        return;
    if (in->mouse.scroll_delta.y != 0)
    {
        zoom_factor *= powf(1.1f, in->mouse.scroll_delta.y);
    }
    if (zoom_factor != 1.0f)
    {
        struct nk_vec2 world = to_world(ctx, in->mouse.pos, menu);
        menu->zoom = clamp(menu->zoom * zoom_factor, ZOOM_MIN, ZOOM_MAX);
        struct nk_vec2 anchor = nk_layout_space_to_local(ctx, in->mouse.pos);
        menu->pan = nk_vec2(world.x * menu->zoom - anchor.x, world.y * menu->zoom - anchor.y);
        menu->should_rebuild_texture = nk_true;
    }

}

void controls_menu(struct gui* gui)
{
    struct nk_context* ctx = gui->ctx;
    const struct nk_input *in = &ctx->input;
    playback_t* pb = &gui->playback;
    int model_initialized = gui->model_params && gui->model_params->snapshot.node_count > 0;
    // Timeline Row
    nk_layout_row_dynamic(ctx, 32, 1);
    struct nk_rect bar;
    if (nk_widget(&bar, ctx) != NK_WIDGET_INVALID)
    {
        struct nk_command_buffer* canvas = nk_window_get_canvas(ctx);
        const struct nk_input *in = &ctx->input;
        int frontier = pb->frontier_tick;
        float denom = (float)(frontier > 0 ? frontier : 1);
        float play_x = bar.x + (pb->view_tick / denom) * bar.w;

        // Empty bar
        nk_fill_rect(canvas, bar, 2.0f, nk_rgb(40, 40, 48));
        if (frontier > 0)
        {
            struct nk_rect filled = bar;
            filled.w = play_x - bar.x;
            nk_fill_rect(canvas, filled, 2.0f, nk_rgb(70, 110, 160));
        }
        nk_stroke_line(canvas, play_x, bar.y, play_x, bar.y + bar.h, 2.0f, nk_rgb(240, 240, 240));

        if (model_initialized && nk_input_has_mouse_click_down_in_rect(in, NK_BUTTON_LEFT, bar, nk_true))
        {
            float p = clamp((in->mouse.pos.x - bar.x) / bar.w, 0.f, 1.f);
            int tick = (int)(p * (float)frontier + 0.5f); // +0.5f to round correctly
            if (tick != pb->view_tick)
            {
                playback_restore_snapshot(gui->model_params, pb, tick);
                pb->view_tick = tick;
            }
        }
    }
    int tick = pb->view_tick;
    // Controls Row
    if (!model_initialized)
        nk_widget_disable_begin(ctx);

    nk_layout_row_template_begin(ctx, 28);
    nk_layout_row_template_push_static(ctx, 28);
    nk_layout_row_template_push_static(ctx, 28);
    nk_layout_row_template_push_static(ctx, 28);
    nk_layout_row_template_push_static(ctx, 50);
    nk_layout_row_template_push_variable(ctx, 160);
    nk_layout_row_template_push_variable(ctx, 120);
    nk_layout_row_template_end(ctx);

    if (nk_widget_is_hovered(ctx))
        nk_tooltip(ctx, model_initialized ? "Step Back" : "Initialize Model First...");
    if (model_initialized && tick == 0)
        nk_widget_disable_begin(ctx);
    if (nk_button_symbol(ctx, NK_SYMBOL_CHEVRON_LEFT) || nk_input_is_key_pressed(in, NK_KEY_LEFT))
    {
        playback_restore_snapshot(gui->model_params, pb, pb->view_tick - 1);
    }
    if (model_initialized && tick == 0)
        nk_widget_disable_end(ctx);

    if (model_initialized && pb->finished && tick == pb->frontier_tick)
        nk_widget_disable_begin(ctx);

    if (nk_widget_is_hovered(ctx))
        nk_tooltip(ctx, model_initialized ? pb->playing ? "Pause" : "Play" : "Initialize Model First...");
    if ((pb->playing ? nk_button_label(ctx, "||") : nk_button_symbol(ctx, NK_SYMBOL_TRIANGLE_RIGHT)) || (gui->space_down && !gui->space_handled))
    {
        pb->playing = !pb->playing;
        gui->space_handled = nk_true;
    }
    if (gui->space_handled && !gui->space_down)
        gui->space_handled = nk_false;

    if (nk_widget_is_hovered(ctx))
        nk_tooltip(ctx, model_initialized ? "Step Forward" : "Initialize Model First...");
    if (nk_button_symbol(ctx, NK_SYMBOL_CHEVRON_RIGHT) || nk_input_is_key_pressed(in, NK_KEY_RIGHT))
    {
        playback_advance_tick(gui->model_params, pb);
    }

    if (model_initialized && pb->finished && tick == pb->frontier_tick)
        nk_widget_disable_end(ctx);

    nk_label(ctx, "Speed", NK_TEXT_RIGHT);
    config_property(ctx, "Ticks/s", &pb->ticks_per_second, 1, 1000, 1);
    nk_labelf(ctx, NK_TEXT_RIGHT, "Tick %d/%d", tick, pb->frontier_tick);

    if (!model_initialized)
        nk_widget_disable_end(ctx);
}

void parameters_menu(gui_t *gui)
{
    struct nk_context *ctx = gui->ctx;
    parameters_menu_t *menu = &parameters_menu_state;
    model_config_t *config = &menu->config;

    initialize_parameters_state();

    nk_layout_row_dynamic(ctx, 22, 1);
    nk_label(ctx, "Population", NK_TEXT_LEFT);
    config_property(ctx, "Count", &config->population_count, 2, 3000, 1);
    config_property(ctx, "Patient zero", &config->patient_zero_count, 1, 200, 1);
    config_property(ctx, "Seed (0=random)", &config->start_simulation_seed, 0, 999999, 1);
    if (nk_button_symbol_label(ctx, NK_SYMBOL_HAMBURGER, "Age Groups", NK_TEXT_RIGHT)) {
        gui->multiplier_popup = !gui->multiplier_popup;
    }
    if (gui->multiplier_popup) {
        if (nk_popup_begin(ctx, NK_POPUP_STATIC, "Age Groups", NK_WINDOW_CLOSABLE, nk_rect(-800, 60,  1000, 180))) {
            nk_layout_row_template_begin(ctx, 20);
            nk_layout_row_template_push_static(ctx,  75);
            nk_layout_row_template_push_dynamic(ctx);
            nk_layout_row_template_push_dynamic(ctx);
            nk_layout_row_template_push_dynamic(ctx);
            nk_layout_row_template_push_dynamic(ctx);
            nk_layout_row_template_end(ctx);

            nk_label(ctx, age_group_names[Child], NK_TEXT_LEFT | NK_TEXT_ALIGN_BOTTOM);
            config_property_float(ctx, "Transmission mult.", &config->age_group_multipliers[Child].transmission_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Recovery mult.", &config->age_group_multipliers[Child].recovery_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Initial edge mult.", &config->age_group_multipliers[Child].edge_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Distance mult.", &config->age_group_multipliers[Child].distance_multiplier, 0.f, 3.f, 0.01f);

            nk_label(ctx, age_group_names[Young], NK_TEXT_LEFT | NK_TEXT_ALIGN_BOTTOM);
            config_property_float(ctx, "Transmission mult.", &config->age_group_multipliers[Young].transmission_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Recovery mult.", &config->age_group_multipliers[Young].recovery_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Initial edge mult.", &config->age_group_multipliers[Young].edge_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Distance mult.", &config->age_group_multipliers[Young].distance_multiplier, 0.f, 3.f, 0.01f);

            nk_label(ctx, age_group_names[Adult], NK_TEXT_LEFT | NK_TEXT_ALIGN_BOTTOM);
            config_property_float(ctx, "Transmission mult.", &config->age_group_multipliers[Adult].transmission_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Recovery mult.", &config->age_group_multipliers[Adult].recovery_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Initial edge mult.", &config->age_group_multipliers[Adult].edge_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Distance mult.", &config->age_group_multipliers[Adult].distance_multiplier, 0.f, 3.f, 0.01f);

            nk_label(ctx, age_group_names[Senior], NK_TEXT_LEFT | NK_TEXT_ALIGN_BOTTOM);
            config_property_float(ctx, "Transmission mult.", &config->age_group_multipliers[Senior].transmission_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Recovery mult.", &config->age_group_multipliers[Senior].recovery_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Initial edge mult.", &config->age_group_multipliers[Senior].edge_multiplier, 0.f, 3.f, 0.01f);
            config_property_float(ctx, "Distance mult.", &config->age_group_multipliers[Senior].distance_multiplier, 0.f, 3.f, 0.01f);
            nk_popup_end(ctx);
        }
        else
            gui->multiplier_popup = nk_false;
    }

    nk_label(ctx, "Disease", NK_TEXT_LEFT);
    config_probability(ctx, "Transmission", &config->transmission_probability);
    config_probability(ctx, "Recovery", &config->recovery_probability);
    config_property_float(ctx, "Distance Effect", &config->distance_effect, 0.0f, MAX_DISTANCE_EFFECT, 0.01f);
    config_property(ctx, "Min infected ticks", &config->min_ticks_infected, 0, 500, 1);

    nk_label(ctx, "Network", NK_TEXT_LEFT);
    config_probability(ctx, "Initial edge probability", &config->initial_edge_probability);
    config_property(ctx, "Min distance (cm)", &config->min_distance, 1, MAX_DISTANCE_POSSIBLE_TRANSMISSION - 1, 1);
    config_property(ctx, "Max distance (cm)", &config->max_distance, 5, MAX_DISTANCE_POSSIBLE_TRANSMISSION, 1);
    config_property(ctx, "Min edges", &config->min_edges, 0, 40, 1);
    config_property(ctx, "Max edges", &config->max_edges, 1, 40, 1);

    nk_layout_row_dynamic(ctx, 30, 1);
    if (nk_button_label(ctx, "Initialize")) {
        if (gui->model_params) {
            FreeModel(gui->model_params);
        } else {
            gui->model_params = malloc(sizeof(*gui->model_params));
        }
        if (gui->model_params) {
            *gui->model_params = GenerateParameters(*config);
            InitializeModel(gui->model_params);
            graph_view_free(&simulation_menu_state);
            playback_reset(gui->model_params, &gui->playback, SDL_GetTicksNS());
        }
    }
    nk_layout_row_dynamic(ctx, 22, 1);
    

    nk_label(ctx, "Visualization", NK_TEXT_LEFT);
    float old_radius = simulation_menu_state.node_radius;
    config_property_float(ctx, "Node Radius", &simulation_menu_state.node_radius, 1.0f, 12.f, 1.0f);
    if (simulation_menu_state.node_radius != old_radius)
    {
        simulation_menu_state.should_rebuild_texture = nk_true;
    }

    if (config->patient_zero_count > config->population_count) {
        config->patient_zero_count = config->population_count;
    }
    if (config->min_edges > config->max_edges) {
        config->min_edges = config->max_edges;
    }
}

void inspector_menu(struct gui *gui) {
    struct nk_context *ctx = gui->ctx;
    graph_menu_t* menu = &simulation_menu_state;
    struct nk_rect total_space = nk_window_get_content_region(ctx);
    if (gui->model_params == NULL || gui->model_params->snapshot.node_count == 0)
    {
        nk_layout_row_dynamic(ctx, total_space.h, 1);
        nk_label(ctx, "Please Initialize Model...", NK_TEXT_CENTERED);
        return;
    }
    const model_stats_t stats = gui->model_params->snapshot.model_stats;
    switch (menu->selection_kind)
    {
    case SELECTION_NODE:
        node_t* node = &gui->model_params->snapshot.node_array[menu->selected_id];
        nk_layout_row_dynamic(ctx, 22, 1);
        nk_labelf_colored(ctx, NK_TEXT_LEFT, nk_rgb(255, 255, 255), "Selected Node %d", menu->selected_id);

        compartment_e compartment = node->compartment;
        age_group_e age_group = node->age_group;
        nk_layout_row_dynamic(ctx, 16, 1);
        nk_labelf(ctx, NK_TEXT_LEFT, "Node ID: %d", menu->selected_id);
        nk_labelf_colored(ctx, NK_TEXT_LEFT, menu->node_colors[compartment], "Compartment: %s", compartment_names[compartment]);
        nk_labelf(ctx, NK_TEXT_LEFT, "Age Group: %s", age_group_names[age_group]);

        float recovery_prob = (float)CalculateRecoveryProbability(gui->model_params, node) / PROBABILITY_FACTOR;
        int degree = node->edge_count;
        int infection_duration = node->compartment == Infected ? (int)gui->model_params->snapshot.current_tick - node->last_infected_tick : node->compartment == Recovered ? node->last_recovered_tick - node->last_infected_tick : -1;
        if (node->compartment == Infected)
        {
            nk_labelf(ctx, NK_TEXT_LEFT, "Recovery Prob.: %.3f", recovery_prob);
        }
        else
        {
            nk_labelf(ctx, NK_TEXT_LEFT, "Recovery Prob.: n/a");
        }
        if (infection_duration != -1)
        {
            nk_labelf(ctx, NK_TEXT_LEFT, "Infection Duration: %d", infection_duration);
        }
        else
        {
            nk_labelf(ctx, NK_TEXT_LEFT, "Infection Duration: n/a");
        }
        nk_labelf(ctx, NK_TEXT_LEFT, "Degree: %d", degree);

        nk_labelf(ctx, NK_TEXT_LEFT, "Neighbors:");
        for (int i = 0; i < node->edge_count; i++)
        {
            edge_t* e = &gui->model_params->snapshot.edge_array[node->edges[i]];
            node_t* neighbor = e->node_a->id == node->id ? e->node_b : e->node_a;
            nk_labelf_colored(ctx, NK_TEXT_LEFT, menu->node_colors[neighbor->compartment], "%d: %s (%s)", neighbor->id, compartment_names[neighbor->compartment], age_group_names[neighbor->age_group]);
        }
        break;
    case SELECTION_EDGE:
        edge_t* edge = &gui->model_params->snapshot.edge_array[menu->selected_id];
        node_t* a = edge->node_a;
        node_t* b = edge->node_b;
        nk_layout_row_dynamic(ctx, 22, 1);
        nk_labelf_colored(ctx, NK_TEXT_LEFT, nk_rgb(255, 255, 255), "Selected Edge %d <--> %d", a->id, b->id);

        nk_layout_row_dynamic(ctx, 16, 1);
        nk_labelf(ctx, NK_TEXT_LEFT, "Edge ID: %d", edge->id);
        nk_labelf_colored(ctx, NK_TEXT_LEFT, menu->node_colors[a->compartment], "Node %d: %s (%s)", a->id, compartment_names[a->compartment], age_group_names[a->age_group]);
        nk_labelf_colored(ctx, NK_TEXT_LEFT, menu->node_colors[b->compartment], "Node %d: %s (%s)", b->id, compartment_names[b->compartment], age_group_names[b->age_group]);
        nk_labelf(ctx, NK_TEXT_LEFT, "Distance: %d cm", edge->distance);
        node_t* sus;
        float trans_prob = (float)CalculateTransmissionProbability(gui->model_params, edge, &sus)/PROBABILITY_FACTOR;
        if (a->compartment + b->compartment == 1)
        {
            nk_labelf(ctx, NK_TEXT_LEFT, "Transmission Probability: %.3f", trans_prob);
        }
        else
        {
            nk_labelf(ctx, NK_TEXT_LEFT, "Successful Transmission Event: %s", edge->successful_transmission > -2 ? "Yes" : "No");
            if (edge->successful_transmission > -2)
                nk_labelf(ctx, NK_TEXT_LEFT, "Transmission Tick: %d", edge->successful_transmission);
        }
        break;
    default:
        nk_style_push_font(ctx, &gui->larger_font->handle);
        nk_layout_row_template_begin(ctx, 22);
        nk_layout_row_template_push_dynamic(ctx);
        nk_layout_row_template_push_dynamic(ctx);
        nk_layout_row_template_push_dynamic(ctx);
        nk_layout_row_template_end(ctx);

        nk_labelf_colored(ctx, NK_TEXT_CENTERED, simulation_menu_state.node_colors[Susceptible], "%d", stats.susceptible_count);
        nk_labelf_colored(ctx, NK_TEXT_CENTERED, simulation_menu_state.node_colors[Infected], "%d", stats.infected_count);
        nk_labelf_colored(ctx, NK_TEXT_CENTERED, simulation_menu_state.node_colors[Recovered], "%d", stats.recovered_count);

        nk_style_pop_font(ctx);

        nk_labelf(ctx, NK_TEXT_CENTERED, "%s", compartment_names[Susceptible]);
        nk_labelf(ctx, NK_TEXT_CENTERED, "%s", compartment_names[Infected]);
        nk_labelf(ctx, NK_TEXT_CENTERED, "%s", compartment_names[Recovered]);
        nk_layout_row_dynamic(ctx, 16, 2);

        nk_labelf(ctx, NK_TEXT_LEFT, "Nodes: %u", gui->model_params->snapshot.node_count);
        nk_labelf(ctx, NK_TEXT_LEFT, "Edges: %u", gui->model_params->snapshot.edge_count);

        nk_layout_row_dynamic(ctx, 16, 1);
        float actual_infection = (float)stats.transmission_successes/(float)stats.transmission_attempts * 100.f;
        if (stats.transmission_attempts == 0)
            actual_infection = 0.f;
        float average_infected_ticks = (float)stats.total_elapsed_infected_time/(float)(gui->model_params->snapshot.node_count - stats.susceptible_count);
        nk_labelf(ctx, NK_TEXT_LEFT, "Real inf. rate: %.2f%%", actual_infection);
        nk_labelf(ctx, NK_TEXT_LEFT, "Avg. inf. dur.: %.2f ticks", average_infected_ticks);
        if (gui->playback.finished && gui->playback.frontier_tick >= 0)
        {
            nk_labelf(ctx, NK_TEXT_CENTERED, "Eradicated at Tick %d", gui->playback.frontier_tick);
        }
        break;
    }

}



struct nk_vec2 to_screen(struct nk_context* ctx, struct nk_vec2 world, const graph_menu_t* menu)
{
    struct nk_vec2 scaled = nk_vec2(world.x * menu->zoom, world.y * menu->zoom);
    world = nk_layout_space_to_screen(ctx, scaled);
    world.x -= menu->pan.x;
    world.y -= menu->pan.y;
    return world;
}

struct nk_vec2 to_world(struct nk_context* ctx, struct nk_vec2 screen, const graph_menu_t* menu)
{
    struct nk_vec2 local =  nk_layout_space_to_local(ctx, screen);
    return nk_vec2((local.x + menu->pan.x) / menu->zoom,
        (local.y + menu->pan.y) / menu->zoom);
}

struct nk_vec2 world_to_tex(struct nk_vec2 world, const graph_menu_t* menu)
{
    return nk_vec2((world.x * menu->zoom - menu->pan.x) * TEXTURE_SCALE,
    (world.y * menu->zoom - menu->pan.y) * TEXTURE_SCALE);
}

selection_kind_e get_selection(gui_t* gui, struct nk_vec2 pos, float radius, float thickness, struct nk_vec2* node_positions, size_t size, int* p_id)
{
    graph_menu_t* menu = &simulation_menu_state;
    float closest = 0.f;
    int closest_id = -1;
    for (int i = 0; i < size; i++)
    {
        struct nk_vec2 d = nk_vec2_sub(pos, node_positions[i]);
        float d2 = nk_vec2_len_sqr(d);
        if (d2 < closest || closest_id == -1)
        {
            closest = d2;
            closest_id = i;
        }
    }
    if (closest <= radius * radius)
    {
        *p_id = closest_id;
        return SELECTION_NODE;
    }
    for (int i = 0; i < gui->model_params->snapshot.edge_count; i++)
    {
        edge_t* edge = &gui->model_params->snapshot.edge_array[i];
        struct nk_vec2 a = node_positions[edge->node_a->id];
        struct nk_vec2 b = node_positions[edge->node_b->id];
        struct nk_vec2 ab = nk_vec2_sub(b, a);
        struct nk_vec2 ap = nk_vec2_sub(pos, a);
        float ab2 = nk_vec2_len_sqr(ab);
        float t = 0.f;
        if (ab2 > 1e-8f)
            t = clamp((ap.x * ab.x + ap.y * ab.y)/ab2, 0.f, 1.f);
        struct nk_vec2 c = nk_vec2_add(a, nk_vec2_muls(ab, t));
        float d2 = nk_vec2_len_sqr(nk_vec2_sub(pos, c));
        float edge_radius = max(6.f, thickness * 0.5f) / menu->zoom;

        if (d2 <= edge_radius * edge_radius)
        {
            *p_id = i;
            return SELECTION_EDGE;
        }
    }
    *p_id = -1;
    return SELECTION_NONE;
}

SDL_FColor nk_color_to_sdl(const struct nk_color from)
{
    return (SDL_FColor){.r = (float)from.r / 255.f, .g = (float)from.g / 255.f,
        .b = (float)from.b / 255.f, .a = (float)from.a / 255.f};
}

void sdl_draw_line(SDL_Renderer* renderer, float x1, float y1, float x2, float y2, float thickness, SDL_FColor color)
{
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = SDL_sqrtf(dx * dx + dy * dy);
    if (len < 1e-4f || thickness <= 0.f)
        return;

    float hx = -dy / len * (thickness * 0.5f);
    float hy = dx / len * (thickness * 0.5f);

    SDL_Vertex verts[4];
    SDL_FPoint corners[] = {
        {.x = x1 + hx, .y = y1 + hy},
        {.x = x1 - hx, .y = y1 - hy},
        {.x = x2 - hx, .y = y2 - hy},
        {.x = x2 + hx, .y = y2 + hy}
    };
    for (int i = 0; i < 4; i++)
    {
        verts[i].position = corners[i];
        verts[i].color = color;
        verts[i].tex_coord = (SDL_FPoint){.x = 0.f, .y = 0.f};
    }
    int indices[] = { 0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(renderer, NULL, verts, 4, indices, 6);
}

void sdl_draw_filled_circle(SDL_Renderer* renderer, float center_x, float center_y, float radius, SDL_FColor color, int segments)
{
    if (segments <= 4) return;
    SDL_Vertex* verts = malloc((segments + 1) * sizeof(SDL_Vertex));
    int* indices = malloc((segments * 3) * sizeof(int));

    verts[0].position = (SDL_FPoint){.x = center_x, .y = center_y};
    verts[0].color = color;
    verts[0].tex_coord = (SDL_FPoint){.x = 0.f, .y = 0.f};

    for (int i = 0; i < segments; i++)
    {
        float a = 2.f * SDL_PI_F * (float)i / (float)segments;
        verts[i + 1].position = (SDL_FPoint){.x = center_x + SDL_cosf(a) * radius, .y = center_y + SDL_sinf(a) * radius};
        verts[i + 1].color = color;
        verts[i + 1].tex_coord = (SDL_FPoint){.x = 0.f, .y = 0.f};

        indices[i * 3] = 0;
        indices[i * 3 + 1] = 1 + i;
        indices[i * 3 + 2] = 1 + (i + 1) % segments;
    }

    SDL_RenderGeometry(renderer, NULL, verts, segments + 1, indices, segments * 3);
    free(verts);
    free(indices);
}

SDL_FColor sdl_color_lerp(SDL_FColor a, SDL_FColor b, float t)
{
    t = clamp(t, 0.0f, 1.0f);
    SDL_FColor color;
    color.a = (a.a + (b.a - a.a) * t);
    color.r = (a.r + (b.r - a.r) * t);
    color.g = (a.g + (b.g - a.g) * t);
    color.b = (a.b + (b.b - a.b) * t);
    return color;
}

void sdl_draw_outlined_text_texture(SDL_Renderer* renderer, SDL_Texture* tex, float x, float y, float w, float h)
{
    if (!tex) return;
    SDL_FRect dst = {x, y, w, h};
    SDL_RenderTexture(renderer, tex, NULL, &dst);
}

void build_simulation_texture(gui_t* gui, struct nk_rect total_space)
{
    (void)total_space;
    graph_menu_t* menu = &simulation_menu_state;
    SDL_Texture* tex = menu->tex;
    float window_scale_x = 1.0f;
    float window_scale_y = 1.0f;

    /* SDL_SetRenderScale applies to the current target only. The window and
     * this texture keep separate scales, so the 1x pixel scale has to be set
     * after the target switch or it overwrites the window DPI scale. */
    SDL_GetRenderScale(gui->renderer, &window_scale_x, &window_scale_y);
    SDL_SetRenderTarget(gui->renderer, tex);
    SDL_SetRenderScale(gui->renderer, 1.0f, 1.0f);

    SDL_SetRenderDrawColor(gui->renderer, 30, 30, 36, 255);
    SDL_RenderClear(gui->renderer);
    int tick = gui->model_params->snapshot.current_tick;
    float thickness = (menu->zoom_radius_effect ? max(1.0f, menu->zoom) : 1.0f) * TEXTURE_SCALE;
    float radius = menu->node_radius;
    if (menu->zoom_radius_effect)
        radius *= menu->zoom;
    radius *= TEXTURE_SCALE;

    // Edges
    for (int i = 0; i < gui->model_params->snapshot.edge_count; i++)
    {
        edge_t* edge = &gui->model_params->snapshot.edge_array[i];
        struct nk_vec2 start = world_to_tex(menu->node_positions[edge->node_a->id], menu);
        struct nk_vec2 end = world_to_tex(menu->node_positions[edge->node_b->id], menu);
        node_t* _node;
        SDL_FColor color = edge->successful_transmission == tick-1 ? nk_color_to_sdl(menu->edge_transmission_color) :
            edge->node_a->compartment + edge->node_b->compartment == 1 ?
            sdl_color_lerp(nk_color_to_sdl(menu->edge_gradient_color[0]), nk_color_to_sdl(menu->edge_gradient_color[1]),
                (float)CalculateTransmissionProbability(gui->model_params, edge,&_node)/(float)PROBABILITY_FACTOR * 2.f)
            : nk_color_to_sdl(menu->edge_default_color);
        sdl_draw_line(gui->renderer, start.x, start.y, end.x, end.y, thickness, color);
    }

    // Nodes
    for (int i = 0; i < gui->model_params->snapshot.node_count; i++)
    {
        node_t* node = &gui->model_params->snapshot.node_array[i];
        struct nk_vec2 center = world_to_tex(menu->node_positions[node->id], menu);
        SDL_FColor col = nk_color_to_sdl(menu->node_colors[node->compartment]);
        if (tick > 1 && (((node->last_infected_tick + 1) == tick) || ((node->last_recovered_tick + 1) == tick) ))
            col = sdl_color_lerp(col, (SDL_FColor){.r = 1, .g = 1, .b = 1, .a = 1}, 0.5f);
        sdl_draw_filled_circle(gui->renderer, center.x, center.y, radius, col, CIRCLE_SEGMENTS);

        if (menu->show_text)
        {
            // Draw label
            SDL_Texture* label = gui->group_texts[node->age_group];
            float lw = 0.f, lh = 0.f;
            SDL_GetTextureSize(label, &lw, &lh);

            float target_h = radius * 1.2f;
            float scale = target_h / lh;
            float dw = lw * scale;
            float dh = lh * scale;

            // Skip if circle is smaller than label
            if (dh >= 4.f && dw < radius * 2.f)
            {
                sdl_draw_outlined_text_texture(gui->renderer, label, center.x - dw * 0.5f, center.y - dh * 0.5f, dw, dh);
            }
        }
    }


    SDL_SetRenderTarget(gui->renderer, NULL);
    SDL_SetRenderScale(gui->renderer, window_scale_x, window_scale_y);
    simulation_menu_state.should_rebuild_texture = nk_false;
}

void graph_view_build(graph_menu_t* menu, model_parameters_t* parameters, struct nk_rect area)
{
    float cx = area.w * 0.5f;
    float cy = area.h * 0.5f;
    float ring = fminf(cx, cy) - menu->node_radius * 3.f;
    int n = (int)parameters->snapshot.node_count;

    graph_view_free(menu);
    if (n <= 0) {
        return;
    }

    menu->node_positions = malloc((size_t)n * sizeof(*menu->node_positions));
    if (!menu->node_positions) {
        return;
    }
    menu->node_count = n;
    menu->pan = nk_vec2(0.f, 0.f);
    float min_x = FLT_MAX, min_y = FLT_MAX, max_x = -FLT_MAX, max_y = -FLT_MAX;
    if (ring < menu->node_radius * 2.f) {
        ring = menu->node_radius * 2.f;
    }
    for (int i = 0; i < n; i++)
    {
        float a = (2.f * NK_PI * i) / (float)n - NK_PI * 0.5f;
        menu->node_positions[i].x = cx + ring * cosf(a);
        menu->node_positions[i].y = cy + ring * sinf(a);

        if (menu->node_positions[i].x < min_x)
            min_x = menu->node_positions[i].x;
        else if (menu->node_positions[i].x > max_x)
            max_x = menu->node_positions[i].x;

        if (menu->node_positions[i].y < min_y)
            min_y = menu->node_positions[i].y;
        else if (menu->node_positions[i].y > max_y)
            max_y = menu->node_positions[i].y;
    }
    menu->node_bounds = nk_rect(min_x, min_y, max_x - min_x, max_y - min_y);
}

void graph_view_free(graph_menu_t* menu)
{
    free(menu->node_positions);
    menu->node_positions = NULL;
    menu->node_count = 0;
    SDL_DestroyTexture(menu->tex);
    menu->tex = NULL;
}
