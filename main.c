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

void print_value(Value *v);
void print_list(List *lst);

void print_value(Value *v) {
    Node *n;
    int first;
    if (!v) { printf("NULL"); return; }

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
            /* Debug – ať hned vidíš co to je za číslo */
            printf("<unknown type=%d data=%p>", v->type, v->data);
            break;
    }
}


void print_list(List *lst) {
    Node *curr;
    printf("(");
    curr = lst->first_node;

    while (curr) {
        print_value(curr->value);
        if (curr->next_node)
            printf(" ");
        curr = curr->next_node;
    }

    printf(")");
}




int main(void) {

    /*char input[256];
    int count = 0;
    int i, pos;
    strcpy(input,"(+ 4 6 (* 2 6 7 (+ 5 2))) (set arr '(5 1 7 3 2 6 4 9 8)) Bush ;Algore \n Clinton"); */
/*
    char **tokens = tokenize(input, &count);

    /*
    for (i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }
    */
/*
    pos = 0;
    printf("\n--- PARSER OUTPUT ---\n");
    while (pos < count) {
        Value *expr = parse_tokens(tokens, &pos, count);
        if (!expr) break;
        printf("EXPR: ");
        print_value(expr);
        printf("\n");
    }


    freeTokens(tokens, count);

/*

    char *buffer = file_reader("input.txt");
    if (!buffer) {
        fprintf(stderr, "Nelze otevřít input.txt\n");
        return EXIT_FAILURE;
    }
    char **tokens = tokenize(buffer, &count);

    printf("Tokenů: %d\n", count);
    for (i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }

    printf("=== EXPR ===\n");
    pos = 0;
    while (pos < count) {
        Value *expr = parse_tokens(tokens, &pos, count);
        if (!expr) break;

        print_value(expr);  // debug – zatím klidně jen vypiš, že je to LIST / SYMBOL / INTEGER
        printf("\n");
    }

    freeTokens(tokens, count);
    free(buffer);
    printf("(while swapped (set i 1) (set swapped nil) (while (< i len) (set num1 (nth (- i 1) arr)) (set num2 (nth i arr)) (if (> num1 num2) ((set (nth (- i 1) arr) num2) (set (nth i arr) num1) (set swapped T))) (inc i 1)))");

*/
    int pos, count;
    char input[256];
    char **toks;
    Value *expr;
    Value *res;


    env_init();
    env_add_builtin("+", builtin_sum);
    env_add_builtin("set", builtin_set);
    /*
    //strcpy(input,"(+ 5 ( - 1 2 3))");
    //strcpy(input,"(- 2)");
    //strcpy(input,"(set x 10)");
    //strcpy(input,"(* -5 (+ 2 5))"); */
    strcpy(input,"(/ 899842400 157445 )");
    /*strcpy(input,"(+ 4 6 (* 2 6 7 (+ 5 2 ))) 'baf"); */
    count = 0;

    toks = tokenize(input, &count);
    pos = 0;
    /*
    printf("Tokenů: %d\n", count);expr
    for (int i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, toks[i]);
    }
*/
    expr = parse_tokens(toks, &pos, count);
    res = evaluate(expr);
    free_tokens(toks, count);

    if (res->type == TYPE_INTEGER)
        printf("Result = %d\n", *(int*)res->data);
    else
        printf("Error!\n");


    /*
    char input2[] =
    "(set x 10)"
    "(+ x 5)"
    "(+ x 7)"; */
    /*
    char input2[] =
        "(set x 10)"
        "(set x (- x 5))"
        "(set x (- x 7))";
    */

    /*char input2[] =
        "(set x 10)"
        "(print x)";*/
    /*char input2[] =
        "(set x 10)"
        "(set y 90)"
        "(min x y 999 )";  */
    /*char input2[] =
        "(set 'x 100)"
        "(set 'y x)"
        "(set 'x 15)"
        "(max y x)"; */
    /*char input2[] =
           "(set 'x 100)"
           "(set 'y x)"
           "(set 'x 15)"
           "(+ y x)"; */
    /*char input2[] =
            "(set 'a 20)"
           "(set 'a 10)"
           "(+ 3 a)"; */
    /*char input2[] = "(set arr '( 5 1 7 3 2 6 4 9 8))" "(< (nth 0 arr) (nth 1 arr))"; */
    /*char input2[] = "(set 'a 5)" "(while (> a 0) (dec a 2))" "(max a -5)";*/
    /*char input2[] = "(set 'sum 0)"
               "(set 'i 1)"
               "(while (<= i 3)"
               "  (set 'j 1)"
               "  (while (<= j 2)"
               "    (inc sum j)"
               "    (inc j 1)"
               "  )"
               "  (inc i 1)"
               ")"
               "(print sum)";
    /*char input2[] =
                "(set 'i 0)"
               "(while (<= 0 3)"
               "  (if (> i 10) (brk))"
               "  (inc i 1)"
               ")"
               "(print i)";  */


     /*char input2[] = "(set 'arr '( 53 105 80 9 8 120 5 39 16 123 18 34 112 38 84 54 96 135 43 17 126 106 28 23 95 12 60 19 10 130 41 68 75 55 119 102 86 110 107 94 30 63 124 108 4 45 71 47 115 49 56 6 104 27 89 100 24 48 15 113 98 93 46 33 61 133 35 58 87 2 117 103 20 97 11 14 131 73 82 57 134 37 129 3 26 114 13 81 7 128 66 70 85 77 99 44 1 122 50 91 72 69 83 22 92 74 21 125 111 88 67 76 42 40 121 62 59 101 132 116 36 29 118 127 31 90 78 25 79 109 51 32 65 64))"
               "(set 'swapped T)"
               "(set 'len (length arr))"
               "(while swapped"
               "  (set 'i 1)"
               "  (set 'swapped nil)"
               "  (while (< i len)"

               "    (set 'num1 (nth (- i 1) arr))"
               "    (set 'num2 (nth i arr))"
               "    (if (> num1 num2)"
               "      (while T"
               "        (set (nth (- i 1) arr) num2)"
               "        (set (nth i arr) num1)"
               "        (set 'swapped T)"

               "        (brk)"
               "      )"
               "    )"
               "    (inc i 1)"
               "  )"
               ")"
               "(print arr)";*/

   /* char input2[] =
               "(set 'a 5)"
                "(inc a 3)"
               "(print a)"
               "(set 'd '(1 2 (3 4)))"
               "(print d)"
    "(print '(1 2 (3 4)))";*/


    /*char input2[] = "(set 'arr '(10 20 30))"
                    "(print arr)"
                    "(set (nth 1 arr) -5)"
                    "(print arr)";*/
    /*char input2[] =
                "(set 'i 0)"
               "(while T"
               "  (if (> i 10) (brk))"
               "  (inc i 1)"
               ")"
               "(print i)";*/
    /*char input2[] = "(set 'a '(1 2 3 4 5))"
                    "(print a)"
                   "(set (nth 2 a) 99)"
                   "(print a)";*/
    char input2[] = "(set 'a '(1 2 3 4 5 a)) (print a) (set (nth 2 a) 99) (print A)";
    /*char input2[] = "(+(+ 1 2) 3)";
    /*char input2[] = "(+ NIL 1 )";*/
    /**/
    count = 0;
    int a = 0;

    /* prevod vseho na lowercase */
    while (input2[a] != '\0') {
        input2[a] = tolower((unsigned char)input2[a]);
        a++;
    }
    char **tokens = tokenize(input2, &count);

/*
    printf("Tokenů: %d\n", count);
    for (int i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, tokens[i]);
    }
*/
    pos = 0;
    /* TADY JE VEŠKEREJ LOST */
    while (pos < count) {
        Value *expr = parse_tokens(tokens, &pos, count);
        if (!expr) break;

        Value *res = evaluate(expr);
        /*print_value(res);
        printf("\n"); */
        gc_free_temporaries();
    }
    /*gc_free_temporaries();*/
    free_tokens(tokens, count);

    /*strcpy(input,"(= 7 9)");
    strcpy(input,"(/= 7 9)");
    strcpy(input,"(< 1 2 3 4 8)");
    strcpy(input,"(> 3 1)");
    strcpy(input,"(>= 3 2)");
    strcpy(input,"(max (min 7 5) 4)");
    strcpy(input,"(max 25 71)");
    strcpy(input,"(quote (A B 257 587))");
    strcpy(input,"(' (a B (257 587)))");
    strcpy(input,"(+ 4 6 (* 2 6 7 (+ 5 2 ))) 'baf");
    /*strcpy(input,"(list 1 (list 2 3))");
    strcpy(input,"(set arr '( 5 1 7 3 2 6 4 9 8))");
    strcpy(input, "(atom '(25 3))");
    strcpy(input, "(nth 0 '(25 3 5))");
    strcpy(input, "(car '(3 5))");
    strcpy(input, "(cdr '(3 5 7 8 9))");
    strcpy(input, "(length '(1 2 3 4))");
    strcpy(input, "(list 1 (list 2 3))");
    strcpy(input, "(if (> -5 0) 1 (if (= 3 4)2 3))");*/
    count = 0;

    toks = tokenize(input, &count);
    pos = 0;

    /* printf("Tokenů: %d\n", count);
    for (int i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, toks[i]);
    } */

    expr = parse_tokens(toks, &pos, count);
    res = evaluate(expr);
    printf("---------------\n");
    print_value(res);
    free_tokens(toks, count);
    printf("\n---------------\n");

    /* --- ČTENÍ ZE SOUBORU --- */
    char *buffer = file_reader("input.txt");
    if (!buffer) {
        printf("Nelze otevřít input.txt\n");
        free_buffer(buffer);
        gc_free_everything();
        return 1;
    }
    pos = 0;
    count = 0;
    tokens = tokenize(buffer, &count);

    free_buffer(buffer);

    /* uvolneni bufferu znaku ze souboru*/

    /*free_buffer(buffer);
/*
    printf("INPUT:\n%s\n", buffer);

/*
    printf("\n Tokeny ze souboru\n");
    printf("%d \n",count);
    for (int i = 0; i < count; i++) {
        printf("tokens[%d] = %s\n", i, toks[i]);
    }*/


    while (pos < count) {
        Value *expr = parse_tokens(tokens, &pos, count);
        if (!expr) break;
        /*printf("EXPR: ");
        print_value(expr);
        printf("\n");*/
        Value *res = evaluate(expr);
        /*print_value(res);
        printf("\n");*/
        gc_free_temporaries();
    }
    free_tokens(tokens, count);

    gc_free_everything();

    return return_value;
}