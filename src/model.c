//
// Created by Benja on 18-11-2026.
//

#include <stdlib.h>
#include "model.h"

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "helper.h"

const char* compartment_names[] = {
    "Susceptible",
    "Infected",
    "Recovered"
};
const char* age_group_names[] = {
    "Child",
    "Young",
    "Adult",
    "Senior",
};

model_parameters_t GenerateParameters(model_config_t config) {
    model_parameters_t parameters;
    model_stats_t stats;
    stats.eradicated_tick = -1;
    stats.infected_count = 0;
    stats.recovered_count = 0;
    stats.edge_attempts = 0;
    stats.edge_successes = 0;
    stats.susceptible_count = 0;
    stats.total_elapsed_infected_time = 0;
    stats.transmission_attempts = 0;
    stats.transmission_successes = 0;
    parameters.config = config;
    parameters.snapshot.init_seed = 0;
    parameters.snapshot.rng_state = 0;
    parameters.snapshot.total_random_uses = 0;
    parameters.snapshot.current_tick = 0;
    parameters.snapshot.node_count = 0;
    parameters.snapshot.edge_count = 0;
    parameters.snapshot.all_edge_count = 0;
    parameters.snapshot.model_stats = stats;
    parameters.snapshot.edge_array = NULL;
    parameters.snapshot.node_array = NULL;
    return parameters;
}

node_t CreateNode(model_parameters_t* parameters, unsigned int id, age_group_e age_group) {
    node_t node;
    node.id = id;
    node.last_infected_tick = -1;
    node.last_recovered_tick = -1;
    node.infection_count = 0;
    node.recovery_count = 0;
    node.compartment = Susceptible;
    node.age_group = age_group;
    node.edges = NULL;
    node.edge_count = 0;
    return node;
}

edge_t CreateEdge(model_parameters_t* parameters, unsigned int id, node_t* node_a, node_t* node_b, unsigned int distance_cm) {
    edge_t edge;
    edge.id = id;
    edge.node_a = node_a;
    edge.node_b = node_b;
    edge.start_tick = parameters->snapshot.current_tick;
    edge.distance = distance_cm;
    edge.successful_transmission = -2;
    return edge;
}

static void RetargetEdgeIndex(node_t* node, int from_index, int to_index) {
    if (!node || !node->edges) return;
    for (int i = 0; i < node->edge_count; i++) {
        if (node->edges[i] == from_index) {
            node->edges[i] = to_index;
        }
    }
}

int AddEdge(model_parameters_t* parameters, edge_t edge) {
    if (!realloc_array(&parameters->snapshot.edge_array, sizeof(edge_t) * (parameters->snapshot.edge_count + 1))) {
        return -1;
    }
    int index = (int)parameters->snapshot.edge_count++;
    if (!realloc_array(&edge.node_a->edges, sizeof(int) * (edge.node_a->edge_count + 1))) {
        return -1;
    }
    if (!realloc_array(&edge.node_b->edges, sizeof(int) * (edge.node_b->edge_count + 1))) {
        return -1;
    }
    edge.node_a->edges[edge.node_a->edge_count++] = index;
    edge.node_b->edges[edge.node_b->edge_count++] = index;
    edge.start_tick = parameters->snapshot.current_tick;
    parameters->snapshot.edge_array[index] = edge;
    parameters->snapshot.all_edge_count++;
    return (int)edge.id;
}

int RemoveEdge(model_parameters_t* parameters, edge_t* edge) {
    if (!parameters || !edge || parameters->snapshot.edge_count == 0) {
        return -1;
    }

    int index = (int)(edge - parameters->snapshot.edge_array);
    if (index < 0 || index >= (int)parameters->snapshot.edge_count) {
        return -1;
    }

    node_t* node_a = parameters->snapshot.edge_array[index].node_a;
    node_t* node_b = parameters->snapshot.edge_array[index].node_b;
    RemoveReferenceEdge(node_a, index);
    RemoveReferenceEdge(node_b, index);

    int last = (int)parameters->snapshot.edge_count - 1;
    if (index != last) {
        parameters->snapshot.edge_array[index] = parameters->snapshot.edge_array[last];
        node_t* moved_a = parameters->snapshot.edge_array[index].node_a;
        node_t* moved_b = parameters->snapshot.edge_array[index].node_b;
        RetargetEdgeIndex(moved_a, last, index);
        if (moved_b != moved_a) {
            RetargetEdgeIndex(moved_b, last, index);
        }
    }

    parameters->snapshot.edge_count--;
    if (parameters->snapshot.edge_count == 0) {
        free(parameters->snapshot.edge_array);
        parameters->snapshot.edge_array = NULL;
        return 0;
    }

    realloc_array(&parameters->snapshot.edge_array, parameters->snapshot.edge_count * sizeof(edge_t));
    return (int)parameters->snapshot.edge_count;
}

int RemoveReferenceEdge(node_t* node, int edge_index) {
    if (!node || !node->edges) return 1;

    int index = -1;
    for (int i = 0; i < node->edge_count; i++)
    {
        if (node->edges[i] == edge_index)
        {
            index = i;
            break;
        }
    }
    if (index == -1) return 1;
    if (index < node->edge_count - 1)
    {
        memmove(node->edges + index, node->edges + index + 1, (node->edge_count - index - 1) * sizeof(int));
    }
    node->edge_count--;
    if (node->edge_count == 0) {
        free(node->edges);
        node->edges = NULL;
        return 1;
    }
    if (!realloc_array(&node->edges, node->edge_count * sizeof(int)))
    {
        return 0;
    }
    return 1;
}

int EdgesCount(model_parameters_t* parameters, node_t* node) {
    int count = 0;
    for (int i = 0; i < parameters->snapshot.edge_count; i++) {
        if (parameters->snapshot.edge_array[i].node_a == node || parameters->snapshot.edge_array[i].node_a == node)
            count++;
    }
    return count;
}

int EdgeExists(model_parameters_t* parameters, node_t* node_a, node_t* node_b)
{
    for (int i = 0; i < node_a->edge_count; i++)
    {
        edge_t edge = parameters->snapshot.edge_array[node_a->edges[i]];
        if (edge.node_a == node_b || edge.node_b == node_b)
            return 1;
    }
    return 0;
}

int RandomProbability(model_parameters_t* parameters) {
    return RandomInt(parameters, 0, PROBABILITY_FACTOR);
}

int RandomInt(model_parameters_t* parameters, int min, int max) {
    set_random_seed(parameters->snapshot.rng_state);
    parameters->snapshot.total_random_uses++;
    int r = generate_random() % (max - min) + min;
    parameters->snapshot.rng_state = get_random_seed();
    return r;
}

unsigned int CalculateTransmissionProbability(model_parameters_t* parameters, edge_t* edge,node_t** susceptible_node) {
    if (edge->node_a->compartment == Infected)
    {
        *susceptible_node = edge->node_b;
    }
    else
    {
        *susceptible_node = edge->node_a;
    }

    float age_multiplier = parameters->config.age_group_multipliers[(*susceptible_node)->age_group].transmission_multiplier;
    float distance_multiplier = (1.f - (parameters->config.distance_effect/MAX_DISTANCE_EFFECT)) + parameters->config.distance_effect/MAX_DISTANCE_EFFECT * ((float)MAX_DISTANCE_POSSIBLE_TRANSMISSION/2.f / (float)edge->distance)/MAX_DISTANCE_EFFECT;
    return clamp((unsigned int)((float)parameters->config.transmission_probability * age_multiplier * distance_multiplier), 0, PROBABILITY_FACTOR - 1);
}

unsigned int CalculateRecoveryProbability(model_parameters_t* parameters, node_t* node) {
    if (node->compartment != Infected)
        return 0;
    unsigned int min_ticks = parameters->config.min_ticks_infected;
    int delta_time = parameters->snapshot.current_tick - node->last_infected_tick;
    if (delta_time < min_ticks)
        return 0;
    float age_multiplier = parameters->config.age_group_multipliers[node->age_group].recovery_multiplier;
    double time_multiplier = 1.0;
    if (min_ticks > 0)
        time_multiplier = (double)delta_time / (2.0 * (double)min_ticks);
    return clamp((unsigned int)((float)parameters->config.recovery_probability * time_multiplier * age_multiplier), 0, PROBABILITY_FACTOR - 1);
}

int AttemptEdge(model_parameters_t* parameters, node_t* node_a, node_t* node_b, unsigned int distance_cm) {
    if (node_a->edge_count >= parameters->config.max_edges || node_b->edge_count <= parameters->config.max_edges)
        return -1;
    int rng = RandomProbability(parameters);
    if (rng < parameters->config.edge_gain_probability)
    {
        int id = parameters->snapshot.all_edge_count++;
        AddEdge(parameters, CreateEdge(parameters, id, node_a, node_b, distance_cm));
        return id;
    }
    return -1;
}

void EdgeTick(model_parameters_t* parameters, edge_t* edge) {
    // If one of the nodes are infected and one of them are susceptible the sum of their compartments would be 1. If not, return.
    if (edge->node_a->compartment + edge->node_b->compartment != 1
        || edge->node_a->last_infected_tick == parameters->snapshot.current_tick
        || edge->node_b->last_infected_tick == parameters->snapshot.current_tick)
    {
        return;
    }
    node_t* susceptible_node;



    int rng = RandomProbability(parameters);
    parameters->snapshot.model_stats.transmission_attempts++;
    if (rng < CalculateTransmissionProbability(parameters, edge, &susceptible_node))
    {
        edge->successful_transmission = (int)parameters->snapshot.current_tick;
        parameters->snapshot.model_stats.transmission_successes++;
        if (!ChangeNodeCompartment(parameters, susceptible_node, Infected))
        {
            // Error Handle
        }
    }
}

void NodeTick(model_parameters_t* parameters, node_t* node) {
    if (node->compartment != Infected || node->last_infected_tick == parameters->snapshot.current_tick)
    {
        return;
    }
    parameters->snapshot.model_stats.total_elapsed_infected_time++;
    int rng = RandomProbability(parameters);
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
    if (!node || new_compartment >= COMPARTMENT_AMOUNT || (node->compartment + 1) % COMPARTMENT_AMOUNT != new_compartment) // Don't forget this, in case this we change our approach and you can change compartments in other ways.
    {
        // Error handle?
        return 0;
    }
    node->compartment = new_compartment;
    switch (new_compartment)
    {
    case Infected:
        node->last_infected_tick = (int)parameters->snapshot.current_tick;
        node->infection_count++;

        parameters->snapshot.model_stats.susceptible_count--;
        parameters->snapshot.model_stats.infected_count++;
        break;
    case Recovered:
        node->last_recovered_tick = (int)parameters->snapshot.current_tick;
        node->recovery_count++;

        parameters->snapshot.model_stats.infected_count--;
        parameters->snapshot.model_stats.recovered_count++;
        break;
    }
    return 1;
}

void ApplyNodeChanges(model_parameters_t* parameters)
{

}
unsigned int CalculateEdgeProbability(model_parameters_t* parameters, node_t* node) {
    float age_multiplier = parameters->config.age_group_multipliers[node->age_group].edge_multiplier;
    return (unsigned int)((float)parameters->config.initial_edge_probability * age_multiplier);
}

void InitializeModel(model_parameters_t* parameters) {
    if (parameters->config.start_simulation_seed == 0) {
        parameters->config.start_simulation_seed = time(NULL);
    }
    set_random_seed(parameters->config.start_simulation_seed);
    parameters->snapshot.init_seed = parameters->config.start_simulation_seed;
    parameters->snapshot.rng_state = get_random_seed();

    parameters->snapshot.node_array = malloc(sizeof(node_t)*parameters->config.population_count);
    for (int i = 0; i < parameters->config.population_count; i++) {
        parameters->snapshot.node_array[i] = CreateNode(parameters, parameters->snapshot.node_count++,RandomInt(parameters,0,AGE_GROUP_AMOUNT));
    }

    int infected_count = 0;
    while (infected_count < parameters->config.patient_zero_count)
    {
        int index = RandomInt(parameters, 0, parameters->config.population_count);
        if (parameters->snapshot.node_array[index].compartment != Infected)
        {
            parameters->snapshot.node_array[index].compartment = Infected;
            parameters->snapshot.node_array[index].last_infected_tick = 0;
            infected_count++;
        }
    }
    parameters->snapshot.model_stats.susceptible_count = parameters->snapshot.node_count - infected_count;
    parameters->snapshot.model_stats.infected_count = infected_count;


    int *target_degree = malloc(parameters->snapshot.node_count * sizeof(int));
    int total_stubs = 0;
    int extra_edges = parameters->config.max_edges - parameters->config.min_edges;
    for (int i = 0; i < parameters->snapshot.node_count; i++)
    {
        target_degree[i] = parameters->config.min_edges;
        for (int j = 0; j < extra_edges; j++)
        {
            if (RandomProbability(parameters) < CalculateEdgeProbability(parameters, &parameters->snapshot.node_array[i]))
                target_degree[i] += 1;
        }
        total_stubs += target_degree[i];
    }

    // Fix odd stubs so every stub has a pairing
    if (total_stubs % 2 == 1)
    {
        int* d = &target_degree[RandomInt(parameters, 0, parameters->snapshot.node_count)];
        if (*d == parameters->config.max_edges)
        {
            (*d)--;
            total_stubs--;
        }
        else
        {
            (*d)++;
            total_stubs++;
        }
    }

    // Stubs
    int* stubs = malloc(total_stubs * sizeof(int));
    int s = 0;
    for (int i = 0; i < parameters->snapshot.node_count; i++)
    {
        for (int j = 0; j < target_degree[i]; j++)
        {
            stubs[s++] = i;
        }
    }
    // Shuffle
    for (int i = total_stubs - 1; i > 0; i--)
    {
        int j = RandomInt(parameters, 0, i + 1);
        int tmp = stubs[i];
        stubs[i] = stubs[j];
        stubs[j] = tmp;
    }

    // Create the edges
    for (int i = 0; i + 1 < total_stubs; i += 2)
    {
        node_t* node_a = &parameters->snapshot.node_array[stubs[i]];
        node_t* node_b = &parameters->snapshot.node_array[stubs[i + 1]];
        if (node_a == node_b)
            continue;
        if (node_a->edge_count >= parameters->config.max_edges || node_b->edge_count >= parameters->config.max_edges)
            continue;
        if (EdgeExists(parameters, node_a, node_b))
            continue;
        int dist = parameters->config.max_distance;
        float a_mult = parameters->config.age_group_multipliers[node_a->age_group].distance_multiplier;
        float b_mult = parameters->config.age_group_multipliers[node_b->age_group].distance_multiplier;
        float mult = (a_mult + b_mult)/2.f;
        int delta = parameters->config.max_distance - parameters->config.min_distance;
        dist -= RandomInt(parameters,  0, max(1, delta/mult)) * mult;
        AddEdge(parameters, CreateEdge(parameters, parameters->snapshot.all_edge_count, node_a, node_b, dist));
    }

    // Guarantee Minimum Edges
    for (int i = 0; i < parameters->snapshot.node_count; i++)
    {
        node_t* node = &parameters->snapshot.node_array[i];
        int guard = 0; // Use a loop guard to stop looping if randomness isn't on our side.
        while (node->edge_count < parameters->config.min_edges && guard++ < parameters->snapshot.node_count * 4)
        {
            int j = RandomInt(parameters, 0, parameters->snapshot.node_count);
            if (j == i)
                continue;
            node_t* other = &parameters->snapshot.node_array[j];
            if (other->edge_count >= parameters->config.max_edges)
                continue;
            if (EdgeExists(parameters, node, other))
                continue;
            int dist = parameters->config.max_distance;
            float a_mult = parameters->config.age_group_multipliers[node->age_group].distance_multiplier;
            float b_mult = parameters->config.age_group_multipliers[other->age_group].distance_multiplier;
            float mult = (a_mult + b_mult)/2.f;
            int delta = parameters->config.max_distance - parameters->config.min_distance;
            dist -= RandomInt(parameters,  0, max(1, delta/mult)) * mult;
            AddEdge(parameters, CreateEdge(parameters, parameters->snapshot.all_edge_count, node, other, dist));
        }
    }
    free(target_degree);
    free(stubs);

    parameters->snapshot.rng_state = get_random_seed();
}

void FreeNodes(node_t* nodes, int count)
{
    if (nodes == NULL)
        return;
    for (unsigned int i = 0; i < count; i++) {
        free(nodes[i].edges);
    }
    free(nodes);
    nodes = NULL;
}

int CopyModel(model_parameters_t* src, model_parameters_t* dest)
{
    dest->config = src->config;
    return CopySnapshot(&src->snapshot, &dest->snapshot);
}

void FreeModel(model_parameters_t* parameters)
{
    if (!parameters)
        return;
    FreeSnapshot(&parameters->snapshot);
}

int CopySnapshot(const model_snapshot_t* src, model_snapshot_t* dest)
{
    dest->model_stats = src->model_stats;
    dest->current_tick = src->current_tick;
    dest->node_count = src->node_count;
    dest->edge_count = src->edge_count;
    dest->all_edge_count = src->all_edge_count;
    dest->init_seed = src->init_seed;
    dest->total_random_uses = src->total_random_uses;
    dest->rng_state = src->rng_state;

    dest->node_array = NULL;
    dest->edge_array = NULL;

    if (dest->node_count == 0)
    {
        return 1;
    }
    dest->node_array = malloc(dest->node_count * sizeof(node_t));
    if (dest->node_array == NULL) return 0;
    for (int i = 0; i < dest->node_count; i++)
    {
        node_t* node = &src->node_array[i];
        node_t dn = {.id = node->id, .compartment = node->compartment, .last_infected_tick = node->last_infected_tick, .edge_count = node->edge_count, .edges = NULL, .last_recovered_tick = node->last_recovered_tick, .infection_count = node->infection_count, .recovery_count = node->recovery_count, .age_group = node->age_group};
        if (dn.edge_count > 0)
        {
            dn.edges = malloc(dn.edge_count * sizeof(int));
            memcpy(dn.edges, node->edges, dn.edge_count * sizeof(int));
        }
        dest->node_array[i] = dn;
    }

    if (dest->edge_count > 0)
    {
        dest->edge_array = malloc(dest->edge_count * sizeof(edge_t));
        if (dest->edge_array == NULL)
        {
            FreeNodes(dest->node_array, dest->node_count);
            dest->node_array = NULL;
            return 0;
        }

        for (int i = 0; i < dest->edge_count; i++)
        {
            edge_t* edge = &src->edge_array[i];
            edge_t de = {
                .node_a = &dest->node_array[edge->node_a->id],
                .node_b = &dest->node_array[edge->node_b->id],
                .id = edge->id,
                .start_tick = edge->start_tick,
                .successful_transmission = edge->successful_transmission,
                .distance = edge->distance
            };
            dest->edge_array[i] = de;
        }
    }
    return 1;
}

void FreeSnapshot(model_snapshot_t* snapshot)
{
    if (!snapshot)
        return;
    if (snapshot->node_array) {
        FreeNodes(snapshot->node_array, snapshot->node_count);
        snapshot->node_array = NULL;
    }
    free(snapshot->edge_array);
    snapshot->edge_array = NULL;
    snapshot->node_count = 0;
    snapshot->edge_count = 0;
    snapshot->all_edge_count = 0;
}

int RestoreSnapshot(model_parameters_t* live, const model_snapshot_t* src)
{
    FreeSnapshot(&live->snapshot);
    if (!CopySnapshot(src, &live->snapshot))
        return 0;
    set_random_seed(live->snapshot.rng_state);
    return 1;
}

void TimeTick(model_parameters_t* parameters) {
    for (int i = 0; i < parameters->snapshot.edge_count; i++)
    {
        EdgeTick(parameters, &parameters->snapshot.edge_array[i]);
    }
    for (int i = 0; i < parameters->snapshot.node_count; i++)
    {
        NodeTick(parameters, &parameters->snapshot.node_array[i]);
    }
    parameters->snapshot.current_tick++;
}

void RunTicks(model_parameters_t* parameters, int ticks)
{
    RunTicksAndRun(parameters, ticks, NULL);
}

void RunTicksAndRun(model_parameters_t* parameters, int ticks, void (*tick_callback)(model_parameters_t*))
{
    if (!parameters || ticks < 1)
        return;
    for (int i = 0; i < ticks; i++)
    {
        TimeTick(parameters);
        if (tick_callback != NULL)
            tick_callback(parameters);
    }
    parameters->snapshot.rng_state = get_random_seed();
}