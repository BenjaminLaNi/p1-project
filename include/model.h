//
// Created by Benja on 18-11-2026.
//

#ifndef P1_PROJECT_MODEL_H
#define P1_PROJECT_MODEL_H



typedef enum {
    Susceptible,
    Infected,
    Recovered
} compartment_e;

typedef struct {
    int id;
    compartment_e compartment;
    int infected_timestep;
} node_t;

typedef struct {
    int id;
    node_t* node_a;
    node_t* node_b;
    int start_timestep;
    int successful_transmission;
} relation_t;

typedef struct {
    int susceptible_count;
    int infected_count;
    int recovered_count;
    int relation_attempts;
    int relation_successes;
    int transmission_attempts;
    int transmission_successes;
    int total_elapsed_infected_time;
} model_stats_t;

typedef struct {
    int transmission_probability;
    int recovery_probability;

    int relation_gain_probability;
    int relation_loss_probability;
    int min_relations;
    int max_relations;

    int simulation_seed;

    int timesteps_in_a_day;
    int current_timestep;

    int population_count;
    node_t* node_array;
    int relation_count;
    relation_t* relation_array;
    int patient_zero_count;
    node_t* patient_zero;

    model_stats_t model_stats;
} model_parameters_t;

int CalculateTransmissionProbability(model_parameters_t parameters, relation_t* relation, int base_probability);
int CalculateRecoveryProbability(model_parameters_t parameters, node_t* node, int base_probability);
int AttemptRelation(model_parameters_t parameters, node_t* node_a, node_t* node_b);

void TimeTick(model_parameters_t parameters);

#endif //P1_PROJECT_MODEL_H
