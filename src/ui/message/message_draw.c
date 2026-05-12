/*
** EPITECH PROJECT, 2026
** message_draw.c
** File description:
** Draw a message structure
*/
#include <ncurses.h>
#include <stdlib.h>
#include "global.h"
#include "ui/message.h"

void message_draw_char(ui_t *ui, char c, coords_t *coords)
{
    if (c == '\n') {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
        return;
    }
    mvwaddch(ui->content_win, coords->y, coords->x, c);
    coords->x++;
    if (coords->x >= ui->content_width + CONTENT_BORDER_OFFSET) {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
    }
}

void message_draw(ui_t *ui, message_t *message, coords_t *coords)
{
    size_t i = 0;

    if (!message)
        return;
    if (coords->y < CONTENT_BORDER_OFFSET)
        return;
    if (coords->y >= ui->content_height + CONTENT_BORDER_OFFSET)
        return;
    if (message->type == MSG_INPUT)
        wattron(ui->content_win, A_BOLD);
    for (; message->text[i] != '\0'; i++)
        message_draw_char(ui, message->text[i], coords);
    if (message->type == MSG_INPUT)
        wattroff(ui->content_win, A_BOLD);
    if (i > 0 && message->text[i - 1] != '\n')
        coords->y++;
}
