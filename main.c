#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include <stdio.h>
#include <ctype.h>

#include "tokenizer.h"
#include "parser.h"
#include "eval.h"

int main(void) {
    char input[256];

    while (1) {
        printf("LISP> ");
        /* ukonceni pomocí Bye*/
        if (fgets(input, 256, stdin)) {
            /* odebere n*/
            input[strcspn(input, "\n")] = '\0';

            if (strcmp(input, "Bye") == 0) {
                break;
            }
        }


        int count, pos = 0;
        char **tokens = tokenize(input, &count);

        /* vypis tokenu*/

        for (int i = 0; i < count; i++) {
            printf("tokens[%d] = %s\n", i, tokens[i]);
        }



        // Node *expr = parse(tokens, &pos, count);
        // Node *result = eval(expr);
        //
        // if (result && result->type == NODE_INT)
        //     printf("= %ld\n", result->number);

        freeTokens(tokens, count);
    }
    return 0;
}