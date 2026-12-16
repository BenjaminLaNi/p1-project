//
// Created by Benja on 18-11-2026.
//

#ifndef P1_PROJECT_MODEL_H
#define P1_PROJECT_MODEL_H
#include "random.h"
#include <stddef.h>
#define PROBABILITY_FACTOR 1000
#define MAX_DISTANCE_EFFECT 3.0
#define MAX_DISTANCE_POSSIBLE_TRANSMISSION 200

#define COMPARTMENT_AMOUNT 3
#define AGE_GROUP_AMOUNT 4
typedef enum {
    Susceptible = 0,
    Infected = 1,
    Recovered = 2
} compartment_e;

typedef enum {
    Child = 0,
    Young = 1,
    Adult = 2,
    Senior = 3,
} age_group_e;

extern const char* compartment_names[];
extern const char* age_group_names[];
typedef struct {
    unsigned int id;
    compartment_e compartment;
    age_group_e age_group;
    int last_infected_tick;
    int last_recovered_tick;
    int infection_count;
    int recovery_count;
    int edge_count;
    int* edges; // indices into model_parameters_t.snapshot.edge_array
} node_t;



typedef struct {
    node_t* node_a;
    node_t* node_b;
    int successful_transmission;
    unsigned int distance;
    unsigned int id;
    unsigned int start_tick;
} edge_t;

typedef struct {
    float transmission_multiplier;
    float recovery_multiplier;
    float edge_multiplier;
    float distance_multiplier;
} age_group_multipliers_t;


typedef struct {
    int eradicated_tick;
    unsigned int susceptible_count;
    unsigned int infected_count;
    unsigned int recovered_count;
    unsigned int edge_attempts;
    unsigned int edge_successes;
    unsigned int transmission_attempts;
    unsigned int transmission_successes;
    unsigned int total_elapsed_infected_time;
} model_stats_t;

typedef struct {
    age_group_multipliers_t age_group_multipliers[AGE_GROUP_AMOUNT];
    unsigned int population_count;
    unsigned int start_simulation_seed;
    unsigned int transmission_probability;
    float distance_effect;
    unsigned int recovery_probability;
    unsigned int min_ticks_infected;
    unsigned int initial_edge_probability;
    unsigned int edge_gain_probability;
    unsigned int edge_loss_probability;
    unsigned int min_edges;
    unsigned int max_edges;
    unsigned int min_distance;
    unsigned int max_distance;
    unsigned int patient_zero_count;
} model_config_t;

typedef struct
{
    model_stats_t model_stats;
    edge_t* edge_array;
    node_t* node_array;
    unsigned long rng_state;
    unsigned int init_seed;
    unsigned int total_random_uses;
    unsigned int current_tick;
    unsigned int node_count;
    unsigned int edge_count;
    unsigned int all_edge_count;
} model_snapshot_t;

typedef struct {
    model_config_t config;
    model_snapshot_t snapshot;
} model_parameters_t;


model_parameters_t GenerateParameters(model_config_t config);
node_t CreateNode(model_parameters_t* parameters, unsigned int id, age_group_e age_group);
edge_t CreateEdge(model_parameters_t* parameters, unsigned int id, node_t* node_a, node_t* node_b, unsigned int distance_cm);
int AddEdge(model_parameters_t* parameters, edge_t edge);
int RemoveEdge(model_parameters_t* parameters, edge_t* edge);
int RemoveReferenceEdge(node_t* node, int edge_index);
/**
** @deprecated Use node->edge_count instead
*/
int EdgesCount(model_parameters_t* parameters, node_t* node);
int EdgeExists(model_parameters_t* parameters, node_t* node_a, node_t* node_b);

int RandomProbability(model_parameters_t* parameters);
int RandomInt(model_parameters_t* parameters, int min, int max);

unsigned int CalculateTransmissionProbability(model_parameters_t* parameters, edge_t* edge, node_t** susceptible_node);
unsigned int CalculateRecoveryProbability(model_parameters_t* parameters, node_t* node);
unsigned int CalculateEdgeProbability(model_parameters_t* parameters, node_t* node);
int AttemptEdge(model_parameters_t* parameters, node_t* node_a, node_t* node_b, unsigned int distance_cm);

void EdgeTick(model_parameters_t* parameters, edge_t* edge);
void NodeTick(model_parameters_t* parameters, node_t* node);
int ChangeNodeCompartment(model_parameters_t* parameters, node_t* node, compartment_e new_compartment);
/**
 *
 * @deprecated Node changes are applied immediately
 */
void ApplyNodeChanges(model_parameters_t* parameters);

void InitializeModel(model_parameters_t* parameters);
void FreeNodes(node_t* nodes, int count);
int CopyModel(model_parameters_t* src, model_parameters_t* dest);
void FreeModel(model_parameters_t* parameters);
int CopySnapshot(const model_snapshot_t* src, model_snapshot_t* dest);
void FreeSnapshot(model_snapshot_t* snapshot);
int RestoreSnapshot(model_parameters_t* live, const model_snapshot_t* src);
void TimeTick(model_parameters_t* parameters);
void RunTicks(model_parameters_t* parameters, int ticks);
void RunTicksAndRun(model_parameters_t* parameters, int ticks, void (*tick_callback)(model_parameters_t*));

#endif //P1_PROJECT_MODEL_H
