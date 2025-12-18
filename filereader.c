#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "filereader.h"



char *file_reader(const char *filename) {
    int pos,c ,comment;
    FILE *f;
    char *buffer;
    f = fopen(filename, "r");
    if (!f) {
        return NULL;
    }

    buffer = malloc(65536);
    if (!buffer) {
        return NULL;
    }

    pos = 0;
    comment = 0;

    while ((c = fgetc(f)) != EOF) {
        if (comment) {
            if (c == '\n') {
                buffer[pos++] = '\n';
                comment = 0;
            }
            continue;
        }

        if (c == ';') {
            comment = 1;
            continue;
        }

        /* zachovani mezer */
        if (c == '\n' || c == '\t' || c == '\r') {
            buffer[pos++] = ' ';
            continue;
        }

        buffer[pos++] = (char)c;
    }

    buffer[pos] = '\0';
    fclose(f);
    return buffer;
}
