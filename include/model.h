//
// Created by Benja on 18-11-2026.
//

#ifndef P1_PROJECT_MODEL_H
#define P1_PROJECT_MODEL_H
#include "random.h"
#include <stddef.h>
#define RANDOM_FACTOR 1000

typedef enum {
    Susceptible = 0,
    Infected = 1,
    Recovered = 2
} compartment_e;

extern const char* compartment_names[];

typedef struct {
    unsigned int id;
    compartment_e compartment;
    int infected_timestep;
    int relation_count;
    int* relations; // indices into model_parameters_t.relation_array
} node_t;

typedef struct {
    node_t* node_a;
    node_t* node_b;

    unsigned int id;
    unsigned int start_timestep;
    int successful_transmission;
} relation_t;

typedef struct {
    unsigned int susceptible_count;
    unsigned int infected_count;
    unsigned int recovered_count;
    unsigned int relation_attempts;
    unsigned int relation_successes;
    unsigned int transmission_attempts;
    unsigned int transmission_successes;
    unsigned int total_elapsed_infected_time;
} model_stats_t;

typedef struct {
    unsigned int population_count;

    unsigned int start_simulation_seed;

    unsigned int timesteps_in_a_day;

    unsigned int transmission_probability;
    unsigned int recovery_probability;

    unsigned int initial_relation_probability;
    unsigned int relation_gain_probability;
    unsigned int relation_loss_probability;
    unsigned int min_relations;
    unsigned int max_relations;

    unsigned int patient_zero_count;
} model_config_t;

typedef struct {
    model_config_t config;
    model_stats_t model_stats;
    relation_t* relation_array;
    node_t* node_array;
    node_t* node_changes_array;
    node_t* patient_zero;


    unsigned int current_simulation_seed;
    unsigned int total_random_uses;

    unsigned int current_timestep;

    unsigned int node_count;
    unsigned int relation_count;
    unsigned int all_relation_count;

} model_parameters_t;


model_parameters_t GenerateParameters(model_config_t config);
node_t CreateNode(model_parameters_t* parameters, unsigned int id);
relation_t CreateRelation(model_parameters_t* parameters, unsigned int id, node_t* node_a, node_t* node_b);
int AddRelation(model_parameters_t* parameters, relation_t relation);
int RemoveRelation(model_parameters_t* parameters, relation_t* relation);
int RemoveReferenceRelation(node_t* node, int relation_index);
/**
** @deprecated Use node->relation_count instead
*/
int RelationsCount(model_parameters_t* parameters, node_t* node);

int RandomInt(model_parameters_t* parameters);

int CalculateTransmissionProbability(model_parameters_t* parameters, relation_t* relation);
int CalculateRecoveryProbability(model_parameters_t* parameters, node_t* node);
int AttemptRelation(model_parameters_t* parameters, node_t* node_a, node_t* node_b);

void RelationTick(model_parameters_t* parameters, relation_t* relation);
void NodeTick(model_parameters_t* parameters, node_t* node);
int ChangeNodeCompartment(model_parameters_t* parameters, node_t* node, compartment_e new_compartment);
void ApplyNodeChanges(model_parameters_t* parameters);

void InitializeModel(model_parameters_t* parameters);
void TimeTick(model_parameters_t* parameters);

#endif //P1_PROJECT_MODEL_H
