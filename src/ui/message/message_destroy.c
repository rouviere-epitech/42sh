/*
** EPITECH PROJECT, 2026
** message_destroy.c
** File description:
** Destroy a message structure
*/
#include <stdlib.h>
#include "ui/message.h"

void message_destroy(message_t *message)
{
    if (!message)
        return;
    free(message->text);
    free(message);
}
