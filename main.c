#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "tokenizer.h"
#include "parser.h"
#include "filereader.h"
#include "lisp.h"
#include "list.h"
#include "evaluation.h"
#include "environment.h"
#include "functions.h"
#include "gc.h"

/* Globalni navratova hodnota - vychoze nastavena na 0 */
int return_value = ERR_NO_ERROR;

/* Rekurzivni tisk vyrazu AST*/
void print_expr(Value *v) {
    Node *n, *cur;
    List *lst;
    if (!v) {
        return;
    }

    if (v->type == TYPE_LIST) {
        lst = v->data;

        if (lst->len == 2) {
            n = lst->first_node;
            if (n->value->type == TYPE_SYMBOL &&
                strcmp(n->value->data, "QUOTE") == 0) {
                printf("'");
                print_expr(n->next_node->value);
                return;
                }
        }

        printf("(");
        cur = lst->first_node;
        while (cur) {
            print_expr(cur->value);
            if (cur->next_node) printf(" ");
            cur = cur->next_node;
        }
        printf(")");
        return;
    }

    if (v->type == TYPE_SYMBOL) {
        printf("%s",(char *)v->data);
        return;
    }

    if (v->type == TYPE_INTEGER) {
        printf("%d", *(int *)v->data);
        return;
    }
}

/*
 * Interaktivni rezim interpretu
 *
 * - Cte vstup radek po radku a rovnou vyhodnocuje
 * - Stav prostredi zachovan mezi vstupy
 * - Ukoncen chybou nebo prikazem (quit)
 */
int interactive_mode() {
    int tokens_pos, tokens_count, line_number, i, tokens_error;
    char input[256];
    char **tokens;
    Value *expressions;
    Value *result;

    env_init();
    line_number = 1;
    tokens_error = ERR_NO_ERROR;



    while (1) {
        /* cteni uzivatelskeho vstupu */
        if (line_number == 1)
            printf("[%d]> ", line_number);
        else
            printf("\n[%d]> ", line_number);

        if (!fgets(input, sizeof(input), stdin))
            break;

        input[strcspn(input, "\n")] = '\0';

        /* prevod vseho na uppercase */
        i = 0;
        while (input[i] != '\0') {
            input[i] = toupper((unsigned char)input[i]);
            i++;
        }

        /* ukonceni */
        if (strcmp(input, "(QUIT)") == 0) {
            printf("Bye.");
            break;
        }

        /* zpracovani */
        tokens_pos = 0;
        tokens_count = 0;
        tokens = tokenize(input, &tokens_count, &tokens_error);

        /* test tokenizace */
        if (!tokens) {
            return tokens_error;
        }


        while (tokens_pos < tokens_count) {
            expressions = parse_tokens(tokens, &tokens_pos, tokens_count);
            /* test */
            if (!expressions) {
                break;
            }

            /*last_call_was_print = 0;*/
            result = evaluate(expressions);

            if (result->type == TYPE_ERROR) {
                print_value(result);
                fprintf(stderr, "\n");
                free_tokens(tokens, tokens_count);
                gc_free_temporaries();
                /*return return_value;*/
                return ERR_SYNTAX_ERROR;
            }

            /* netisknuti NIL z print */
            if (!(result->type == TYPE_SYMBOL && strcmp((char*)result->data, "NIL") == 0 && last_call_was_print)) {
                print_value(result);
            }

            last_call_was_print = 0;

            /* odradkovani */
            if (tokens_count-tokens_pos > 1) {
                printf("\n");
            }

            /* ukonceni v pripade vypsani chyby */
            if (return_value != ERR_NO_ERROR) {
                free_tokens(tokens, tokens_count);
                return return_value;
            }

            gc_free_temporaries();
        }
        free_tokens(tokens, tokens_count);
        line_number++;
    }
    return ERR_NO_ERROR;
}

/*
 * Souborovy rezim interpretu
 *
 * - Nacte cely vstupni soubor do pameti a rovnou vyhodnoti
 * - Volitelne vypisuje uz behem evaluace prikazem -v
 */
int file_read_mode(char *filename ,int v_mode) {
    int tokens_pos, tokens_count, printed, tokens_error, line_num;
    char **tokens;
    Value *expressions;
    Value *result;
    char *buffer;
    int read_error;

    line_num = 1;

    env_init();
    tokens_error = ERR_NO_ERROR;

    /* cteni ze souboru */
    read_error = file_reader(filename, &buffer);

    if (read_error != ERR_NO_ERROR) {
        switch (read_error) {
            case ERR_INVALID_INPUT_FILE:
                fprintf(stderr, "ERR_INVALID_INPUT_FILE: Cannot open %s\n", filename);
                break;

            case ERR_FILE_ACCESS_FAILURE:
                fprintf(stderr, "ERR_FILE_ACCESS_FAILURE: file access failure\n");
                break;

            case ERR_OUT_OF_MEMORY:
                fprintf(stderr, "ERR_OUT_OF_MEMORY: out of memory\n");
                break;
        }

        return read_error;
    }

    tokens_pos = 0;
    tokens_count = 0;
    tokens = tokenize(buffer, &tokens_count, &tokens_error);

    /* test tokenizace */
    if (!tokens) {
        free_buffer(buffer);
        fprintf(stderr, "ERR_OUT_OF_MEMORY: Out of memory\n");
        return tokens_error;
    }


    while (tokens_pos < tokens_count) {
        expressions = parse_tokens(tokens, &tokens_pos, tokens_count);
        if (!expressions) {
            /*break;   */
            free_tokens(tokens, tokens_count);
            fprintf(stderr, "ERR_SYNTAX_ERROR: Invalid tokens\n");
            return ERR_SYNTAX_ERROR;
        }

        if (v_mode) {
            printf("[%d]> ", line_num++);
            print_expr(expressions);
            printf("\n");
        }

        result = evaluate(expressions);

        printed= 0;
        /* chyba se tiskne vzdy */
        if (result->type == TYPE_ERROR) {
            print_value(result);
            fprintf(stderr, "\n");
            free_tokens(tokens, tokens_count);
            return ERR_SYNTAX_ERROR;
        }


        /* netisknuti NIL z print */
        else if (v_mode) {
            if (!(result->type == TYPE_SYMBOL && strcmp((char*)result->data, "NIL") == 0 && last_call_was_print)) {
                print_value(result);
                printed = 1;

            }
        }
        /* odradkovani */
        if (printed || last_call_was_print) {
            printf("\n");
        }

        gc_free_temporaries();
    }
    free_buffer(buffer);
    free_tokens(tokens, tokens_count);
    return ERR_NO_ERROR;
}

/*
 * Hlavni vstup
 * -jen zpracovava argumenty, rozhoduje o rezimu a vraci chybove hodnoty
 */
int main(int argc, char *argv[]) {
    /*int return_value = ERR_NO_ERROR;*/
    int i;
    char *input_file;

    input_file = NULL;
    v_mode_on = 0;

    /* zpracovani argumentu */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) {
            v_mode_on = 1;
        } else {
            input_file = argv[i];
        }
    }

    /* chyba: -v bez souboru */
    if (v_mode_on && !input_file) {
        fprintf(stderr,"ERR_INVALID_INPUT_FILE: -v requires input file\n");
        return ERR_INVALID_INPUT_FILE;
    }

    /* interaktivni rezim */
    if (!input_file) {
        return_value = interactive_mode();
    }
    /* souborovy rezim */
    else {
        return_value = file_read_mode(input_file, v_mode_on);
    }

    gc_free_everything();

    return return_value;
}