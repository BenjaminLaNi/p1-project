//
// Created by Benja on 18-11-2026.
//

#include <stdlib.h>
#include "model.h"

#include <time.h>

const char* compartment_names[] = {
    "Susceptible",
    "Infected",
    "Recovered"
};

int ReallocArray(void* array, size_t size) {
    void** ptr = array;
    void* new_buffer = realloc(*ptr, size);
    if (size != 0 && new_buffer == NULL)
        return 0;
    *ptr = new_buffer;
    return 1;
}

model_parameters_t GenerateParameters(model_config_t config) {
    model_parameters_t parameters;
    model_stats_t stats;
    stats.infected_count = 0;
    stats.recovered_count = 0;
    stats.relation_attempts = 0;
    stats.relation_successes = 0;
    stats.susceptible_count = 0;
    stats.total_elapsed_infected_time = 0;
    stats.transmission_attempts = 0;
    stats.transmission_successes = 0;
    parameters.config = config;
    parameters.current_simulation_seed = 0;
    parameters.total_random_uses = 0;
    parameters.current_timestep = 0;
    parameters.node_count = 0;
    parameters.relation_count = 0;
    parameters.all_relation_count = 0;
    parameters.model_stats = stats;
    parameters.relation_array = NULL;
    parameters.node_array = NULL;
    parameters.patient_zero = NULL;
    return parameters;
}

node_t CreateNode(model_parameters_t* parameters, unsigned int id) {
    node_t node;
    node.id = id;
    node.infected_timestep = -1;
    node.compartment = Susceptible;
    node.relations = NULL;
    node.relation_count = 0;
    return node;
}

relation_t CreateRelation(model_parameters_t* parameters, unsigned int id, node_t* node_a, node_t* node_b) {
    relation_t relation;
    relation.id = id;
    relation.node_a = node_a;
    relation.node_b = node_b;
    relation.start_timestep = parameters->current_timestep;
    relation.successful_transmission = 0;
    return relation;
}

int AddRelation(model_parameters_t* parameters, relation_t relation) {
    if (!ReallocArray(&parameters->relation_array, sizeof(relation)*(parameters->relation_count + 1))) {
        // Error handle here pls
    }
    int index = parameters->relation_count++;
    if (!ReallocArray(&relation.node_a->relations, sizeof(relation_t*) * (relation.node_a->relation_count + 1))) {
        // Error handling
    }
    if (!ReallocArray(&relation.node_b->relations, sizeof(relation_t*) * (relation.node_b->relation_count + 1))) {
        // Error handling
    }
    relation.node_a->relations[relation.node_a->relation_count++] = parameters->relation_array + index;
    relation.node_b->relations[relation.node_b->relation_count++] = parameters->relation_array + index;
    parameters->relation_array[index] = relation;
    parameters->all_relation_count++;
    return relation.id;
}

int RelationsCount(model_parameters_t* parameters, node_t* node) {
    int count = 0;
    for (int i = 0; i < parameters->relation_count; i++) {
        if (parameters->relation_array[i].node_a == node || parameters->relation_array[i].node_a == node)
            count++;
    }
    return count;
}

int RandomInt(model_parameters_t* parameters) {
    parameters->total_random_uses++;
    return generate_random() % RANDOM_FACTOR;
}

int CalculateTransmissionProbability(model_parameters_t* parameters, relation_t* relation, unsigned int base_probability) {
}

int CalculateRecoveryProbability(model_parameters_t* parameters, node_t* node, unsigned int base_probability) {
}

int AttemptRelation(model_parameters_t* parameters, node_t* node_a, node_t* node_b) {
}

void RelationTick(model_parameters_t* parameters, relation_t* relation) {
}

void NodeTick(model_parameters_t* parameters, node_t* node) {
}

void InitializeModel(model_parameters_t* parameters) {
    if (parameters->config.start_simulation_seed == 0) {
        parameters->config.start_simulation_seed = time(NULL);
    }
    set_random_seed(parameters->config.start_simulation_seed);
    parameters->node_array = malloc(sizeof(node_t)*parameters->config.population_count);
    for (int i = 0; i < parameters->config.population_count; i++) {
        parameters->node_array[i] = CreateNode(parameters, parameters->node_count++);
    }
    // Create Relations Here
    for (int node_id = 0; node_id < parameters->node_count; node_id++) {
        node_t* node = &parameters->node_array[node_id];
        int relation_count = RelationsCount(parameters, node);
        if (relation_count >= parameters->config.max_relations)
            continue;
        for (int other_id = 0; other_id < parameters->node_count && relation_count < parameters->config.max_relations; other_id++) {
            node_t* other = &parameters->node_array[other_id];
            if (other_id == node_id || RelationsCount(parameters, other) >= parameters->config.max_relations)
                continue;
            int rng = RandomInt(parameters);
            if (rng < parameters->config.initial_relation_probability) {
                AddRelation(parameters, CreateRelation(parameters, parameters->all_relation_count, node, other));
                relation_count++;
            }
        }
    }
}

void TimeTick(model_parameters_t* parameters) {
}
