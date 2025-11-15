#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "tokenizer.h"
#include "parser.h"
#include "filereader.h"


int main(void) {
    char input[256];
    int count = 0;
    int i;
    strcpy(input,"(+ 4 6 (* 2 6 7 (+ 5 2))) (set arr '(5 1 7 3 2 6 4 9 8)) Bush ;Algore \n Clinton");

    char **tokens = tokenize(input, &count);

    for (i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }

    freeTokens(tokens, count);


    /* --- ČTENÍ ZE SOUBORU --- */
    char *buffer = file_reader("input.txt");
    if (!buffer) {
        printf("Nelze otevřít input.txt\n");
        return 1;
    }
    count = 0;
    tokens = tokenize(buffer, &count);

    printf("\n*** TOKENY ZE SOUBORU ***\n");
    printf("%d \n",count);
    for (i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }

    freeTokens(tokens, count);
    free(buffer);


    return EXIT_SUCCESS;
}