//
// Created by Benja on 20-11-2026.
//

#include <stdlib.h>
#include "helper.h"

#include <string.h>

int realloc_array(void* array, size_t size) {
    void** ptr = array;
    void* new_buffer = realloc(*ptr, size);
    if (size != 0 && new_buffer == NULL)
        return 0;
    *ptr = new_buffer;
    return 1;
}

int array_remove_from(void* array, int index, int* count)
{
    //Doesn't work
    memmove(&array[index], &array[index + 1], (*count - index - 1)*sizeof(array[0]));
    if (!realloc_array(&array, --(*count)*sizeof(void*)))
    {
        return -1;
    }
    return *count;
}