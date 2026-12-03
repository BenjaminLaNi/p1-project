//
// Created by Benja on 18-11-2026.
//

#include "random.h"

static unsigned long next_seed = 1;

void set_random_seed(unsigned long seed) {
    next_seed = seed;
}

unsigned long get_random_seed() {
    return next_seed;
}

unsigned long generate_random() {
    next_seed = next_seed * 1103515245 + 12345;
    return next_seed/65536 % (RANDOM_MAX + 1);
}
