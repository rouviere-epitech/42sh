/*
** EPITECH PROJECT, 2025
** main.c
** File description:
** This file contains all my main functions.
*/
#include <stdio.h>
#include <unistd.h>
#include "env.h"
#include "global.h"
#include "shell.h"
#include "ui/ui.h"

int main_loop(shell_parameters_t *shell)
{
    ui_t *ui = ui_create(shell);

    if (!ui)
        return EXIT_FAIL;
    if (ui_run(ui) != SUCCESS) {
        ui_destroy(ui);
        return EXIT_FAIL;
    }
    ui_destroy(ui);
    shell_clean(shell);
    return SUCCESS;
}

int my_42sh(int ac, char **av, char **env)
{
    shell_parameters_t shell = {0};

    if (ac > 2)
        return FATAL_ERROR;
    if (ac == 2 && freopen(av[1], "r", stdin) == NULL)
        return EXIT_FAIL;
    shell_init(&shell, env);
    my_unsetenv(&shell, "OLDPWD");
    main_loop(&shell);
    if (isatty(STDIN_FILENO))
        return SUCCESS;
    return shell.last_exit_code;
}
