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

/* zvetsovani bufferu na dvojnasobek*/
static int grow_buffer(char **buffer, int *capacity) {
    int new_capacity;
    char *tmp;

    new_capacity = (*capacity) * 2;
    tmp = (char *)realloc(*buffer, new_capacity);

    if (!tmp)
        return ERR_OUT_OF_MEMORY;

    *buffer = tmp;
    *capacity = new_capacity;
    return ERR_NO_ERROR;
}

/* zvetsovani tokenu pri preteceni na dvojnasobek */
static int grow_tokens(char ***tokens, int *capacity) {
    int new_capacity;
    char **tmp;

    new_capacity = (*capacity) * 2;
    tmp = (char **)realloc(*tokens, new_capacity * sizeof(char *));

    if (!tmp)
        return ERR_OUT_OF_MEMORY;

    *tokens = tmp;
    *capacity = new_capacity;
    return ERR_NO_ERROR;
}


/*
 * Funkce tokenize:
 *
 * - Vraci bud
 *   - platne pole tokenu (char **),
 *   - nebo NULL v pripade chyby
 *
 * - Parametr *error slouzi k predani chyboveho kodu pro main v pripade vraceni NULL
 */
char **tokenize(const char *input, int *count, int *error) {
    char **tokens;
    char *buffer;
    int buf_i, tok_i;
    int i,j;
    char c;

    int tokens_capacity;
    int buffer_capacity;

    tokens = NULL;
    buffer = NULL;

    tokens_capacity = 8;
    buffer_capacity = 16;

    buf_i = 0;
    tok_i = 0;
    i = 0;

    /* printf("kontrola\n"); */
    /* kontrola spravneho uzavreni do zavorek*/
    if (!brackets_validation(input)) {
        fprintf(stderr, "ERR_SYNTAX_ERROR: invalid brackets format");
        *error = ERR_SYNTAX_ERROR;
        return NULL;
    }

    tokens = (char **)malloc(tokens_capacity * sizeof(char *));
    buffer = (char *)malloc(buffer_capacity);

    /* kontrola pameti */
    if (!tokens || !buffer) {
        free(tokens);
        free(buffer);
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

        /* zavorky, pridan i apostrof pro funkci quote a promenne */
        if (c == '(' || c == ')' || c == '\'') {
            /* tokens[tok_i] = malloc(2*sizeof(char)); */
            /*printf("kontrola |%c| \n", c); */

            /* kontrola preteceni */
            if (tok_i >= tokens_capacity) {
                if (grow_tokens(&tokens, &tokens_capacity) != ERR_NO_ERROR) {
                    free(buffer);
                    free_tokens(tokens, tok_i);
                    *error = ERR_OUT_OF_MEMORY;
                    return NULL;
                }
            }
            tokens[tok_i] = malloc(2);
            /* kontrola alokace */
            if (!tokens[tok_i]) {
                free(buffer);
                free_tokens(tokens, tok_i);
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
        while (input[i] != '\0' && !isspace((unsigned char)input[i]) && input[i] != '(' && input[i] != ')' && input[i] != ';')
        {
            /* kontrola preteceni */
            if (buf_i + 1 >= buffer_capacity) {
                if (grow_buffer(&buffer, &buffer_capacity) != ERR_NO_ERROR) {
                    free(buffer);
                    free_tokens(tokens, tok_i);
                    *error = ERR_OUT_OF_MEMORY;
                    return NULL;
                }
            }
            buffer[buf_i++] = input[i];
            i++;
        }

        buffer[buf_i] = '\0';

        /* vse na uppercase */
        for (j = 0; buffer[j]; j++) {
            buffer[j] = toupper((unsigned char)buffer[j]);
        }

        /* kontrola preteceni */
        if (tok_i >= tokens_capacity) {
            if (grow_tokens(&tokens, &tokens_capacity) != ERR_NO_ERROR) {
                free(buffer);
                free_tokens(tokens, tok_i);
                *error = ERR_OUT_OF_MEMORY;
                return NULL;
            }
        }


        tokens[tok_i] = malloc(strlen(buffer) + 1);
        /* kontrola alokace */
        if (!tokens[tok_i]) {
            free(buffer);
            free_tokens(tokens, tok_i);
            *error = ERR_OUT_OF_MEMORY;
            return NULL;
        }

        strcpy(tokens[tok_i], buffer);
        tok_i++;

    }
    free(buffer);
    *count = tok_i;
    return tokens;
}


/* uvolneni pole tokenu kdyz uz byly pouzity*/
void free_tokens(char **tokens, int count) {
    int i;

    if (!tokens) {
        return;
    }

    for (i = 0; i < count; i++)
        free(tokens[i]);

    free(tokens);
}
