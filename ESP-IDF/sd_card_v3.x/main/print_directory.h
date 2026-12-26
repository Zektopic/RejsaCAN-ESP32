/*
 * Prints the names and sizes of everything in a folder and the folders in it.
 * Only standard C and POSIX. Tested on a computer by host_tests/run.sh.
 */
#pragma once

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/**
 * path is a buffer of path_size bytes that holds the folder to print. It is used for the
 * paths of the files too, and holds the folder again afterwards.
 */
static inline void print_directory(FILE *out, char *path, size_t path_size, int tabs)
{
    DIR *directory = opendir(path);
    if (directory == NULL) {
        return;
    }
    const size_t length = strlen(path);
    struct dirent *entry;
    while ((entry = readdir(directory)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        for (int i = 0; i < tabs; i++) {
            fputc('\t', out);
        }
        struct stat info;
        if (length + 1 + strlen(entry->d_name) + 1 > path_size) {
            fprintf(out, "%s\t\t(path too long)\n", entry->d_name);
            continue;
        }
        path[length] = '/';
        strcpy(path + length + 1, entry->d_name);
        if (stat(path, &info) != 0) {
            fprintf(out, "%s\t\t(cannot be read)\n", entry->d_name);
        } else if (S_ISDIR(info.st_mode)) {
            fprintf(out, "%s/\n", entry->d_name);
            print_directory(out, path, path_size, tabs + 1);
        } else {
            fprintf(out, "%s\t\t%ld\n", entry->d_name, (long)info.st_size);
        }
        path[length] = '\0';
    }
    closedir(directory);
}
