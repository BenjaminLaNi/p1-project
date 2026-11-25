//
// Created by Benja on 18-11-2026.
//

#include <stdlib.h>
#include "model.h"

#include <string.h>
#include <time.h>

#include "helper.h"

const char* compartment_names[] = {
    "Susceptible",
    "Infected",
    "Recovered"
};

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

static void RetargetRelationIndex(node_t* node, int from_index, int to_index) {
    if (!node || !node->relations) return;
    for (int i = 0; i < node->relation_count; i++) {
        if (node->relations[i] == from_index) {
            node->relations[i] = to_index;
        }
    }
}

int AddRelation(model_parameters_t* parameters, relation_t relation) {
    if (!realloc_array(&parameters->relation_array, sizeof(relation_t) * (parameters->relation_count + 1))) {
        return -1;
    }
    int index = (int)parameters->relation_count++;
    if (!realloc_array(&relation.node_a->relations, sizeof(int) * (relation.node_a->relation_count + 1))) {
        return -1;
    }
    if (!realloc_array(&relation.node_b->relations, sizeof(int) * (relation.node_b->relation_count + 1))) {
        return -1;
    }
    relation.node_a->relations[relation.node_a->relation_count++] = index;
    relation.node_b->relations[relation.node_b->relation_count++] = index;
    relation.start_timestep = parameters->current_timestep;
    parameters->relation_array[index] = relation;
    parameters->all_relation_count++;
    return (int)relation.id;
}

int RemoveRelation(model_parameters_t* parameters, relation_t* relation) {
    if (!parameters || !relation || parameters->relation_count == 0) {
        return -1;
    }

    int index = (int)(relation - parameters->relation_array);
    if (index < 0 || index >= (int)parameters->relation_count) {
        return -1;
    }

    node_t* node_a = parameters->relation_array[index].node_a;
    node_t* node_b = parameters->relation_array[index].node_b;
    RemoveReferenceRelation(node_a, index);
    RemoveReferenceRelation(node_b, index);

    int last = (int)parameters->relation_count - 1;
    if (index != last) {
        parameters->relation_array[index] = parameters->relation_array[last];
        node_t* moved_a = parameters->relation_array[index].node_a;
        node_t* moved_b = parameters->relation_array[index].node_b;
        RetargetRelationIndex(moved_a, last, index);
        if (moved_b != moved_a) {
            RetargetRelationIndex(moved_b, last, index);
        }
    }

    parameters->relation_count--;
    if (parameters->relation_count == 0) {
        free(parameters->relation_array);
        parameters->relation_array = NULL;
        return 0;
    }

    realloc_array(&parameters->relation_array, parameters->relation_count * sizeof(relation_t));
    return (int)parameters->relation_count;
}

int RemoveReferenceRelation(node_t* node, int relation_index) {
    if (!node || !node->relations) return 1;

    int index = -1;
    for (int i = 0; i < node->relation_count; i++)
    {
        if (node->relations[i] == relation_index)
        {
            index = i;
            break;
        }
    }
    if (index == -1) return 1;
    if (index < node->relation_count - 1)
    {
        memmove(node->relations + index, node->relations + index + 1, (node->relation_count - index - 1) * sizeof(int));
    }
    node->relation_count--;
    if (node->relation_count == 0) {
        free(node->relations);
        node->relations = NULL;
        return 1;
    }
    if (!realloc_array(&node->relations, node->relation_count * sizeof(int)))
    {
        return 0;
    }
    return 1;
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

int CalculateTransmissionProbability(model_parameters_t* parameters, relation_t* relation) {
    return 0;
}

int CalculateRecoveryProbability(model_parameters_t* parameters, node_t* node) {
    return 0;
}

int AttemptRelation(model_parameters_t* parameters, node_t* node_a, node_t* node_b) {
    if (node_a->relation_count >= parameters->config.max_relations || node_b->relation_count <= parameters->config.max_relations)
        return -1;
    int rng = RandomInt(parameters);
    if (rng < parameters->config.relation_gain_probability)
    {
        int id = parameters->all_relation_count++;
        AddRelation(parameters, CreateRelation(parameters, id, node_a, node_b));
        return id;
    }
    return -1;
}

void RelationTick(model_parameters_t* parameters, relation_t* relation) {
    // If one of the nodes are infected and one of them are susceptible the sum of their compartments would be 1. If not, return.
    if (relation->node_a->compartment + relation->node_b->compartment != 1)
    {
        return;
    }
    node_t* susceptible_node;
    node_t* infected_node;
    if (relation->node_a->compartment == Infected)
    {
        infected_node = relation->node_a;
        susceptible_node = relation->node_b;
    }
    else
    {
        infected_node = relation->node_b;
        susceptible_node = relation->node_a;
    }
    int rng = RandomInt(parameters);
    if (rng < CalculateTransmissionProbability(parameters, relation))
    {
        if (!ChangeNodeCompartment(parameters, susceptible_node, Infected))
        {
            // Error Handle
        }
    }
}

void NodeTick(model_parameters_t* parameters, node_t* node) {
     if (node->compartment != Infected)
     {
         return;
     }
    int rng = RandomInt(parameters);
    if (rng < CalculateRecoveryProbability(parameters, node))
    {
        if (!ChangeNodeCompartment(parameters, node, Recovered))
        {
            // Error Handle
        }
    }
}

int ChangeNodeCompartment(model_parameters_t* parameters, node_t* node, compartment_e new_compartment)
{
    if (node->compartment + 1 != new_compartment) // Don't forget this, in case this we change our approach and you can change compartments in other ways.
    {
        // Error handle?
        return 0;
    }
    parameters->node_changes_array[node->id].compartment = new_compartment;
    if (new_compartment == Infected)
    {
        parameters->node_changes_array[node->id].infected_timestep = (int)parameters->current_timestep;
    }
    return 1;
}

void ApplyNodeChanges(model_parameters_t* parameters)
{
    for (int i = 0; i < parameters->node_count; i++)
    {
        parameters->node_changes_array[i].relations = parameters->node_array[i].relations;
        parameters->node_changes_array[i].relation_count = parameters->node_array[i].relation_count;
        parameters->node_array[i] = parameters->node_changes_array[i];
    }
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
    parameters->node_changes_array = malloc(sizeof(node_t)*parameters->node_count);
    memcpy(parameters->node_changes_array, parameters->node_array, sizeof(node_t)*parameters->node_count);

    for (int node_id = 0; node_id < (int)parameters->node_count; node_id++) {
        node_t* node = &parameters->node_array[node_id];
        if (node->relation_count >= (int)parameters->config.max_relations)
            continue;

        for (int other_id = node_id + 1; other_id < (int)parameters->node_count; other_id++) {
            if (node->relation_count >= (int)parameters->config.max_relations)
                break;

            node_t* other = &parameters->node_array[other_id];
            if (other->relation_count >= (int)parameters->config.max_relations)
                continue;

            if (RandomInt(parameters) < (int)parameters->config.initial_relation_probability) {
                AddRelation(parameters, CreateRelation(parameters, parameters->all_relation_count, node, other));
            }
        }
    }
}

void TimeTick(model_parameters_t* parameters) {
    for (int i = 0; i < parameters->relation_count; i++)
    {
        RelationTick(parameters, &parameters->relation_array[i]);
    }
    for (int i = 0; i < parameters->node_count; i++)
    {
        NodeTick(parameters, &parameters->node_array[i]);
    }
    ApplyNodeChanges(parameters);
    parameters->current_timestep++;
}
