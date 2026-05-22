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
    #include <sys/types.h>
    #include "array.h"
    #include "shell.h"
    #include "global.h"
    #define UI_MAX_INPUT 1024
    #define CONTENT_BORDER_OFFSET 0
    #define INPUT_BORDER_OFFSET 1
    #define INPUT_OFFSET INPUT_BORDER_OFFSET + 2
    #define INPUT_CHAR '>'

typedef struct message_s message_t;

typedef struct ui_s {
    shell_parameters_t *shell;

    bool running;
    bool running_command;
    pid_t command_pid;
    int command_stdin;
    int command_output;
    bool command_escaped;
    bool command_csi;
    bool command_skip_lf;
    bool command_sensitive_input;
    message_t *command_message;
    char input[UI_MAX_INPUT];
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
status_t ui_poll_command(ui_t *ui);
status_t ui_send_command_input(ui_t *ui, const char *input);
status_t ui_close_command_input(ui_t *ui);
bool ui_command_input_hidden(ui_t *ui);
size_t ui_content_line_count(ui_t *ui);
void ui_scroll_to_bottom(ui_t *ui);

#endif /* !UI_H */
