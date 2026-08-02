#ifndef SPAWNER_H
#define SPAWNER_H

#include <stdbool.h>
#include "spike.h"
#include "bird.h"

#define MAX_SPIKES 5
#define MAX_BIRDS 2

void spawner_init(void);
void spawner_update(void);
void spawner_set_difficulty(int level); // 0 = base, increases

int spawner_get_spike_count(void);
Spike *spawner_get_spikes(void);
int spawner_get_bird_count(void);
Bird *spawner_get_birds(void);

#endif