//
// Created by Benjamin on 30/11/2026.
//

#ifndef P1_PROJECT_PLAYBACK_H
#define P1_PROJECT_PLAYBACK_H

#include "model.h"
#define MAX_SNAPSHOTS 64

typedef struct
{
    int playing;
    int ticks_per_second;
    int view_tick;
    // frontier, noun (/frʌnˈtɪər/): fig. A frontier is also a border between what is known and what is not known
    int frontier_tick;
    int accumulator;

} playback_t;

void playback_update(model_parameters_t* parameters);
extern inline playback_t playback_create()
{
    playback_t p = {0, 10, 0, 0, 0};
    return p;
}

#endif //P1_PROJECT_PLAYBACK_H
