/*
** EPITECH PROJECT, 2026
** ui.h
** File description:
** UI header
*/
#ifndef UI_H
    #define UI_H
    #include <ncurses.h>
    #include <stdbool.h>
    #include "array.h"
    #include "shell.h"
    #include "global.h"
    #define MAX_INPUT 1024
    #define CONTENT_BORDER_OFFSET 0
    #define INPUT_BORDER_OFFSET 1
    #define INPUT_OFFSET INPUT_BORDER_OFFSET + 2
    #define INPUT_CHAR '>'

typedef struct ui_s {
    shell_parameters_t *shell;

    bool running;
    bool running_command;
    char input[MAX_INPUT];
    size_t input_len;
    array_t *messages;

    size_t height;
    size_t width;

    WINDOW *content_win;
    size_t content_height;
    size_t content_width;
    size_t scroll_offset;

    WINDOW *input_win;
    size_t input_height;
    size_t input_width;
    size_t cursor_pos;
} ui_t;

ui_t *ui_create(shell_parameters_t *shell);
void ui_destroy(ui_t *ui);
status_t ui_draw(ui_t *ui);
void ui_clean(ui_t *ui);
status_t ui_update(ui_t *ui);
status_t ui_run(ui_t *ui);
status_t ui_handle_event(ui_t *ui);
status_t ui_run_command(ui_t *ui, const char *command);

#endif /* !UI_H */
