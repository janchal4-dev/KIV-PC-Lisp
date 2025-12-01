#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "parser.h"
#include "lisp.h"
#include "list.h"
#include "gc.h"

static int is_integer(const char *s) {
    /* pokud obsahuje cislo znamenko zjisti zda je cislo na dalsim indexu */
    if (*s == '+' || *s == '-') {
        s++;
    }

    /* pokud prazdne */
    if (!*s) {
        return 0;
    }

    while (*s) {
        if (!isdigit((unsigned char)*s)) {
            return 0;
        }
        s++;
    }
    return 1;
}

Value *parse_tokens(char **tokens, int *pos, int count) {
    char *one_tok, *sym;
    List *lst;
    int *n;
    Value *elem, *v;


    if (*pos >= count) {
        return NULL;
    }

    one_tok = tokens[*pos];
    /*printf("PARSED atom '%s'\n", one_tok); */

    /* --------- OSETRENI APOSTROFU 'X  =>  (quote X) --------- */
    if (strcmp(one_tok, "'") == 0) {

        (*pos)++;  /* přeskoč samotný apostrof */

        /* musí následovat nějaký výraz */
        Value *inner = parse_tokens(tokens, pos, count);
        if (!inner) {
            return alloc_value(TYPE_ERROR, "quote: missing expression");
        }

        /* vytvoř seznam (quote inner) */
        lst = alloc_list();

        /* symbol "quote" – použij my_strdup, ať jsi ANSI-safe */
        /* printf("%d",lst->len); */
        list_append(lst, alloc_value(TYPE_SYMBOL, my_strdup("quote")));
        /*printf("%d",lst->len);*/
        list_append(lst, inner);
        /*printf("kontrola \n");*/
        return alloc_value(TYPE_LIST, lst);
    }


    /* -----TVORENI LISTU----- */
    /* ( znamena zacatek noveho vnoreni */
    if (strcmp(one_tok, "(") == 0) {
        /*printf("BEGIN LIST at token %d\n", *pos);*/
        /* vynechani ( */
        (*pos)++;

        lst = alloc_list();

        /* parsing do ) */
        while (*pos < count && strcmp(tokens[*pos], ")") != 0) {
            elem = parse_tokens(tokens, pos, count);
            if (!elem) {
                return alloc_value(TYPE_ERROR, "Unexpected end of input");
            }
            list_append(lst, elem);
        }

        if (*pos >= count)
            return alloc_value(TYPE_ERROR, "Missing closing parenthesis");
        /* vynechani )*/
        (*pos)++;

        return alloc_value(TYPE_LIST, lst);
    }

    /* atom */
    (*pos)++;

    /* test cisla */
    if (is_integer(one_tok)) {
        n = allocate_integer(atoi(one_tok));
        v = alloc_value(TYPE_INTEGER, n);
        return v;
    }

    /* jinak symbol */
    /*char *sym = strdup(one_tok); */
    sym = my_strdup(one_tok);
    /*printf("END LIST at token %d\n", *pos);*/

    return alloc_value(TYPE_SYMBOL, sym);
}
