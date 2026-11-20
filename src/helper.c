//
// Created by Benja on 20-11-2026.
//

#include <stdlib.h>
#include "helper.h"

int realloc_array(void* array, size_t size) {
    void** ptr = array;
    void* new_buffer = realloc(*ptr, size);
    if (size != 0 && new_buffer == NULL)
        return 0;
    *ptr = new_buffer;
    return 1;
}