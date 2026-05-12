/*
** EPITECH PROJECT, 2026
** array_insert.c
** File description:
** Insert an element in a dynamic array at a specific index
*/
#include <stdlib.h>
#include "array.h"
#include "global.h"

int realloc_array(array_t *array)
{
    size_t new_capacity = array->capacity * 2;
    void **new_data = malloc(new_capacity * sizeof(void *));

    if (new_data == NULL)
        return EXIT_FAIL;
    for (size_t i = 0; i < array->count; i++)
        new_data[i] = array->data[i];
    for (size_t i = array->count; i < new_capacity; i++)
        new_data[i] = NULL;
    free(array->data);
    array->data = new_data;
    array->capacity = new_capacity;
    return SUCCESS;
}

int array_insert(array_t *array, int index, void *element)
{
    index = format_array_index(array, index, 0);
    while (array->count + 1 >= array->capacity) {
        if (realloc_array(array) == EXIT_FAIL)
            return EXIT_FAIL;
    }
    for (int i = array->count; i > index; i--)
        array->data[i] = array->data[i - 1];
    array->data[index] = element;
    array->count++;
    return SUCCESS;
}
