/*
** EPITECH PROJECT, 2026
** ui_run.c
** File description:
** Run the UI loop
*/
#include <locale.h>
#include <ncurses.h>
#include <string.h>
#include "global.h"
#include "ui/pill.h"
#include "ui/ui.h"

static void init_colors(void)
{
    start_color();
    init_pair(DEFAULT_PAIR, COLOR_WHITE, COLOR_BLACK);
    init_pair(BLUE_FOREGROUND_PAIR, COLOR_BLUE, COLOR_BLACK);
    init_pair(BLUE_BACKGROUND_PAIR, COLOR_WHITE, COLOR_BLUE);
    init_pair(GREEN_FOREGROUND_PAIR, COLOR_GREEN, COLOR_BLACK);
    init_pair(GREEN_BACKGROUND_PAIR, COLOR_WHITE, COLOR_GREEN);
}

static void display_welcome_message(ui_t *ui)
{
    char *msg = "COD";
    size_t offset_height = ui->height / 2 - 1;
    size_t offset_width = (ui->width - strlen(msg)) / 2;

    move(0, 0);
    for (size_t i = 0; i < offset_height; i++)
        printw("\n");
    for (size_t i = 0; i < offset_width; i++)
        printw(" ");
    printw("%s", msg);
}

static void init_ncurses(void)
{
    setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    start_color();
    init_colors();
    keypad(stdscr, TRUE);
    timeout(50);
}

status_t ui_run(ui_t *ui)
{
    init_ncurses();
    if (ui_update(ui) != SUCCESS)
        return EXIT_FAIL;
    ui->running = true;
    while (ui->running) {
        if (ui_poll_command(ui) != SUCCESS)
            return EXIT_FAIL;
        ui_clean(ui);
        if (ui->messages->count == 0)
            display_welcome_message(ui);
        if (ui_draw(ui) != SUCCESS)
            return EXIT_FAIL;
        if (ui_handle_event(ui) != SUCCESS)
            return EXIT_FAIL;
    }
    endwin();
    return SUCCESS;
}
