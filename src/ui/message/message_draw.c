/*
** EPITECH PROJECT, 2026
** message_draw.c
** File description:
** Draw a message structure
*/
#include <ncurses.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "global.h"
#include "ui/message.h"
#include "ui/pill.h"

static bool can_draw(ui_t *ui, coords_t *coords)
{
    return coords->y >= CONTENT_BORDER_OFFSET &&
        coords->y < (int)ui->content_height + CONTENT_BORDER_OFFSET &&
        coords->x >= CONTENT_BORDER_OFFSET &&
        coords->x < (int)ui->content_width + CONTENT_BORDER_OFFSET;
}

static bool is_combining_wchar(wchar_t c)
{
    return (c >= 0x0300 && c <= 0x036F) ||
        (c >= 0x1AB0 && c <= 0x1AFF) ||
        (c >= 0x1DC0 && c <= 0x1DFF) ||
        (c >= 0x20D0 && c <= 0x20FF) ||
        (c >= 0xFE20 && c <= 0xFE2F);
}

static bool is_wide_wchar(wchar_t c)
{
    return (c >= 0x1100 && c <= 0x115F) ||
        (c >= 0x2329 && c <= 0x232A) ||
        (c >= 0x2E80 && c <= 0xA4CF) ||
        (c >= 0xAC00 && c <= 0xD7A3) ||
        (c >= 0xF900 && c <= 0xFAFF) ||
        (c >= 0xFE10 && c <= 0xFE6F) ||
        (c >= 0xFF00 && c <= 0xFF60) ||
        (c >= 0xFFE0 && c <= 0xFFE6) ||
        (c >= 0x1F000 && c <= 0x1FAFF);
}

static int wide_char_width(wchar_t c)
{
    if (is_combining_wchar(c))
        return 0;
    if (is_wide_wchar(c))
        return 2;
    return 1;
}

static void wrap_if_needed(ui_t *ui, coords_t *coords, int width)
{
    if (coords->x + width <= (int)ui->content_width + CONTENT_BORDER_OFFSET)
        return;
    coords->y++;
    coords->x = CONTENT_BORDER_OFFSET;
}

static void message_draw_wchar(ui_t *ui, wchar_t c, coords_t *coords)
{
    if (c == '\n') {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
        return;
    }
    if (c == '\t') {
        for (int i = 0; i < 4; i++)
            message_draw_wchar(ui, L' ', coords);
        return;
    }
    wrap_if_needed(ui, coords, wide_char_width(c));
    if (can_draw(ui, coords))
        mvwaddnwstr(ui->content_win, coords->y, coords->x, &c, 1);
    coords->x += wide_char_width(c);
    if (coords->x >= (int)ui->content_width + CONTENT_BORDER_OFFSET) {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
    }
}

static size_t next_wchar(const char *text, wchar_t *c)
{
    mbstate_t state = {0};
    size_t len = mbrtowc(c, text, MB_CUR_MAX, &state);

    if (len == (size_t)-2)
        return 0;
    if (len == (size_t)-1) {
        *c = (unsigned char)text[0];
        return 1;
    }
    if (len == 0)
        return 1;
    return len;
}

void message_draw_char(ui_t *ui, char c, coords_t *coords)
{
    message_draw_wchar(ui, (unsigned char)c, coords);
}

void message_draw(ui_t *ui, message_t *message, coords_t *coords)
{
    size_t i = 0;
    size_t step = 0;
    wchar_t c = 0;

    if (!message)
        return;
    if (message->type == MSG_INPUT)
        wattron(ui->content_win, A_BOLD);
    if (message->type == MSG_CHECK)
        wattron(ui->content_win, COLOR_PAIR(GREEN_FOREGROUND_PAIR) | A_BOLD);
    while (message->text[i] != '\0') {
        step = next_wchar(&message->text[i], &c);
        if (step == 0)
            break;
        message_draw_wchar(ui, c, coords);
        i += step;
    }
    if (message->type == MSG_CHECK)
        wattroff(ui->content_win, COLOR_PAIR(GREEN_FOREGROUND_PAIR) | A_BOLD);
    if (message->type == MSG_INPUT)
        wattroff(ui->content_win, A_BOLD);
    if (i > 0 && message->text[i - 1] != '\n')
        coords->y++;
}
