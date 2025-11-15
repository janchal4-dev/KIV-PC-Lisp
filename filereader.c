#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "filereader.h"



char *file_reader(const char *filename) {
    FILE *f = fopen(filename, "r");
    if (!f) return NULL;

    char *buffer = malloc(65536);
    if (!buffer) return NULL;

    int pos = 0;
    int c;
    int comment = 0;

    while ((c = fgetc(f)) != EOF) {
        printf("\n%c", c);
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

        buffer[pos++] = (char)c;
    }

    buffer[pos] = '\0';
    fclose(f);
    return buffer;
}
