/*
** EPITECH PROJECT, 2026
** codai/ui.c
** File description:
** CodAI builtin user interface
*/
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "dotenv.h"
#include "env.h"
#include "global.h"
#include "shell.h"
#include "utils.h"

static char *json_escape(const char *str)
{
    size_t len = 0;
    char *escaped = NULL;

    for (size_t i = 0; str[i] != '\0'; i++)
        len += (str[i] == '"' || str[i] == '\\') ? 2 : 1;
    escaped = malloc(len + 1);
    if (!escaped)
        return NULL;
    len = 0;
    for (size_t i = 0; str[i] != '\0'; i++) {
        if (str[i] == '"' || str[i] == '\\')
            escaped[len++] = '\\';
        escaped[len++] = str[i];
    }
    escaped[len] = '\0';
    return escaped;
}

static char *build_prompt(char **args, size_t start)
{
    size_t len = 0;
    char *prompt = NULL;

    for (size_t i = start; args && args[i] != NULL; i++)
        len += strlen(args[i]) + (args[i + 1] != NULL);
    if (len == 0)
        return NULL;
    prompt = malloc(len + 1);
    if (!prompt)
        return NULL;
    prompt[0] = '\0';
    for (size_t i = start; args[i] != NULL; i++) {
        strcat(prompt, args[i]);
        if (args[i + 1] != NULL)
            strcat(prompt, " ");
    }
    return prompt;
}

static int write_all(int fd, const char *content)
{
    size_t len = strlen(content);
    ssize_t written = 0;

    while (len > 0) {
        written = write(fd, content, len);
        if (written <= 0)
            return EXIT_FAIL;
        content += written;
        len -= written;
    }
    return SUCCESS;
}

static char *create_request_file(const char *model, const char *prompt,
    char path[32])
{
    int fd = mkstemp(path);
    char *escaped = json_escape(prompt);
    char *body = NULL;
    size_t len = 0;

    if (fd == -1 || !escaped) {
        if (fd != -1)
            close(fd);
        free(escaped);
        return NULL;
    }
    len = strlen(model) + strlen(escaped) + 96;
    body = malloc(len);
    if (!body) {
        close(fd);
        free(escaped);
        unlink(path);
        return NULL;
    }
    snprintf(body, len, "{\"model\":\"%s\",\"messages\":[{\"role\":\"user\","
        "\"content\":\"%s\"}]}", model, escaped);
    free(escaped);
    if (write_all(fd, body) == EXIT_FAIL) {
        close(fd);
        free(body);
        unlink(path);
        return NULL;
    }
    close(fd);
    return body;
}

static char *read_response(FILE *fp)
{
    char buffer[4096];
    size_t bytes = 0;
    char *response = strdup("");
    char *new_response = NULL;

    if (!response)
        return NULL;
    bytes = fread(buffer, 1, sizeof(buffer) - 1, fp);
    while (bytes > 0) {
        buffer[bytes] = '\0';
        new_response = realloc(response, strlen(response) + bytes + 1);
        if (!new_response) {
            free(response);
            return NULL;
        }
        response = new_response;
        strcat(response, buffer);
        bytes = fread(buffer, 1, sizeof(buffer) - 1, fp);
    }
    return response;
}

static char *find_json_value(char *response, const char *key)
{
    char needle[64];
    char *cursor = NULL;

    snprintf(needle, sizeof(needle), "\"%s\"", key);
    cursor = strstr(response, needle);
    if (!cursor)
        return NULL;
    cursor = strchr(cursor + strlen(needle), ':');
    if (!cursor)
        return NULL;
    cursor++;
    while (*cursor == ' ' || *cursor == '\t')
        cursor++;
    return *cursor == '"' ? cursor + 1 : NULL;
}

static char read_json_escape(char **cursor)
{
    char escaped = **cursor;

    (*cursor)++;
    if (escaped == 'u') {
        for (int i = 0; i < 4 && **cursor != '\0'; i++)
            (*cursor)++;
        return '?';
    }
    if (escaped == 'n')
        return '\n';
    if (escaped == 't')
        return '\t';
    if (escaped == 'r')
        return '\r';
    if (escaped == '"' || escaped == '\\' || escaped == '/')
        return escaped;
    return escaped;
}

static char *parse_json_string(char *cursor)
{
    char *value = malloc(strlen(cursor) + 1);
    size_t len = 0;

    if (!value)
        return NULL;
    while (*cursor != '\0') {
        if (*cursor == '"')
            break;
        if (*cursor == '\\') {
            cursor++;
            if (*cursor == '\0')
                break;
            value[len++] = read_json_escape(&cursor);
            continue;
        }
        value[len++] = *cursor;
        cursor++;
    }
    value[len] = '\0';
    return value;
}

static int print_api_answer(char *response)
{
    char *cursor = find_json_value(response, "content");
    char *answer = NULL;

    if (!cursor)
        cursor = find_json_value(response, "message");
    if (!cursor) {
        printf("codai: unable to parse API response.\n");
        return EXIT_FAIL;
    }
    answer = parse_json_string(cursor);
    if (!answer)
        return EXIT_FAIL;
    printf("CodAI: %s\n", answer);
    free(answer);
    return SUCCESS;
}

static int print_answer(char *command)
{
    FILE *fp = popen(command, "r");
    char *response = NULL;
    int result = SUCCESS;

    if (fp == NULL) {
        printf("codai: curl failed to start.\n");
        return EXIT_FAIL;
    }
    response = read_response(fp);
    pclose(fp);
    if (!response)
        return EXIT_FAIL;
    result = print_api_answer(response);
    free(response);
    return result;
}

static int send_prompt(shell_parameters_t *shell, char *prompt)
{
    char path[] = "/tmp/codai-request-XXXXXX";
    char command[4096];
    char *api_key = my_getenv(shell->env, "API_KEY");
    char *model = "openai/gpt-oss-120b";
    char *body = NULL;
    int result = SUCCESS;

    if (!api_key)
        return EXIT_FAIL;
    body = create_request_file(model, prompt, path);
    if (!body)
        return EXIT_FAIL;
    free(body);
    snprintf(command, sizeof(command),
        "curl https://api.groq.com/openai/v1/chat/completions -s "
        "-H 'Content-Type: application/json' "
        "-H 'Authorization: Bearer %s' --data-binary @%s",
        api_key, path);
    result = print_answer(command);
    unlink(path);
    return result;
}

static int chat_main_loop(shell_parameters_t *shell)
{
    char line[1024];

    while (1) {
        printf("codai> ");
        fflush(stdout);
        if (!fgets(line, sizeof(line), stdin))
            break;
        line[strcspn(line, "\n")] = 0;
        if (strcmp(line, ":exit") == SUCCESS || strcmp(line, "exit") == 0)
            return COMMAND_FOUND;
        if (strlen(line) == 0)
            continue;
        if (send_prompt(shell, line) == EXIT_FAIL)
            return COMMAND_ERROR;
    }
    return COMMAND_FOUND;
}

static int codai_new_chat(shell_parameters_t *shell)
{
    char *username = my_getenv(shell->env, "USERNAME");

    if (username)
        printf("Bonjour %s, quelle est la mission du jour ?\n", username);
    else
        printf("Bonjour, quelle est la mission du jour ?\n");
    return chat_main_loop(shell);
}

static int ensure_api_key(shell_parameters_t *shell)
{
    if (my_getenv(shell->env, "API_KEY"))
        return SUCCESS;
    load_dotenv(shell, "API_KEY");
    if (my_getenv(shell->env, "API_KEY"))
        return SUCCESS;
    printf("codai: API_KEY not found in environment or .env.\n");
    shell->last_exit_code = EXIT_FAIL;
    return EXIT_FAIL;
}

int launch_codai(shell_parameters_t *shell)
{
    char *prompt = NULL;
    int result = SUCCESS;

    if (ensure_api_key(shell) == EXIT_FAIL)
        return COMMAND_ERROR;
    prompt = build_prompt(shell->command, 1);
    if (!prompt)
        return codai_new_chat(shell);
    result = send_prompt(shell, prompt);
    free(prompt);
    shell->last_exit_code = result;
    return result == SUCCESS ? COMMAND_FOUND : COMMAND_ERROR;
}
