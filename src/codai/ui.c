/*
** EPITECH PROJECT, 2026
** apply_expansions.c
** File description:
** Apply expansions to the command arguments before execution
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dotenv.h"
#include "global.h"
#include "env.h"

int codai_new_chat(shell_parameters_t *shell)
{
    char *username = my_getenv(shell->env, "USERNAME");

    if (username)
        printf("Bonjour %s, comment je peux vous aider ?\n", username);
    else
        printf("Bonjour, comment je peux vous aider ?\n");
}
