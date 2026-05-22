/*
** EPITECH PROJECT, 2026
** ui_run_command.c
** File description:
** Run commands from the UI
*/
#include <errno.h>
#include <ctype.h>
#include <fcntl.h>
#include <ncurses.h>
#include <pty.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>
#include "array.h"
#include "global.h"
#include "lexer.h"
#include "parsing.h"
#include "ui/message.h"
#include "ui/pill.h"
#include "ui/ui.h"
#include "utils.h"

typedef struct output_filter_s {
    bool escaped;
    bool csi;
    bool skip_lf;
} output_filter_t;

static status_t execute_shell_command(ui_t *ui, const char *command);

static message_t *create_output_message(ui_t *ui)
{
    message_t *message = message_create(MSG_OUTPUT, "");

    if (!message)
        return NULL;
    array_push(ui->messages, message);
    return message;
}

static status_t append_to_message(message_t *message, const char *output,
    size_t len)
{
    size_t old_len = strlen(message->text);
    char *new_text = realloc(message->text, old_len + len + 1);

    if (!new_text)
        return EXIT_FAIL;
    message->text = new_text;
    memcpy(message->text + old_len, output, len);
    message->text[old_len + len] = '\0';
    return SUCCESS;
}

static bool is_ansi_final(char c)
{
    return c >= '@' && c <= '~';
}

static bool filter_control_char(output_filter_t *filter, char c)
{
    if (filter->escaped) {
        filter->escaped = false;
        filter->csi = c == '[';
        return true;
    }
    if (filter->csi) {
        if (is_ansi_final(c))
            filter->csi = false;
        return true;
    }
    if (c == '\033') {
        filter->escaped = true;
        return true;
    }
    return false;
}

static status_t push_clean_char(output_filter_t *filter, char *clean,
    size_t *clean_len, char c)
{
    if (c == '\n' && filter->skip_lf) {
        filter->skip_lf = false;
        return SUCCESS;
    }
    filter->skip_lf = false;
    if (c == '\r') {
        c = '\n';
        filter->skip_lf = true;
    }
    if ((unsigned char)c < 32 && c != '\n' && c != '\t')
        return SUCCESS;
    clean[*clean_len] = c;
    (*clean_len)++;
    return SUCCESS;
}

static status_t refresh_ui(ui_t *ui)
{
    ui_clean(ui);
    return ui_draw(ui);
}

static bool char_equals_case(char a, char b)
{
    return tolower((unsigned char)a) == tolower((unsigned char)b);
}

static bool contains_case(const char *text, size_t len, const char *needle)
{
    size_t needle_len = strlen(needle);
    bool matches = false;

    if (!text || needle_len == 0 || len < needle_len)
        return false;
    for (size_t i = 0; i <= len - needle_len; i++) {
        matches = true;
        for (size_t j = 0; j < needle_len; j++)
            matches = matches && char_equals_case(text[i + j], needle[j]);
        if (matches)
            return true;
    }
    return false;
}

static void update_sensitive_input(ui_t *ui, const char *clean, size_t len)
{
    if (contains_case(clean, len, "password") ||
        contains_case(clean, len, "passphrase") ||
        contains_case(clean, len, "pin:"))
        ui->command_sensitive_input = true;
}

static status_t flush_clean_output(ui_t *ui, message_t **message,
    const char *clean, size_t len)
{
    if (len == 0)
        return SUCCESS;
    update_sensitive_input(ui, clean, len);
    if (!*message) {
        *message = create_output_message(ui);
        if (!*message)
            return EXIT_FAIL;
    }
    if (append_to_message(*message, clean, len) == EXIT_FAIL)
        return EXIT_FAIL;
    ui_scroll_to_bottom(ui);
    return refresh_ui(ui);
}

static status_t append_filtered_output(ui_t *ui, message_t **message,
    char *buffer, ssize_t len, output_filter_t *filter)
{
    char clean[4096];
    size_t clean_len = 0;

    for (ssize_t i = 0; i < len; i++) {
        if (filter_control_char(filter, buffer[i]))
            continue;
        if (push_clean_char(filter, clean, &clean_len, buffer[i]) ==
            EXIT_FAIL)
            return EXIT_FAIL;
        if (clean_len == sizeof(clean) &&
            flush_clean_output(ui, message, clean, clean_len) == EXIT_FAIL)
            return EXIT_FAIL;
        if (clean_len == sizeof(clean))
            clean_len = 0;
    }
    return flush_clean_output(ui, message, clean, clean_len);
}

static status_t append_filtered_shell_output(shell_parameters_t *shell,
    char *buffer, ssize_t len, output_filter_t *filter)
{
    char clean[4096];
    size_t clean_len = 0;

    for (ssize_t i = 0; i < len; i++) {
        if (filter_control_char(filter, buffer[i]))
            continue;
        if (push_clean_char(filter, clean, &clean_len, buffer[i]) ==
            EXIT_FAIL)
            return EXIT_FAIL;
        if (clean_len == sizeof(clean) &&
            shell_output_append(shell, clean, clean_len) == EXIT_FAIL)
            return EXIT_FAIL;
        if (clean_len == sizeof(clean))
            clean_len = 0;
    }
    return shell_output_append(shell, clean, clean_len);
}

static status_t read_output_to_shell_buffer(shell_parameters_t *shell, int fd)
{
    output_filter_t filter = {false, false, false};
    char buffer[4096];
    ssize_t bytes_read = 0;

    if (lseek(fd, 0, SEEK_SET) == -1)
        return EXIT_FAIL;
    bytes_read = read(fd, buffer, sizeof(buffer));
    while (bytes_read > 0) {
        if (append_filtered_shell_output(shell, buffer, bytes_read,
            &filter) == EXIT_FAIL)
            return EXIT_FAIL;
        bytes_read = read(fd, buffer, sizeof(buffer));
    }
    return bytes_read == -1 ? EXIT_FAIL : SUCCESS;
}

static status_t display_shell_buffer(ui_t *ui)
{
    message_t *message = NULL;

    if (!ui->shell->output_buffer || ui->shell->output_len == 0)
        return SUCCESS;
    message = message_create(MSG_OUTPUT, ui->shell->output_buffer);
    if (!message)
        return EXIT_FAIL;
    array_push(ui->messages, message);
    ui_scroll_to_bottom(ui);
    return refresh_ui(ui);
}

static char *build_done_text(const char *previous_pwd)
{
    char *current_pwd = getcwd(NULL, 0);
    char *text = NULL;
    size_t len = 0;

    if (!previous_pwd || !current_pwd || strcmp(previous_pwd, current_pwd) == 0) {
        free(current_pwd);
        return strdup("\342\234\223");
    }
    len = strlen("\342\234\223 -> ") + strlen(current_pwd) + 1;
    text = malloc(len);
    if (!text) {
        free(current_pwd);
        return NULL;
    }
    snprintf(text, len, "\342\234\223 -> %s", current_pwd);
    free(current_pwd);
    return text;
}

static status_t display_command_done(ui_t *ui, const char *previous_pwd)
{
    message_t *message = NULL;
    char *text = NULL;

    if (!ui->running)
        return SUCCESS;
    text = build_done_text(previous_pwd);
    if (!text)
        return EXIT_FAIL;
    message = message_create(MSG_CHECK, text);
    free(text);
    if (!message)
        return EXIT_FAIL;
    array_push(ui->messages, message);
    ui_scroll_to_bottom(ui);
    return refresh_ui(ui);
}

static status_t handle_defaults(ui_t *ui, const char *command)
{
    if (strcmp(command, "clear") == 0) {
        array_destroy(ui->messages, true);
        ui->messages = array_create((array_element_destroy_t)message_destroy);
        ui->scroll_offset = 0;
        return ui->messages ? SUCCESS : EXIT_FAIL;
    }
    return EXIT_FAIL;
}

static bool is_command_separator(const char *word)
{
    return strcmp(word, "|") == 0 || strcmp(word, ";") == 0 ||
        strcmp(word, "&&") == 0 || strcmp(word, "||") == 0;
}

static bool command_has_no_argument(char **words, size_t index)
{
    return words[index + 1] == NULL || is_command_separator(words[index + 1]);
}

static bool is_fullscreen_program(const char *program)
{
    static const char *programs[] = {
        "cod", "vi", "vim", "nvim", "nano", "emacs", "less", "more", "man",
        "top", "htop", "btop", "watch", "ssh", "sftp", "ftp", "telnet",
        "tmux", "screen", NULL
    };

    for (size_t i = 0; programs[i] != NULL; i++) {
        if (strcmp(program, programs[i]) == 0)
            return true;
    }
    return false;
}

static bool is_parent_builtin_word(char **words, size_t index)
{
    const char *word = words[index];

    if (strcmp(word, "codai") == 0)
        return !command_has_no_argument(words, index);
    if (strcmp(word, "exit") == 0 || strcmp(word, "echo") == 0)
        return true;
    if (strcmp(word, "cd") == 0 || strcmp(word, "alias") == 0)
        return true;
    if (strcmp(word, "setenv") == 0 || strcmp(word, "unsetenv") == 0)
        return true;
    if (strcmp(word, "env") == 0 || strcmp(word, "history") == 0)
        return true;
    if (strcmp(word, "where") == 0 || strcmp(word, "which") == 0)
        return true;
    return strcmp(word, "repeat") == 0;
}

static size_t skip_assignment_words(char **words, size_t index)
{
    while (words[index] && strchr(words[index], '=') != NULL)
        index++;
    return index;
}

static bool command_matches(char **words,
    bool (*matcher)(char **words, size_t index))
{
    bool command_position = true;

    for (size_t i = 0; words && words[i] != NULL; i++) {
        if (command_position) {
            i = skip_assignment_words(words, i);
            if (!words[i])
                break;
            if (matcher(words, i))
                return true;
        }
        command_position = is_command_separator(words[i]);
    }
    return false;
}

static bool is_fullscreen_command_word(char **words, size_t index)
{
    return is_fullscreen_program(words[index]);
}

static bool command_needs_parent(const char *command)
{
    char *line = strdup(command);
    char **words = NULL;
    bool result = false;

    if (!line)
        return false;
    words = lex_split_words(line);
    result = command_matches(words, is_parent_builtin_word);
    word_array_destroy(&words);
    free(line);
    return result;
}

static bool should_run_in_terminal(const char *command)
{
    char *line = strdup(command);
    char **words = NULL;
    bool result = false;

    if (!line)
        return false;
    words = lex_split_words(line);
    result = command_matches(words, is_fullscreen_command_word);
    word_array_destroy(&words);
    free(line);
    return result;
}

static void restore_ui_after_terminal_command(ui_t *ui)
{
    reset_prog_mode();
    cbreak();
    noecho();
    timeout(50);
    start_color();
    init_pair(DEFAULT_PAIR, COLOR_WHITE, COLOR_BLACK);
    init_pair(BLUE_FOREGROUND_PAIR, COLOR_BLUE, COLOR_BLACK);
    init_pair(BLUE_BACKGROUND_PAIR, COLOR_WHITE, COLOR_BLUE);
    init_pair(GREEN_FOREGROUND_PAIR, COLOR_GREEN, COLOR_BLACK);
    init_pair(GREEN_BACKGROUND_PAIR, COLOR_WHITE, COLOR_GREEN);
    keypad(stdscr, TRUE);
    ui_update(ui);
}

static status_t run_terminal_command(ui_t *ui, const char *command)
{
    status_t result = SUCCESS;
    char *previous_pwd = getcwd(NULL, 0);

    def_prog_mode();
    endwin();
    result = execute_shell_command(ui, command);
    restore_ui_after_terminal_command(ui);
    if (result == SUCCESS)
        result = display_command_done(ui, previous_pwd);
    free(previous_pwd);
    return result;
}

static int create_capture_file(void)
{
    char path[] = "/tmp/codsh-ui-output-XXXXXX";
    int fd = mkstemp(path);

    if (fd == -1)
        return -1;
    unlink(path);
    return fd;
}

static status_t redirect_stdio(int output_fd, int saved_fds[3])
{
    int null_fd = open("/dev/null", O_RDONLY);

    fflush(NULL);
    saved_fds[0] = dup(STDOUT_FILENO);
    saved_fds[1] = dup(STDERR_FILENO);
    saved_fds[2] = dup(STDIN_FILENO);
    if (saved_fds[0] == -1 || saved_fds[1] == -1 ||
        saved_fds[2] == -1 || null_fd == -1)
        return EXIT_FAIL;
    if (dup2(output_fd, STDOUT_FILENO) == -1) {
        close(null_fd);
        return EXIT_FAIL;
    }
    if (dup2(output_fd, STDERR_FILENO) == -1) {
        close(null_fd);
        return EXIT_FAIL;
    }
    if (dup2(null_fd, STDIN_FILENO) == -1) {
        close(null_fd);
        return EXIT_FAIL;
    }
    close(null_fd);
    return SUCCESS;
}

static void restore_stdio(int saved_fds[3])
{
    fflush(NULL);
    if (saved_fds[0] != -1) {
        dup2(saved_fds[0], STDOUT_FILENO);
        close(saved_fds[0]);
    }
    if (saved_fds[1] != -1) {
        dup2(saved_fds[1], STDERR_FILENO);
        close(saved_fds[1]);
    }
    if (saved_fds[2] != -1) {
        dup2(saved_fds[2], STDIN_FILENO);
        close(saved_fds[2]);
    }
}

static status_t prepare_shell_command(shell_parameters_t *shell,
    const char *command)
{
    safe_free((void **)&shell->line);
    word_array_destroy(&shell->command);
    safe_free((void **)&shell->command_real_path);
    shell->command_found = -1;
    shell->line = strdup(command);
    if (!shell->line)
        return EXIT_FAIL;
    shell->command = lex_split_words(shell->line);
    return SUCCESS;
}

static status_t execute_shell_command(ui_t *ui, const char *command)
{
    int result = SUCCESS;

    if (prepare_shell_command(ui->shell, command) == EXIT_FAIL)
        return EXIT_FAIL;
    result = handle_cmd_parsing(ui->shell);
    word_array_destroy(&ui->shell->command);
    safe_free((void **)&ui->shell->line);
    safe_free((void **)&ui->shell->command_real_path);
    if (ui->shell->status != RUNNING)
        ui->running = false;
    return result == FATAL_ERROR ? EXIT_FAIL : SUCCESS;
}

static status_t run_parent_command(ui_t *ui, const char *command)
{
    int output_fd = create_capture_file();
    int saved_fds[3] = {-1, -1, -1};
    status_t result = SUCCESS;
    char *previous_pwd = getcwd(NULL, 0);

    if (output_fd == -1) {
        free(previous_pwd);
        return EXIT_FAIL;
    }
    shell_output_clear(ui->shell);
    if (redirect_stdio(output_fd, saved_fds) == EXIT_FAIL) {
        restore_stdio(saved_fds);
        close(output_fd);
        free(previous_pwd);
        return EXIT_FAIL;
    }
    result = execute_shell_command(ui, command);
    restore_stdio(saved_fds);
    if (result == SUCCESS)
        result = read_output_to_shell_buffer(ui->shell, output_fd);
    close(output_fd);
    if (result == SUCCESS)
        result = display_shell_buffer(ui);
    if (result == SUCCESS)
        result = display_command_done(ui, previous_pwd);
    shell_output_clear(ui->shell);
    free(previous_pwd);
    ui_scroll_to_bottom(ui);
    return result;
}

static void reset_command_state(ui_t *ui)
{
    ui->running_command = false;
    ui->command_pid = -1;
    ui->command_stdin = -1;
    ui->command_output = -1;
    ui->command_escaped = false;
    ui->command_csi = false;
    ui->command_skip_lf = false;
    ui->command_sensitive_input = false;
    ui->command_message = NULL;
}

static status_t set_nonblocking(int fd)
{
    int flags = fcntl(fd, F_GETFL);

    if (flags == -1)
        return EXIT_FAIL;
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
        return EXIT_FAIL;
    return SUCCESS;
}

static void close_command_fd(int *fd)
{
    if (*fd != -1) {
        close(*fd);
        *fd = -1;
    }
}

static void execute_async_child(ui_t *ui, const char *command)
{
    status_t result = SUCCESS;

    result = execute_shell_command(ui, command);
    exit(result == SUCCESS ? ui->shell->last_exit_code : EXIT_FAIL);
}

static void setup_command_winsize(ui_t *ui, struct winsize *winsize)
{
    winsize->ws_row = ui->content_height > 0 ? ui->content_height : 24;
    winsize->ws_col = ui->content_width > 0 ? ui->content_width : 80;
    winsize->ws_xpixel = 0;
    winsize->ws_ypixel = 0;
}

static status_t start_async_command(ui_t *ui, const char *command)
{
    int master_fd = -1;
    pid_t pid = 0;
    struct winsize winsize = {0};

    setup_command_winsize(ui, &winsize);
    pid = forkpty(&master_fd, NULL, NULL, &winsize);
    if (pid == -1)
        return EXIT_FAIL;
    if (pid == 0)
        execute_async_child(ui, command);
    if (set_nonblocking(master_fd) == EXIT_FAIL) {
        close(master_fd);
        return EXIT_FAIL;
    }
    ui->running_command = true;
    ui->command_pid = pid;
    ui->command_stdin = -1;
    ui->command_output = master_fd;
    ui->command_message = NULL;
    ui->command_escaped = false;
    ui->command_csi = false;
    ui->command_skip_lf = false;
    ui->command_sensitive_input = false;
    return SUCCESS;
}

static status_t read_running_command_output(ui_t *ui)
{
    output_filter_t filter = {
        ui->command_escaped,
        ui->command_csi,
        ui->command_skip_lf
    };
    char buffer[4096];
    ssize_t bytes_read = 0;

    if (ui->command_output == -1)
        return SUCCESS;
    bytes_read = read(ui->command_output, buffer, sizeof(buffer));
    while (bytes_read > 0) {
        if (append_filtered_output(ui, &ui->command_message, buffer,
            bytes_read, &filter) == EXIT_FAIL)
            return EXIT_FAIL;
        bytes_read = read(ui->command_output, buffer, sizeof(buffer));
    }
    ui->command_escaped = filter.escaped;
    ui->command_csi = filter.csi;
    ui->command_skip_lf = filter.skip_lf;
    if (bytes_read == 0)
        close_command_fd(&ui->command_output);
    if (bytes_read == -1 && errno == EIO) {
        close_command_fd(&ui->command_output);
        return SUCCESS;
    }
    if (bytes_read == -1 && errno != EAGAIN && errno != EWOULDBLOCK)
        return EXIT_FAIL;
    return SUCCESS;
}

static status_t finish_running_command(ui_t *ui, int status)
{
    if (WIFEXITED(status))
        ui->shell->last_exit_code = WEXITSTATUS(status);
    close_command_fd(&ui->command_stdin);
    close_command_fd(&ui->command_output);
    reset_command_state(ui);
    ui_scroll_to_bottom(ui);
    return display_command_done(ui, NULL);
}

status_t ui_poll_command(ui_t *ui)
{
    int status = 0;
    pid_t result = 0;

    if (!ui->running_command)
        return SUCCESS;
    if (read_running_command_output(ui) == EXIT_FAIL)
        return EXIT_FAIL;
    result = waitpid(ui->command_pid, &status, WNOHANG);
    if (result == 0)
        return SUCCESS;
    if (result == -1)
        return EXIT_FAIL;
    if (read_running_command_output(ui) == EXIT_FAIL)
        return EXIT_FAIL;
    return finish_running_command(ui, status);
}

status_t ui_close_command_input(ui_t *ui)
{
    if (!ui->running_command)
        return SUCCESS;
    if (ui->command_output != -1 &&
        write(ui->command_output, "\004", 1) == -1)
        return EXIT_FAIL;
    return SUCCESS;
}

static bool command_terminal_echo_enabled(ui_t *ui)
{
    struct termios term = {0};

    if (!ui->running_command || ui->command_output == -1)
        return true;
    if (tcgetattr(ui->command_output, &term) == -1)
        return true;
    return (term.c_lflag & ECHO) != 0;
}

static status_t set_command_echo(ui_t *ui, bool enabled)
{
    struct termios term = {0};

    if (ui->command_output == -1)
        return SUCCESS;
    if (tcgetattr(ui->command_output, &term) == -1)
        return EXIT_FAIL;
    if (enabled)
        term.c_lflag |= ECHO;
    else
        term.c_lflag &= ~ECHO;
    return tcsetattr(ui->command_output, TCSANOW, &term) == -1 ?
        EXIT_FAIL : SUCCESS;
}

bool ui_command_input_hidden(ui_t *ui)
{
    if (!ui || !ui->running_command)
        return false;
    if (ui->command_sensitive_input)
        return true;
    return !command_terminal_echo_enabled(ui);
}

status_t ui_send_command_input(ui_t *ui, const char *input)
{
    bool restore_echo = false;
    status_t result = SUCCESS;

    if (!ui->running_command || ui->command_output == -1)
        return SUCCESS;
    restore_echo = ui_command_input_hidden(ui) &&
        command_terminal_echo_enabled(ui);
    if (restore_echo && set_command_echo(ui, false) == EXIT_FAIL)
        return EXIT_FAIL;
    if (input && write(ui->command_output, input, strlen(input)) == -1)
        result = EXIT_FAIL;
    if (result == SUCCESS && write(ui->command_output, "\n", 1) == -1)
        result = EXIT_FAIL;
    if (restore_echo && set_command_echo(ui, true) == EXIT_FAIL)
        result = EXIT_FAIL;
    if (result == EXIT_FAIL)
        return EXIT_FAIL;
    ui->command_sensitive_input = false;
    return SUCCESS;
}

status_t ui_run_command(ui_t *ui, const char *command)
{
    if (handle_defaults(ui, command) == SUCCESS)
        return SUCCESS;
    if (should_run_in_terminal(command))
        return run_terminal_command(ui, command);
    if (command_needs_parent(command))
        return run_parent_command(ui, command);
    return start_async_command(ui, command);
}
