/*
** EPITECH PROJECT, 2025
** global.h
** File description:
** Header file for mysh.
*/

#ifndef GLOBAL_H_
    #define GLOBAL_H_
    #define SUCCESS 0
    #define EXIT_FAIL 1
    #define FATAL_ERROR 84
    #define RUNNING 1
    #define COMMAND_FOUND 3
    #define COMMAND_ERROR -3
    #define NOT_FOUND 404

    #define RED "\033[1;31m"
    #define GREEN "\033[1;32m"
    #define RESET "\033[0m"

    #include <stddef.h>

typedef struct coods_s {
    size_t x;
    size_t y;
} coords_t;

typedef int status_t;

int my_42sh(int ac, char **av, char **env);

#endif /* GLOBAL_H_ */
