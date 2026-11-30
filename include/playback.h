//
// Created by Benjamin on 30/11/2026.
//

#ifndef P1_PROJECT_PLAYBACK_H
#define P1_PROJECT_PLAYBACK_H

#include <stdint.h>
#include <stdlib.h>

#include "model.h"
#define MAX_SNAPSHOTS 64
#define MAX_TICKS_PER_FRAME 16

typedef struct
{
    model_snapshot_t frontier_snapshot;
    uint64_t last_ns;
    model_snapshot_t* checkpoints;
    double accumulator;
    int checkpoint_count;
    int playing;
    unsigned int ticks_per_second;
    int view_tick;
    int last_checkpoint_tick;
    // frontier, noun (/frʌnˈtɪər/): fig. A frontier is also a border between what is known and what is not known
    int frontier_tick;
    int stride;
    int finished;
} playback_t;


void playback_reset(model_parameters_t* parameters, playback_t* playback, uint64_t now_ns);
void playback_update(model_parameters_t* parameters, playback_t* playback, uint64_t now_ns);
void playback_advance_tick(model_parameters_t* parameters, playback_t* playback);
/**
 *
 * @param playback Pointer to the playback struct
 * @param tick The tick to seek
 * @return Returns the index to the snapshot closest to tick in playback->checkpoints
 */
int playback_seek(playback_t* playback, int tick);
int playback_restore_snapshot(model_parameters_t* live, playback_t* playback, int tick);
static inline playback_t playback_create(uint64_t now_ns)
{
    playback_t p = {
        .checkpoint_count = 0,
        .playing = 0,
        .ticks_per_second = 10,
        .view_tick = 0,
        .last_checkpoint_tick = 0,
        .frontier_tick = 0,
        .accumulator = 0,
        .stride = 1,
        .finished = 0,
        .last_ns = now_ns,
        .checkpoints = calloc(MAX_SNAPSHOTS, sizeof(model_snapshot_t))
    };
    return p;
}

#endif //P1_PROJECT_PLAYBACK_H
