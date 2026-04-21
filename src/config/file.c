/*
** EPITECH PROJECT, 2025
** file.c
** File description:
** This file manage the config file.
*/
#include "global.h"

void config_innit(shell_parameters_t *shell)
{
    FILE *fp = fopen(".codshrc", "a");

    if (!fp) {
        perror("Failed to create or open the config file (.codshrc).\n");
        exit(EXIT_FAIL);
    }
    shell->config = fp;
    fclose(fp);
}
