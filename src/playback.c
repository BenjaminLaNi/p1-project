//
// Created by Benjamin on 30/11/2026.
//
#include "playback.h"

#include <stdlib.h>
#include <string.h>

#include "helper.h"
#include "tracy.h"

void playback_reset(model_parameters_t* parameters, playback_t* playback, uint64_t now_ns)
{
    for (int i = 0; i < playback->checkpoint_count; i++)
    {
        FreeSnapshot(&playback->checkpoints[i]);
    }
    FreeSnapshot(&playback->frontier_snapshot);
    free(playback->checkpoints);
    *playback = playback_create(now_ns);
    CopySnapshot(&parameters->snapshot, &playback->checkpoints[0]);
    CopySnapshot(&parameters->snapshot, &playback->frontier_snapshot);
    playback->checkpoint_count++;
}

void playback_update(model_parameters_t* parameters, playback_t* playback, uint64_t now_ns)
{
    if (!parameters || parameters->snapshot.node_count == 0)
    {
        playback->last_ns = now_ns;
        return;
    }

    TracyCPlotI("susceptible", (int64_t)parameters->snapshot.model_stats.susceptible_count);
    TracyCPlotI("infected", (int64_t)parameters->snapshot.model_stats.infected_count);
    TracyCPlotI("recovered", (int64_t)parameters->snapshot.model_stats.recovered_count);
    TracyCPlotI("edges", (int64_t)parameters->snapshot.edge_count);
    TracyCPlotI("view_tick", (int64_t)playback->view_tick);

    double delta = clamp((now_ns - playback->last_ns) / 1e9, 0.f, 0.25f); // 1e9: nanosecond
    playback->last_ns = now_ns;
    if (!playback->playing)
        return;

    playback->accumulator += delta * (double)playback->ticks_per_second;

    int n = min((int)playback->accumulator, MAX_TICKS_PER_FRAME);
    playback->accumulator -= (double)n;
    for (int t = 0; t < n; t++)
    {
        if (playback->view_tick < playback->frontier_tick || parameters->snapshot.model_stats.infected_count > 0)
            playback_advance_tick(parameters, playback);
        else
        {
            playback->playing = 0;
            break;
        }
    }
}

void playback_advance_tick(model_parameters_t* parameters, playback_t* playback)
{
    if (playback->view_tick < playback->frontier_tick)
    {
        playback_restore_snapshot(parameters, playback, playback->view_tick + 1);
    }
    else if (playback->view_tick == playback->frontier_tick)
    {
        if (playback->finished)
            return;
        TimeTick(parameters);
        FreeSnapshot(&playback->frontier_snapshot);
        CopySnapshot(&parameters->snapshot, &playback->frontier_snapshot);
        playback->frontier_tick++;
        playback->view_tick++;
        if (parameters->snapshot.model_stats.infected_count == 0)
        {
            playback->playing = 0;
            playback->finished = 1;
            parameters->snapshot.model_stats.eradicated_tick = playback->frontier_tick;
        }
    }
    int stride = max(playback->frontier_tick/MAX_SNAPSHOTS, 1);
    if (
        playback->view_tick % stride == 0 && playback->last_checkpoint_tick < playback->view_tick)
    {
        if (playback->checkpoint_count == MAX_SNAPSHOTS && stride > playback->stride)
        {
            TracyCZoneN(ctx, "CompactCheckpoints", 1);
            for (int i = 1; i < playback->checkpoint_count; i += 2)
                FreeSnapshot(&playback->checkpoints[i]);
            int j = 1;
            for (int i = 2; i < playback->checkpoint_count; i += 2)
            {
                playback->checkpoints[j++] = playback->checkpoints[i];
                playback->checkpoints[i].node_array = NULL;
                playback->checkpoints[i].edge_array = NULL;
                playback->checkpoints[i].node_changes_array = NULL;
            }
            playback->checkpoint_count = j;
            playback->last_checkpoint_tick = playback->checkpoints[j - 1].current_tick;
            TracyCZoneEnd(ctx);
        }
        if (playback->checkpoint_count < MAX_SNAPSHOTS)
        {
            CopySnapshot(&parameters->snapshot, &playback->checkpoints[playback->checkpoint_count++]);
            playback->last_checkpoint_tick = playback->view_tick;
        }
    }
    playback->stride = stride;
}

int playback_seek(playback_t* playback, int tick)
{
    // Check if tick is more than the frontier tick
    if (playback->frontier_tick < tick || tick < 0)
        return -1;

    int index = 0;
    for (int i = 1; i < playback->checkpoint_count; i++)
    {
        if (playback->checkpoints[i].current_tick > tick)
            return index;
        if (playback->checkpoints[i].current_tick == tick)
            return i;
        index = i;
    }
    return index;
}

int playback_restore_snapshot(model_parameters_t* live, playback_t* playback, int tick)
{
    if (tick == playback->frontier_tick)
    {
        if (!RestoreSnapshot(live, &playback->frontier_snapshot))
            return 0;
        playback->view_tick = tick;
        return 1;
    }
    int index = playback_seek(playback, tick);
    if (index == -1)
        return 0;
    model_parameters_t tmp;
    memset(&tmp, 0, sizeof(tmp));
    tmp.config = live->config;
    if (!CopySnapshot(&playback->checkpoints[index], &tmp.snapshot))
        return 0;
    if (tmp.snapshot.current_tick < tick)
    {
        int n = tick - tmp.snapshot.current_tick;
        RunTicks(&tmp, n);
    }

    FreeSnapshot(&live->snapshot);
    live->snapshot = tmp.snapshot;
    // Null temporary snapshot pointers, so free doesn't affect the live pointers.
    tmp.snapshot.node_array = NULL;
    tmp.snapshot.edge_array = NULL;
    tmp.snapshot.node_changes_array = NULL;
    FreeSnapshot(&tmp.snapshot);
    set_random_seed(live->snapshot.rng_state);
    playback->view_tick = tick;
    return 1;
}
