/*
** EPITECH PROJECT, 2026
** ui_handle_event.c
** File description:
** Handle UI events
*/
#include <ncurses.h>
#include <string.h>
#include <unistd.h>
#include "global.h"
#include "ui/message.h"
#include "ui/ui.h"

static bool is_printable_character(wchar_t character)
{
    return character >= 32 && character <= 126;
}

static status_t handle_line_break(ui_t *ui)
{
    message_t *message = NULL;

    if (strlen(ui->input) > 0) {
        message = message_create(MSG_INPUT, ui->input);
        if (!message)
            return EXIT_FAIL;
        message->folder = getcwd(NULL, 0);
        message_update_git(message);
        array_push(ui->messages, message);
        memset(ui->input, 0, MAX_INPUT);
        ui->input_len = 0;
        ui->cursor_pos = 0;
        if (ui_run_command(ui, message->text) != SUCCESS)
            return EXIT_FAIL;
    }
    return SUCCESS;
}

static status_t handle_input_character(ui_t *ui, wchar_t character)
{
    if (!is_printable_character(character))
        return SUCCESS;
    if (ui->input_len < MAX_INPUT - 1) {
        memmove(&ui->input[ui->cursor_pos + 1],
            &ui->input[ui->cursor_pos],
            ui->input_len - ui->cursor_pos + 1);
        ui->input[ui->cursor_pos] = character;
        ui->cursor_pos++;
        ui->input_len++;
    }
    return SUCCESS;
}

static status_t handle_cursor_movement(ui_t *ui, wchar_t key)
{
    switch (key) {
        case KEY_LEFT:
            if (ui->cursor_pos > 0)
                ui->cursor_pos--;
            break;
        case KEY_RIGHT:
            if (ui->cursor_pos < ui->input_len)
                ui->cursor_pos++;
            break;
        case KEY_UP:
            if (ui->cursor_pos > ui->input_width)
                ui->cursor_pos -= ui->input_width;
            break;
        case KEY_DOWN:
            if (ui->input_len - ui->cursor_pos > ui->input_width)
                ui->cursor_pos += ui->input_width;
            break;
        default:
            return EXIT_FAIL;
    }
    return SUCCESS;
}

static status_t handle_backspace(ui_t *ui)
{
    if (ui->input_len && ui->cursor_pos) {
        memmove(&ui->input[ui->cursor_pos - 1],
            &ui->input[ui->cursor_pos],
            ui->input_len - ui->cursor_pos + 1);
        ui->cursor_pos--;
        ui->input_len--;
    }
    return SUCCESS;
}

status_t ui_handle_event(ui_t *ui)
{
    wchar_t character = getch();

    switch (character) {
        case KEY_RESIZE:
            return ui_update(ui);
        case KEY_UP:
        case KEY_DOWN:
        case KEY_LEFT:
        case KEY_RIGHT:
            return handle_cursor_movement(ui, character);
        case KEY_BACKSPACE:
        case 127:
            return handle_backspace(ui);
        case '\n':
            return handle_line_break(ui);
        default:
            return handle_input_character(ui, character);
    }
}
