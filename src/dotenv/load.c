/*
** EPITECH PROJECT, 2026
** apply_expansions.c
** File description:
** Apply expansions to the command arguments before execution
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "env.h"
#include "global.h"

int load_env(shell_parameters_t *shell, char *to_search)
{
    FILE *file = fopen(".env", "r");
    char line[256];
    int found = EXIT_FAIL;
    char *key = NULL;
    char *value = NULL;

    if (!file)
        return EXIT_FAIL;
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = 0;
        if (strncmp(to_search, line, strlen(to_search))
            && line[strlen(to_search)] == '=') {
            found = SUCCESS;
        }
    }
    fclose(file);
    return found;
}
