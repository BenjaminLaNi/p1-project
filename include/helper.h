//
// Created by Benja on 20-11-2026.
//

#ifndef P1_PROJECT_HELPER_H
#define P1_PROJECT_HELPER_H
#include <stddef.h>

int realloc_array(void* array, size_t size);
int array_remove_from(void* array, int index, int* count);

#define clamp(value, min, max) __min(__max(value, min), max)

#endif //P1_PROJECT_HELPER_H
