/*
** EPITECH PROJECT, 2026
** ui/message.h
** File description:
** Message header
*/
#ifndef MESSAGE_H
    #define MESSAGE_H
    #include <stddef.h>
    #include <ui/ui.h>
    #include "global.h"

typedef enum message_type_e {
    MSG_INPUT,
    MSG_OUTPUT,
    MSG_CHECK
} message_type_t;

typedef struct message_s {
    message_type_t type;
    char *text;
    char *folder;
    char *git_branch;
} message_t;

message_t *message_create(message_type_t type, const char *text);
void message_draw(ui_t *ui, message_t *message, coords_t *coords);
void message_destroy(message_t *message);
void message_update_git(message_t *message);

#endif /* !MESSAGE_H */
