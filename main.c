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

/* navratova hodnota - vychoze 0 */
int return_value = ERR_NO_ERROR;

void print_value(Value *v) {
    Node *n;
    int first;
    /*if (!v) { printf("NULL"); return; }*/
    if (!v) {
        return;
    }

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
            /*printf("Error: %s", v->data ? (char*)v->data : "<no message>"); */
            /*return_value = ERR_SYNTAX_ERROR;*/
            fprintf(stderr, "ERR_SYNTAX_ERROR: %s",v->data ? (char*)v->data : "<no message>");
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
static void print_upper(const char *s) {
    while (*s) {
        putchar(toupper((unsigned char)*s));
        s++;
    }
}


void print_expr(Value *v) {
    if (!v) return;

    if (v->type == TYPE_LIST) {
        List *lst = v->data;

        if (lst->len == 2) {
            Node *n = lst->first_node;
            if (n->value->type == TYPE_SYMBOL &&
                strcmp(n->value->data, "quote") == 0) {

                printf("'");
                print_expr(n->next_node->value);
                return;
                }
        }

        printf("(");
        Node *cur = lst->first_node;
        while (cur) {
            print_expr(cur->value);
            if (cur->next_node) printf(" ");
            cur = cur->next_node;
        }
        printf(")");
        return;
    }

    if (v->type == TYPE_SYMBOL) {
        print_upper((char *)v->data);
        return;
    }

    if (v->type == TYPE_INTEGER) {
        printf("%d", *(int *)v->data);
        return;
    }
}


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

int file_read_mode(char *filename ,int v_mode) {
    int tokens_pos, tokens_count, printed, tokens_error, line_num, buffer_i;
    char **tokens;
    Value *expressions;
    Value *result;
    char *buffer;
    int read_error;
    int i;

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
    /* debugging bufferu */
    /*for (i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == '\n')
            printf("\\n\n");
        else if (buffer[i] == ' ')
            printf("·");
        else
            putchar(buffer[i]);
    }
    printf("\n");*/

    buffer_i = 0;
    tokens_pos = 0;
    tokens_count = 0;
    tokens = tokenize(buffer, &tokens_count, &tokens_error);

    /* test tokenizace */
    if (!tokens) {
        free_buffer(buffer);
        fprintf(stderr, "ERR_OUT_OF_MEMORY: Out of memory\n");
        return tokens_error;
    }

/*
    printf("\n Tokeny ze souboru\n");
    printf("%d \n",tokens_count);
    for (int i = 0; i < tokens_count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }
    */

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

        /*printf("EXPR: ");
        print_value(expr);
        printf("\n");*/
        /*last_call_was_print = 0;*/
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

        /* ukonceni v pripade vypsani chyby */
        /*if (return_value != ERR_NO_ERROR) {
            free_tokens(tokens, tokens_count);
            return return_value;
        }*/


        gc_free_temporaries();
    }
    free_buffer(buffer);
    free_tokens(tokens, tokens_count);
    return ERR_NO_ERROR;
}




int main(int argc, char *argv[]) {
    /*int return_value = ERR_NO_ERROR;*/
    int v_mode, i;
    char *input_file;

    input_file = NULL;
    v_mode = 0;

    /* zpracovani argumentu */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) {
            v_mode = 1;
            v_mode_on = 0;
        } else {
            input_file = argv[i];
        }
    }

    /* chyba: -v bez souboru */
    if (v_mode && !input_file) {
        fprintf(stderr,"ERR_INVALID_INPUT_FILE: -v requires input file\n");
        return ERR_INVALID_INPUT_FILE;
    }

    /* interaktivni rezim */
    if (!input_file) {
        return_value = interactive_mode();
    }
    /* souborovy rezim */
    else {
        return_value = file_read_mode(input_file, v_mode);
    }

    /*printf("%d",return_value);*/

    gc_free_everything();

    return return_value;
}