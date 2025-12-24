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

/* navratova hodnota */
int return_value = 0;

void print_value(Value *v) {
    Node *n;
    int first;
    /*if (!v) { printf("NULL"); return; }*/
    if (!v)
        return;

    switch (v->type) {
        case TYPE_INTEGER:
            printf("%d", *(int*)v->data);
            break;
        case TYPE_SYMBOL:
             printf("%s", (char*)v->data);
             break;
        case TYPE_LIST: {
            List *lst = (List*)v->data;
            printf("(");
            n = lst->first_node;
            first = 1;
            while (n) {
                if (!first) printf(" ");
                print_value(n->value);
                first = 0;
                n = n->next_node;
            }
            printf(")");
            break;
        }
        case TYPE_ERROR:
            /* v->data je zpravidla char* */
            printf("Error: %s", v->data ? (char*)v->data : "<no message>");
            return_value = 2;
            break;

        case TYPE_FUNCTION:
            printf("<function>");
            break;

        case TYPE_BINDING:
            printf("<binding>");
            break;

        case TYPE_BRK:
            printf("<break>");
            break;

        default:
            /*printf("<unknown type=%d data=%p>", v->type, v->data); */
            break;
    }
}


int interactive_mode() {
    int tokens_pos, tokens_count, line_number, i;
    char input[256];
    char **tokens;
    Value *expressions;
    Value *result;

    env_init();
    line_number = 1;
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
        tokens = tokenize(input, &tokens_count);

        /* test tokenizace */
        if (!tokens) {
            return  1;

        }


        while (tokens_pos < tokens_count) {
            expressions = parse_tokens(tokens, &tokens_pos, tokens_count);
            /* test */
            if (!expressions) {
                break;
            }

            /*last_call_was_print = 0;*/
            result = evaluate(expressions);

            /* netisknuti NIL z print */
            if (!(result->type == TYPE_SYMBOL && strcmp((char*)result->data, "NIL") == 0 && last_call_was_print)) {
                print_value(result);
            }

            last_call_was_print = 0;

            /* odradkovani */
            if (tokens_count-tokens_pos > 1) {
                printf("\n");
            }


            gc_free_temporaries();
        }
        free_tokens(tokens, tokens_pos);
        line_number++;
    }
}

int file_read_mode(int v_mode) {
    int tokens_pos, tokens_count, printed;
    char **tokens;
    Value *expressions;
    Value *result;


    env_init();

    /* cteni ze souboru */
    char *buffer = file_reader("input.txt");
    if (!buffer) {
        printf("Nelze otevřít input.txt\n");
        free_buffer(buffer);
        gc_free_everything();
        return 1;
    }


    tokens_pos = 0;
    tokens_count = 0;
    tokens = tokenize(buffer, &tokens_count);

/*
    printf("\n Tokeny ze souboru\n");
    printf("%d \n",tokens_count);
    for (int i = 0; i < tokens_count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }
    */

    free_buffer(buffer);

    while (tokens_pos < tokens_count) {
        expressions = parse_tokens(tokens, &tokens_pos, tokens_count);
        if (!expressions)
            break;
        /*printf("EXPR: ");
        print_value(expr);
        printf("\n");*/
        /*last_call_was_print = 0;*/
        result = evaluate(expressions);

        printed= 0;

        /* chyba se tiskne vzdy */
        if (result->type == TYPE_ERROR) {
            print_value(result);
            printed= 1;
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
    free_tokens(tokens, tokens_count);
}




int main(void) {

    /*interactive_mode();*/

    file_read_mode(1);

    gc_free_everything();

    return return_value;
}