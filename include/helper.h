//
// Created by Benja on 20-11-2026.
//

#ifndef P1_PROJECT_HELPER_H
#define P1_PROJECT_HELPER_H
#include <stddef.h>

int realloc_array(void* array, size_t size);
int array_remove_from(void* array, int index, int* count);

#define min(a, b) ((a > b) ? b : a)
#define max(a, b) (((a > b) ? a : b))
#define clamp(value, minimum, maximum) min(max(value, minimum), maximum)

#endif //P1_PROJECT_HELPER_H
