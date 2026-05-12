/*
** EPITECH PROJECT, 2026
** ui_create.c
** File description:
** Create the ui structure
*/
#include <stdlib.h>
#include "shell.h"
#include "ui/message.h"
#include "ui/ui.h"

ui_t *ui_create(shell_parameters_t *shell)
{
    ui_t *ui = malloc(sizeof(ui_t));

    if (!ui)
        return NULL;
    ui->shell = shell;
    ui->messages = array_create((array_element_destroy_t)message_destroy);
    if (!ui->messages) {
        free(ui);
        return NULL;
    }
    ui->content_win = NULL;
    ui->input_win = NULL;
    ui->scroll_offset = 0;
    ui->cursor_pos = 0;
    ui->running_command = false;
    ui->running = false;
    for (size_t i = 0; i < MAX_INPUT; i++)
        ui->input[i] = 0;
    ui->input_len = 0;
    return ui;
}
