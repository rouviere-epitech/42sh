/*
** EPITECH PROJECT, 2026
** dotenv.h
** File description:
** Environment variables related functions header file
*/
#ifndef DOTENV_H
    #define DOTENV_H
    #include "shell.h"

int load_dotenv(shell_parameters_t *shell, char *to_search);

#endif /* !DOTENV_H */
