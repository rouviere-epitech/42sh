/*
** EPITECH PROJECT, 2026
** shell_output.c
** File description:
** Shell output buffer helpers
*/
#include <stdlib.h>
#include <string.h>
#include "global.h"
#include "shell.h"

int shell_output_clear(shell_parameters_t *shell)
{
    if (!shell)
        return EXIT_FAIL;
    free(shell->output_buffer);
    shell->output_buffer = NULL;
    shell->output_len = 0;
    return SUCCESS;
}

int shell_output_append(shell_parameters_t *shell, const char *output,
    size_t len)
{
    char *new_buffer = NULL;

    if (!shell || !output)
        return EXIT_FAIL;
    new_buffer = realloc(shell->output_buffer, shell->output_len + len + 1);
    if (!new_buffer)
        return EXIT_FAIL;
    shell->output_buffer = new_buffer;
    memcpy(shell->output_buffer + shell->output_len, output, len);
    shell->output_len += len;
    shell->output_buffer[shell->output_len] = '\0';
    return SUCCESS;
}
