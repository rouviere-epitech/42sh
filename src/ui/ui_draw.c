/*
** EPITECH PROJECT, 2026
** ui_draw.c
** File description:
** Draw the UI
*/
#include <string.h>
#include "ui/message.h"
#include "ui/pill.h"
#include "ui/ui.h"

static void draw_content(ui_t *ui)
{
    message_t *message = NULL;
    coords_t coords = {CONTENT_BORDER_OFFSET, CONTENT_BORDER_OFFSET};

    for (size_t i = 0; i < ui->messages->count; i++) {
        message = ui->messages->data[i];
        if (message->type == MSG_INPUT) {
            ui_draw_pill(ui->content_win,
                &coords,
                PILL_FOLDER,
                message->folder);
            coords.x++;
            ui_draw_pill(ui->content_win,
                &coords,
                PILL_GIT,
                message->git_branch);
            coords.x++;
        }
        message_draw(ui, message, &coords);
        coords.x = CONTENT_BORDER_OFFSET;
        if (message->type == MSG_OUTPUT)
            coords.y++;
    }
}

void draw_input(ui_t *ui)
{
    size_t row = 0;
    size_t col = 0;

    for (size_t i = 0; i < ui->input_len; i++) {
        mvwaddch(ui->input_win,
            row + INPUT_BORDER_OFFSET,
            col + INPUT_OFFSET,
            ui->input[i]);
        col++;
        if (col >= ui->input_width) {
            col = 0;
            row++;
        }
    }
    mvwaddch(ui->input_win,
        INPUT_BORDER_OFFSET,
        INPUT_BORDER_OFFSET,
        INPUT_CHAR);
}

static void refresh_windows(ui_t *ui)
{
    wrefresh(ui->content_win);
    wrefresh(ui->input_win);
}

static void show_cursor(ui_t *ui)
{
    size_t row = (ui->cursor_pos / ui->input_width) + INPUT_BORDER_OFFSET;
    size_t col = (ui->cursor_pos % ui->input_width) + INPUT_OFFSET;
    size_t y = row + ui->content_height + (CONTENT_BORDER_OFFSET * 2);
    size_t x = col;

    move(y, x);
}

status_t ui_draw(ui_t *ui)
{
    draw_content(ui);
    draw_input(ui);
    show_cursor(ui);
    refresh_windows(ui);
    return SUCCESS;
}
