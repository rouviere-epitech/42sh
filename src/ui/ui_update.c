/*
** EPITECH PROJECT, 2026
** ui_update.c
** File description:
** Update the UI
*/
#include <ncurses.h>
#include <sys/ioctl.h>
#include "ui/ui.h"

static void init_windows(ui_t *ui)
{
    ui->input_width = ui->width - INPUT_OFFSET - INPUT_BORDER_OFFSET;
    ui->input_height = (ui->input_len / ui->input_width) + 1;
    ui->content_width = ui->width - (CONTENT_BORDER_OFFSET * 2);
    ui->content_height = ui->height - ui->input_height -
                         (INPUT_BORDER_OFFSET * 2) -
                         (CONTENT_BORDER_OFFSET * 2);
    ui->input_win = newwin(ui->input_height + (INPUT_BORDER_OFFSET * 2),
        ui->width,
        ui->content_height + (CONTENT_BORDER_OFFSET * 2),
        0);
    ui->content_win = newwin(ui->content_height + (CONTENT_BORDER_OFFSET * 2),
        ui->width,
        0,
        0);
    ui_scroll_to_bottom(ui);
    ui_clean(ui);
    refresh();
}

static void destroy_windows(ui_t *ui)
{
    if (ui->input_win) {
        delwin(ui->input_win);
        ui->input_win = NULL;
    }
    if (ui->content_win) {
        delwin(ui->content_win);
        ui->content_win = NULL;
    }
}

status_t ui_update(ui_t *ui)
{
    struct winsize winsize = {0};

    destroy_windows(ui);
    getmaxyx(stdscr, ui->height, ui->width);
    init_windows(ui);
    if (ui->running_command && ui->command_output != -1) {
        winsize.ws_row = ui->content_height;
        winsize.ws_col = ui->content_width;
        ioctl(ui->command_output, TIOCSWINSZ, &winsize);
    }
    return SUCCESS;
}
