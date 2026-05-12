/*
** EPITECH PROJECT, 2026
** message_update_git.c
** File description:
** Update the git branch of a message structure
*/
#include <dirent.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ui/message.h"

static char *get_lastcharn(char *str, char c, ssize_t n)
{
    for (ssize_t i = n - 1; i >= 0; i--) {
        if (str[i] == c)
            return &str[i];
    }
    return NULL;
}

static int is_git_repo(void)
{
    DIR *dir = opendir(".git");

    if (dir) {
        closedir(dir);
        return 1;
    }
    return 0;
}

static ssize_t load_file_in_buffer(char *filepath, char *buffer, int size)
{
    int fd = open(filepath, O_RDONLY);
    ssize_t bytes_read;

    if (fd == -1)
        return -1;
    bytes_read = read(fd, buffer, size - 1);
    close(fd);
    if (bytes_read <= 0)
        return -1;
    buffer[bytes_read] = '\0';
    return bytes_read;
}

static void message_set_git_branch(message_t *message)
{
    const char *prefix = "ref: refs/heads/";
    char buffer[256];
    ssize_t bytes_read = load_file_in_buffer(".git/HEAD", buffer, 256);
    char *branch = malloc(bytes_read - strlen(prefix) + 1);

    if (bytes_read == -1 || !branch ||
        strncmp(buffer, prefix, strlen(prefix))) {
        free(branch);
        return;
    }
    get_lastcharn(buffer, '\n', bytes_read)[0] = '\0';
    message->git_branch = strdup(buffer + strlen(prefix));
    free(branch);
}

void message_update_git(message_t *message)
{
    if (!is_git_repo())
        return;
    message_set_git_branch(message);
}
