#include "model.h"
#include <stdio.h>

void PrintNodes(model_parameters_t* parameters) {
    printf("Nodes (%u) (S:%u I:%u R:%u):\n", parameters->node_count, parameters->model_stats.susceptible_count, parameters->model_stats.infected_count, parameters->model_stats.recovered_count);
    for (int i = 0; i < parameters->node_count; i++) {
        node_t node = parameters->node_array[i];
        printf("%u: %s (%d Edges)\n", node.id, compartment_names[node.compartment], node.edge_count);
    }
    printf("\n");
}

void PrintEdges(model_parameters_t* parameters) {
    printf("Edges (%u):\n", parameters->edge_count);
    for (int i = 0; i < parameters->edge_count; i++) {
        edge_t edge = parameters->edge_array[i];
        node_t node_a = *edge.node_a;
        node_t node_b = *edge.node_b;
        printf("%u: %u(%c) <-> %u(%c)\n", edge.id, node_a.id, compartment_names[node_a.compartment][0], node_b.id, compartment_names[node_b.compartment][0]);
    }
    printf("\n");
}

void EveryTick(model_parameters_t* parameters)
{
    printf("\nTick %d:\n", parameters->current_tick);
    PrintNodes(parameters);
    PrintEdges(parameters);
}

int main(void) {
    int population_count = 0;
    int patient_zero_count = 0;
    printf("Welcome to the most epidemic model!\nPopulation count: ");
    scanf(" %d", &population_count);
    printf("How many should be initially be infected: ");
    scanf(" %d", &patient_zero_count);
    model_config_t config = {
        .population_count = population_count,
        .start_simulation_seed = 0,
        .ticks_in_a_day = 2,
        .transmission_probability = 100,
        .recovery_probability = 100,
        .min_ticks_infected = 5,
        .initial_edge_probability = 200,
        .edge_gain_probability = 0,
        .edge_loss_probability = 0,
        .min_edges = 1,
        .max_edges = 5,
        .patient_zero_count = patient_zero_count
    };
    model_parameters_t parameters = GenerateParameters(config);
    InitializeModel(&parameters);
    PrintNodes(&parameters);
    PrintEdges(&parameters);
    int ticks = 0;
    printf("How many ticks to run?\n");
    scanf(" %d", &ticks);
    RunTicksAndRun(&parameters, ticks, EveryTick);
    printf("\nFinal State:\n");
    PrintNodes(&parameters);
    PrintEdges(&parameters);
    return 0;
}
