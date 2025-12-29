#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "filereader.h"
#include "lisp.h"

int buffer_size = 65536;

int file_reader(const char *filename, char **out_buffer) {
    FILE *f;
    char *buffer;
    int pos = 0;
    int c;
    int comment = 0;

    *out_buffer = NULL;

    /* chyba 1*/
    f = fopen(filename, "r");
    if (!f) {
        return ERR_INVALID_INPUT_FILE;
    }

    buffer = malloc(buffer_size);
    /* chyba 4*/
    if (!buffer) {
        fclose(f);
        return ERR_OUT_OF_MEMORY;
    }

    while ((c = fgetc(f)) != EOF) {
        /* chyba 3*/
        if (ferror(f)) {
            free(buffer);
            fclose(f);
            return ERR_FILE_ACCESS_FAILURE;
        }

        if (comment) {
            if (c == '\n') {
                buffer[pos++] = ' ';
                /*buffer[pos++] = '\n';*/
                comment = 0;
            }
            continue;
        }

        if (c == ';') {
            comment = 1;
            continue;
        }

        if (c == '\n' || c == '\t' || c == '\r') {
            buffer[pos++] = ' ';
            /*buffer[pos++] = '\n';*/
            continue;
        }

        buffer[pos++] = toupper((unsigned char)c);

        /* chyba 4*/
        if (pos >= buffer_size - 1) {
            free(buffer);
            fclose(f);
            return ERR_FILE_ACCESS_FAILURE;
        }
    }

    /* chyba 3*/
    if (ferror(f)) {
        free(buffer);
        fclose(f);
        return ERR_FILE_ACCESS_FAILURE;
    }

    buffer[pos] = '\0';

    /* chyba 3*/
    if (fclose(f) != 0) {
        free(buffer);
        return ERR_FILE_ACCESS_FAILURE;
    }

    *out_buffer = buffer;
    return ERR_NO_ERROR;
}


void free_buffer(char *buffer) {
    free(buffer);
}