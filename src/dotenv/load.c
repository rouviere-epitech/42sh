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

static int get_value(char line[256], shell_parameters_t *shell,
    char *to_search)
{
    char *key = strtok(line, "=");
    char *value = strtok(NULL, "=");

    if (key && value) {
        my_setenv(shell, to_search, value);
        return SUCCESS;
    } else
        return EXIT_FAIL;
    return EXIT_FAIL;
}

int load_dotenv(shell_parameters_t *shell, char *to_search)
{
    FILE *file = fopen(".env", "r");
    char line[256];
    int found = EXIT_FAIL;
    size_t keylen;

    if (!file)
        return EXIT_FAIL;
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = 0;
        keylen = strlen(to_search);
        if (strlen(line) > keylen &&
            strncmp(to_search, line, keylen) == 0 &&
            line[keylen] == '=') {
            found = get_value(line, shell, to_search);
        }
    }
    fclose(file);
    return found;
}
