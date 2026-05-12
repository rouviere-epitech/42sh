/*
** EPITECH PROJECT, 2026
** ui_run_command.c
** File description:
** Run a command in the UI
*/
#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "array.h"
#include "global.h"
#include "parsing.h"
#include "ui/message.h"
#include "ui/ui.h"

static message_t *create_output_message(ui_t *ui)
{
    message_t *message = message_create(MSG_OUTPUT, "");

    array_push(ui->messages, message);
    return message;
}

static void append_to_message(message_t *message, const char *output)
{
    message->text
        = realloc(message->text, strlen(message->text) + strlen(output) + 1);
    strcat(message->text, output);
}

static void read_command_output(ui_t *ui, int fd, message_t *message)
{
    char buffer[1024] = {0};
    ssize_t bytes_read = read(fd, buffer, sizeof(buffer) - 1);

    while (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        append_to_message(message, buffer);
        ui_draw(ui);
        bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    }
}

static status_t handle_defaults(ui_t *ui, const char *command)
{
    if (strcmp(command, "clear") == 0) {
        array_destroy(ui->messages, true);
        ui->messages = array_create((array_element_destroy_t)message_destroy);
        return SUCCESS;
    }
    if (strcmp(command, "exit") == 0) {
        ui->running = false;
        return SUCCESS;
    }
    return EXIT_FAIL;
}

static void execute_command(ui_t *ui,
    const char *command,
    int output_pipe[2],
    int state_pipe[2])
{
    size_t len = 0;
    char *cwd = NULL;

    close(output_pipe[0]);
    dup2(output_pipe[1], STDOUT_FILENO);
    dup2(output_pipe[1], STDERR_FILENO);
    close(state_pipe[0]);
    ui->shell->line = strdup(command);
    ui->shell->command = lex_split_words(ui->shell->line);
    handle_cmd_parsing(ui->shell);
    cwd = getcwd(NULL, 0);
    len = strlen(cwd) + 1;
    write(state_pipe[1], &len, sizeof(len));
    write(state_pipe[1], cwd, len);
    close(state_pipe[1]);
    exit(0);
}

status_t ui_run_command(ui_t *ui, const char *command)
{
    message_t *message = create_output_message(ui);
    int output_pipe[2];
    int state_pipe[2];
    pid_t pid;
    size_t len;
    char *new_cwd;

    if (handle_defaults(ui, command) == SUCCESS)
        return SUCCESS;
    if (pipe(output_pipe) == -1 || pipe(state_pipe) == -1)
        return EXIT_FAIL;
    pid = fork();
    if (pid == -1)
        return EXIT_FAIL;
    if (pid == 0)
        execute_command(ui, command, output_pipe, state_pipe);
    close(output_pipe[1]);
    close(state_pipe[1]);
    read_command_output(ui, output_pipe[0], message);
    if (read(state_pipe[0], &len, sizeof(len)) > 0) {
        new_cwd = malloc(len);
        read(state_pipe[0], new_cwd, len);
        chdir(new_cwd);
        free(new_cwd);
    }
    close(output_pipe[0]);
    close(state_pipe[0]);
    waitpid(pid, NULL, 0);
    return SUCCESS;
}
