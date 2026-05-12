/*
** EPITECH PROJECT, 2026
** ui_draw_pill.c
** File description:
** Draw a pill
*/
#include <ncurses.h>
#include <string.h>
#include "ui/pill.h"

static wchar_t get_icon(int type)
{
    switch (type) {
        case PILL_GIT:
            return ICON_GIT;
        case PILL_FOLDER:
            return ICON_FOLDER;
        default:
            return 0;
    }
}

static attr_t get_foreground_color(int type)
{
    switch (type) {
        case PILL_FOLDER:
            return COLOR_PAIR(BLUE_FOREGROUND_PAIR);
        case PILL_GIT:
            return COLOR_PAIR(GREEN_FOREGROUND_PAIR);
        default:
            return COLOR_PAIR(DEFAULT_PAIR);
    }
}

static attr_t get_background_color(int type)
{
    switch (type) {
        case PILL_FOLDER:
            return COLOR_PAIR(BLUE_BACKGROUND_PAIR);
        case PILL_GIT:
            return COLOR_PAIR(GREEN_BACKGROUND_PAIR);
        default:
            return COLOR_PAIR(DEFAULT_PAIR);
    }
}

static void pill_start(WINDOW *win, coords_t *coords, int type)
{
    wchar_t left = PILL_LEFT_CHAR;

    wattron(win, get_foreground_color(type));
    mvwaddnwstr(win, coords->y, coords->x, &left, 1);
    wattroff(win, get_foreground_color(type));
    wattron(win, get_background_color(type));
    coords->x++;
}

static void pill_end(WINDOW *win, coords_t *coords, int type)
{
    wchar_t right = PILL_RIGHT_CHAR;

    wattroff(win, get_background_color(type));
    wattron(win, get_foreground_color(type));
    mvwaddnwstr(win, coords->y, coords->x, &right, 1);
    wattroff(win, get_foreground_color(type));
    coords->x++;
}

void ui_draw_pill(WINDOW *win, coords_t *coords, int type, const char *text)
{
    wchar_t icon = get_icon(type);

    if (!text || strlen(text) == 0)
        return;
    pill_start(win, coords, type);
    if (icon) {
        mvwaddnwstr(win, coords->y, coords->x, &icon, 1);
        mvwaddch(win, coords->y, coords->x + 1, ' ');
        coords->x += 2;
    }
    for (size_t i = 0; text[i] != '\0'; i++) {
        mvwaddch(win, coords->y, coords->x, text[i]);
        coords->x++;
    }
    pill_end(win, coords, type);
}
