#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "filereader.h"
#include "lisp.h"

/*
 * Pocáteční velikost bufferu pro cteni souboru.
 * -Buffer se v pripade potreby dynamicky zvetsuje.
 */
int buffer_size = 65536;

/* zvetsovani bufferu na dvojnasobek */
int grow_buffer(char **buffer, int *current_size) {
    int new_size;
    char *new_buffer;

    if (!buffer || !*buffer || !current_size) {
        return ERR_FILE_ACCESS_FAILURE;
    }

    new_size = (*current_size) * 2;
    new_buffer = realloc(*buffer, new_size);

    if (!new_buffer) {
        return ERR_OUT_OF_MEMORY;
    }

    /* prekopirovani*/
    *buffer = new_buffer;
    *current_size = new_size;

    return ERR_NO_ERROR;
}

/*
 * Nacte vstupni soubor do jednoho pametoveho bufferu.
 *
 * - Odstranuje komentare zacinajici znakem ';'
 * - Normalizuje bile znaky na jednu mezeru
 * - Prevede vsechny znaky na uppercase
 *
 * - Buffer se alokuje dynamicky a podle potreby
 * se zvetsuje pomoci realokace.
 *
 * - Pri chybe funkce vraci chybovy kod a neuvolneny buffer neni predan.
 */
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

        /* zvetseni bufferu */
        if (pos >= buffer_size - 1) {
            int err = grow_buffer(&buffer, &buffer_size);
            if (err != ERR_NO_ERROR) {
                free(buffer);
                fclose(f);
                return err;
            }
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

/* Uvolni buffer alokovany funkci file_reader */
void free_buffer(char *buffer) {
    free(buffer);
}