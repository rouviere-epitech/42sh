/*
** EPITECH PROJECT, 2026
** ui_clean.c
** File description:
** Clean the UI (clear windows)
*/
#include <ncurses.h>
#include "ui/ui.h"

void ui_clean(ui_t *ui)
{
    werase(ui->input_win);
    werase(ui->content_win);
    box(ui->input_win, 0, 0);
}
