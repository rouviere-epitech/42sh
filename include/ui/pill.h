/*
** EPITECH PROJECT, 2026
** ui/pills.h
** File description:
** Pill definitions
*/
#ifndef PILL_H
    #define PILL_H
    #include <ncurses.h>
    #include "global.h"

    #define DEFAULT_PAIR 1
    #define BLUE_FOREGROUND_PAIR 2
    #define BLUE_BACKGROUND_PAIR 3
    #define GREEN_FOREGROUND_PAIR 4
    #define GREEN_BACKGROUND_PAIR 5
    #define PILL_LEFT_CHAR L''
    #define PILL_RIGHT_CHAR L''

    #define ICON_GIT L''
    #define ICON_FOLDER L''

    #define PILL_GIT 0
    #define PILL_FOLDER 1

void ui_draw_pill(WINDOW *win, coords_t *coords, int type, const char *text);

#endif /* !PILL_H */
