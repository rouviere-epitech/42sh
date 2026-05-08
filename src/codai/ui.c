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
#include "global.h"

static int chat_main_loop(shell_parameters_t *shell)
{
    return SUCCESS;
}

int codai_new_chat(shell_parameters_t *shell)
{
    char *username = my_getenv(shell->env, "USERNAME");

    if (username)
        printf("Bonjour %s, quelle est la mission du jour ?\n", username);
    else
        printf("Bonjour, quelle est la mission du jour ?\n");
    return chat_main_loop(shell);
}

int launch_codai(shell_parameters_t *shell)
{
    int api_key = load_dotenv(shell, "API_KEY");

    if (api_key != SUCCESS) {
        printf("codai: NO API KEY FOUND.\n");
        return EXIT_FAIL;
    }
    return codai_new_chat(shell);
}
