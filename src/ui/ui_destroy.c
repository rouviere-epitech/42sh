/*
** EPITECH PROJECT, 2026
** ui_destroy.c
** File description:
** Destroy the ui structure
*/
#include <stdlib.h>
#include "ui/ui.h"

void ui_destroy(ui_t *ui)
{
    if (!ui)
        return;
    array_destroy(ui->messages, true);
    free(ui);
}
