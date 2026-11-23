#include "model.h"
#include <stdio.h>

void PrintNodes(model_parameters_t* parameters) {
    printf("Nodes (%u):\n", parameters->node_count);
    for (int i = 0; i < parameters->node_count; i++) {
        node_t node = parameters->node_array[i];
        printf("%u: %s (%d Relations)\n", node.id, compartment_names[node.compartment], node.relation_count);
    }
    printf("\n");
}

void PrintRelations(model_parameters_t* parameters) {
    printf("Relations (%u):\n", parameters->relation_count);
    for (int i = 0; i < parameters->relation_count; i++) {
        relation_t relation = parameters->relation_array[i];
        node_t node_a = *relation.node_a;
        node_t node_b = *relation.node_b;
        printf("%u: %u <-> %u\n", relation.id, node_a.id, node_b.id);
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
        .initial_relation_probability = 200,
        .relation_gain_probability = 0,
        .relation_loss_probability = 0,
        .min_relations = 1,
        .max_relations = 5,
        .patient_zero_count = 2
    };
    model_parameters_t parameters = GenerateParameters(config);
    InitializeModel(&parameters);
    PrintNodes(&parameters);
    PrintRelations(&parameters);
    int removeIndex = 0;
    scanf(" %d", &removeIndex);
    if (removeIndex >= 0 && removeIndex < parameters.relation_count) {
        RemoveRelation(&parameters, parameters.relation_array + removeIndex);
    }
    PrintNodes(&parameters);
    PrintRelations(&parameters);
    return 0;
}
