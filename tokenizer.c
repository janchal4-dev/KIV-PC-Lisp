#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tokenizer.h"

char **tokenize(const char *input, int *count) {
    char **tokens = malloc(256 * sizeof(char*));
    char buffer[256];
    int buf_i = 0;
    int tok_i = 0;
    int i;
    for (i = 0; input[i]; i++) {
        char c = input[i];

        if (isspace(c))
            continue;

        if (c == '(' || c == ')') {
            tokens[tok_i] = malloc(2);
            tokens[tok_i][0] = c;
            tokens[tok_i][1] = '\0';
            tok_i++;
            continue;
        }

        buffer[0] = '\0';
        buf_i = 0;

        while (input[i] && !isspace(input[i]) && input[i] != '(' && input[i] != ')') {
            buffer[buf_i++] = input[i++];
        }
        buffer[buf_i] = '\0';
        i--;

        tokens[tok_i] = malloc(strlen(buffer) + 1);
        strcpy(tokens[tok_i], buffer);
        tok_i++;
    }

    *count = tok_i;
    return tokens;
}

void freeTokens(char **tokens, int count) {
    int i;
    for (i = 0; i < count; i++)
        free(tokens[i]);

    free(tokens);
}
