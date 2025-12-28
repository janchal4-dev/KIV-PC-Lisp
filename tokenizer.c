#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tokenizer.h"

#include "lisp.h"

/* kontrola paru zavorek */
static int brackets_validation(const char *input) {
    int level, i;
    char c;

    level = 0;

    for (i = 0; input[i]; i++) {
        c = input[i];

        /* komentar ==> zakomentovani celeho zbytku radku */
        if (c == ';') {
            while (input[i] && input[i] != '\n')
                i++;
            continue;
        }

        if (c == '(')
            level++;

        if (c == ')') {
            level--;
        }
    }

    return level == 0;
}


char **tokenize(const char *input, int *count, int *error) {
    char **tokens;
    char buffer[256];
    int buf_i;
    int tok_i;
    int i,j;
    char c;

    buf_i = 0;
    tok_i = 0;
    i = 0;

    /* printf("kontrola\n"); */
    /* kontrola spravneho uzavreni do zavorek*/
    if (!brackets_validation(input)) {
        fprintf(stderr, "Error: invalid brackets format");
        *error = ERR_SYNTAX_ERROR;
        return NULL;
    }

    tokens = malloc(256 * sizeof(char*));

    /* kontrola pameti */
    if (!tokens) {
        *error = ERR_OUT_OF_MEMORY;
        return NULL;
    }

    while (input[i] != '\0') {
        c = input[i];

        /* komentar ==> zakomentovani celeho zbytku radku */
        if (c == ';') {
            while (input[i] != '\0' && input[i] != '\n') /* hlidani konce nebo vynuceneho ukonceni radku*/
                i++;
            continue;
        }

        /* preskoceni bilych mist */
        if (isspace(c)) {
            i++;
            continue;
        }

        /* zavorky !!! pridan i apostrof pro funkci quote a promenne */
        if (c == '(' || c == ')' || c == '\'') {
            /* tokens[tok_i] = malloc(2*sizeof(char)); */
            tokens[tok_i] = malloc(2);
            /*printf("kontrola |%c| \n", c); */
            /* kontrola pameti */
            if (!tokens[tok_i]) {
                *error = ERR_OUT_OF_MEMORY;
                return NULL;
            }
            tokens[tok_i][0] = c;
            tokens[tok_i][1] = '\0';
            tok_i++;
            i++;
            continue;
        }

        /* symbol nebo cislo */
        buf_i = 0;
        while (input[i] != '\0' && !isspace((unsigned char)input[i]) && input[i] != '(' &&
               input[i] != ')' && input[i] != ';')
        {
            /* kontrola velikosti */
            if (buf_i >= 255) {
                *error = ERR_OUT_OF_MEMORY;
                return NULL;
            }
            buffer[buf_i++] = input[i];
            i++;
        }

        buffer[buf_i] = '\0';

        /* vse na lowercase krome T a NIL */
        if (strcmp(buffer, "T") != 0 && strcmp(buffer, "NIL") != 0) {
            for (j = 0; buffer[j]; j++) {
                buffer[j] = tolower((unsigned char)buffer[j]);
            }
        }

        tokens[tok_i] = malloc(strlen(buffer) + 1);
        strcpy(tokens[tok_i], buffer);
        tok_i++;

    }

    *count = tok_i;
    return tokens;
}


void free_tokens(char **tokens, int count) {
    int i;
    for (i = 0; i < count; i++)
        free(tokens[i]);

    free(tokens);
}
