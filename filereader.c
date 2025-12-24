#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "filereader.h"

int buffer_size = 65536;

char *file_reader(const char *filename) {
    int pos,c ,comment,i;
    FILE *f;
    char *buffer;
    f = fopen(filename, "r");
    if (!f) {
        return NULL;
    }

    buffer = malloc(buffer_size);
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

        /*buffer[pos++] = (char)c;*/
        /* prevod vseho na uppercase */
        buffer[pos++] = toupper((char)c);
    }

    buffer[pos] = '\0';
    fclose(f);

    return buffer;
}

void free_buffer(char *buffer) {
    free(buffer);
}