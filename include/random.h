//
// Created by Benja on 18-11-2026.
//
#ifndef RANDOM_MAX
#define RANDOM_MAX 2147483648
#endif

// https://stackoverflow.com/a/10198842

void set_random_seed(unsigned long seed);
unsigned long get_random_seed(void);
unsigned long generate_random(void);