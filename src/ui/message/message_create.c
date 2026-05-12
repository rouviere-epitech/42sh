/*
** EPITECH PROJECT, 2026
** message_create.c
** File description:
** Create a message structure
*/
#include <stdlib.h>
#include <string.h>
#include "ui/message.h"

message_t *message_create(message_type_t type, const char *text)
{
    message_t *message = malloc(sizeof(message_t));

    if (!message)
        return NULL;
    message->type = type;
    message->text = strdup(text);
    message->folder = NULL;
    message->git_branch = NULL;
    if (!message->text) {
        free(message);
        return NULL;
    }
    return message;
}
