//
// Created by Benja on 08-12-2026.
//

#include "model.h"
#include "random.h"
#include <stdio.h>
#include <stdlib.h>
#define NODE_TEST_AMOUNT 1000
#define INITIALIZE_AMOUNT 1000
#define MIN_DEGREE 10
#define MAX_DEGREE 20

int main(void) {
    model_config_t config = {.population_count = NODE_TEST_AMOUNT, .start_simulation_seed = 0, .ticks_in_a_day = 1, .transmission_probability = 100, .recovery_probability = 100, .min_ticks_infected = 10, .initial_edge_probability = 200, .edge_gain_probability = 100, .edge_loss_probability = 100, .min_edges = MIN_DEGREE, .max_edges = MAX_DEGREE, .patient_zero_count = 3};
    model_parameters_t parameters;
    // Test min edges
    printf("Testing min. degree errors...\n");
    int min_edge_errors = 0;
    int min_edge_error_cases = 0;
    int nodes_checked = 0;
    for (int i = 0; i < INITIALIZE_AMOUNT; i++) {
        parameters = GenerateParameters(config);
        InitializeModel(&parameters);
        printf("%d: seed = %u\n", i + 1, parameters.snapshot.init_seed);
        int error = 0;
        for (int id = 0; id < parameters.snapshot.node_count; id++) {
            nodes_checked++;
            if (parameters.snapshot.node_array[id].edge_count < parameters.config.min_edges) {
                error = 1;
                min_edge_errors++;
            }
        }
        if (error)
            min_edge_error_cases++;
        config.start_simulation_seed = parameters.snapshot.rng_state;
        FreeModel(&parameters);
    }
    printf("Initialized %d times.\nChecked a total of %d nodes.\n"
           "There were %d times where there was an error.\n"
           "In total %d nodes did not meet its minimum degrees.", INITIALIZE_AMOUNT, nodes_checked,
           min_edge_error_cases, min_edge_errors
        );
}