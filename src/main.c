#include "model.h"
#include <stdio.h>

void PrintNodes(model_parameters_t* parameters) {
    printf("Nodes (%u):\n", parameters->node_count);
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
        printf("%u: %u <-> %u\n", edge.id, node_a.id, node_b.id);
    }
    printf("\n");
}

int main(void) {
    fflush(stdout);
    model_config_t config = {
        .population_count = 20,
        .start_simulation_seed = 0  ,
        .timesteps_in_a_day = 2,
        .transmission_probability = 100,
        .recovery_probability = 100,
        .initial_edge_probability = 200,
        .edge_gain_probability = 0,
        .edge_loss_probability = 0,
        .min_edges = 1,
        .max_edges = 5,
        .patient_zero_count = 2
    };
    model_parameters_t parameters = GenerateParameters(config);
    InitializeModel(&parameters);
    PrintNodes(&parameters);
    PrintEdges(&parameters);
    int removeIndex = 0;
    scanf(" %d", &removeIndex);
    if (removeIndex >= 0 && removeIndex < parameters.edge_count) {
        RemoveEdge(&parameters, parameters.edge_array + removeIndex);
    }
    PrintNodes(&parameters);
    PrintEdges(&parameters);
    return 0;
}
