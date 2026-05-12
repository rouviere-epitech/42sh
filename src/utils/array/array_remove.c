/*
** EPITECH PROJECT, 2026
** array_remove.c
** File description:
** Remove an element from a dynamic array at a specific index
*/
#include "array.h"
#include "global.h"

int array_remove(array_t *array, int raw_index, bool destroy_element)
{
    size_t index = format_array_index(array, raw_index, 1);

    if (index < 0 || index >= array->count)
        return EXIT_FAIL;
    if (destroy_element && array->destroy_element)
        array->destroy_element(array->data[index]);
    for (size_t i = index; i < array->count - 1; i++)
        array->data[i] = array->data[i + 1];
    array->count--;
    array->data[array->count] = NULL;
    return SUCCESS;
}
