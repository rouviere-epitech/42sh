/*
** EPITECH PROJECT, 2026
** ui_draw_pill.c
** File description:
** Draw a pill
*/
#include <ncurses.h>
#include <stdbool.h>
#include <string.h>
#include "ui/pill.h"

static bool can_draw(WINDOW *win, coords_t *coords)
{
    int max_y = 0;
    int max_x = 0;

    getmaxyx(win, max_y, max_x);
    return coords->y >= 0 && coords->y < max_y &&
        coords->x >= 0 && coords->x < max_x;
}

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
    if (can_draw(win, coords))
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
    if (can_draw(win, coords))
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
        if (can_draw(win, coords))
            mvwaddnwstr(win, coords->y, coords->x, &icon, 1);
        coords->x++;
        if (can_draw(win, coords))
            mvwaddch(win, coords->y, coords->x, ' ');
        coords->x++;
    }
    for (size_t i = 0; text[i] != '\0'; i++) {
        if (can_draw(win, coords))
            mvwaddch(win, coords->y, coords->x, text[i]);
        coords->x++;
    }
    pill_end(win, coords, type);
}
