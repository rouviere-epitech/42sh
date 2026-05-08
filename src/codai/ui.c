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

static int print_answer(char *command)
{
    FILE *fp = popen(command, "r");
    char buffer[2048];

    if (fp == NULL) {
        printf("CodAI: something went wrong. Please try again.\n");
        return EXIT_FAIL;
    }
    while (fgets(buffer, sizeof(buffer), fp) != NULL)
        printf("%s", buffer);
    pclose(fp);
    return SUCCESS;
}

static int send_prompt(shell_parameters_t *shell, char *prompt)
{
    char command[4096];
    char *api_key = my_getenv(shell->env, "API_KEY");
    char *model = "openai/gpt-oss-120b";

    if (!api_key)
        return EXIT_FAIL;
    snprintf(command, sizeof(command),
        "curl https://api.groq.com/openai/v1/chat/completions -s "
        "-H \"Content-Type: application/json\" "
        "-H \"Authorization: Bearer %s\" "
        "-d '{"
        "\"model\": \"%s\", "
        "\"messages\": [{\"role\": \"user\", \"content\": \"%s\"}]"
        "}'",
        api_key, model, prompt);
    return print_answer(command);
}

static int chat_main_loop(shell_parameters_t *shell)
{
    char line[256];

    while (1) {
        printf("codAI > ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin))
            break;
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, ":exit") == SUCCESS)
            return COMMAND_FOUND;
        if (send_prompt(shell, line))
            return EXIT_FAIL;
        printf("\n");
    }
    return COMMAND_ERROR;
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
        return COMMAND_ERROR;
    }
    return codai_new_chat(shell);
}
