/*
** EPITECH PROJECT, 2026
** ui_destroy.c
** File description:
** Destroy the ui structure
*/
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "ui/ui.h"

static void close_fd(int fd)
{
    if (fd != -1)
        close(fd);
}

void ui_destroy(ui_t *ui)
{
    if (!ui)
        return;
    if (ui->running_command) {
        close_fd(ui->command_stdin);
        close_fd(ui->command_output);
        waitpid(ui->command_pid, NULL, WNOHANG);
    }
    array_destroy(ui->messages, true);
    free(ui);
}
