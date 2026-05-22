/*
** EPITECH PROJECT, 2026
** ui_draw.c
** File description:
** Draw the UI
*/
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include "ui/message.h"
#include "ui/pill.h"
#include "ui/ui.h"

static int pill_width(const char *text)
{
    if (!text || strlen(text) == 0)
        return 0;
    return strlen(text) + 4;
}

static int input_prefix_width(message_t *message)
{
    return pill_width(message->folder) + 1 +
        pill_width(message->git_branch) + 1;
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

static void advance_text_char(ui_t *ui, wchar_t c, coords_t *coords)
{
    if (c == '\n') {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
        return;
    }
    if (c == '\t') {
        for (int i = 0; i < 4; i++)
            advance_text_char(ui, L' ', coords);
        return;
    }
    if (coords->x + wide_char_width(c) >
        (int)ui->content_width + CONTENT_BORDER_OFFSET) {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
    }
    coords->x += wide_char_width(c);
    if (coords->x >= (int)ui->content_width + CONTENT_BORDER_OFFSET) {
        coords->y++;
        coords->x = CONTENT_BORDER_OFFSET;
    }
}

static int text_height(ui_t *ui, const char *text, int start_x)
{
    coords_t coords = {start_x, 0};
    size_t i = 0;
    size_t step = 0;
    wchar_t c = 0;

    while (text && text[i] != '\0') {
        step = next_wchar(&text[i], &c);
        if (step == 0)
            break;
        advance_text_char(ui, c, &coords);
        i += step;
    }
    if (i > 0 && text[i - 1] != '\n')
        coords.y++;
    return coords.y;
}

static bool next_message_is_check(ui_t *ui, size_t index)
{
    message_t *next = NULL;

    if (index + 1 >= ui->messages->count)
        return false;
    next = ui->messages->data[index + 1];
    return next && next->type == MSG_CHECK;
}

static bool message_needs_bottom_space(ui_t *ui, message_t *message,
    size_t index)
{
    if (message->type == MSG_CHECK)
        return true;
    if (message->type == MSG_OUTPUT && !next_message_is_check(ui, index))
        return true;
    return false;
}

size_t ui_content_line_count(ui_t *ui)
{
    message_t *message = NULL;
    int x = CONTENT_BORDER_OFFSET;
    int lines = 0;

    for (size_t i = 0; i < ui->messages->count; i++) {
        message = ui->messages->data[i];
        x = CONTENT_BORDER_OFFSET;
        if (message->type == MSG_INPUT)
            x += input_prefix_width(message);
        lines += text_height(ui, message->text, x);
        if (message_needs_bottom_space(ui, message, i))
            lines++;
    }
    return lines < 0 ? 0 : (size_t)lines;
}

void ui_scroll_to_bottom(ui_t *ui)
{
    size_t lines = ui_content_line_count(ui);

    if (lines > ui->content_height)
        ui->scroll_offset = lines - ui->content_height;
    else
        ui->scroll_offset = 0;
}

static void draw_content(ui_t *ui)
{
    message_t *message = NULL;
    coords_t coords = {
        CONTENT_BORDER_OFFSET,
        CONTENT_BORDER_OFFSET - (int)ui->scroll_offset
    };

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
        if (message_needs_bottom_space(ui, message, i))
            coords.y++;
    }
}

void draw_input(ui_t *ui)
{
    size_t row = 0;
    size_t col = 0;

    if (!ui_command_input_hidden(ui)) {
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
    size_t cursor_pos = ui_command_input_hidden(ui) ? 0 : ui->cursor_pos;
    size_t row = (cursor_pos / ui->input_width) + INPUT_BORDER_OFFSET;
    size_t col = (cursor_pos % ui->input_width) + INPUT_OFFSET;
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
