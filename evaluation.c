#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "evaluation.h"
#include "environment.h"
#include "lisp.h"
#include "functions.h"


Value* evaluate(Value *value){
    List *intern_list, *args;
    Node *first, *arg;
    char *op_name;
    Function_wrapper *wrap;
    Value *fn_val;

    /* printf("EVAL type=%d, data=%p\n", value->type, value->data); */
    if (!value) return alloc_value(TYPE_ERROR, my_strdup("Null value"));

    if (value->type == TYPE_ERROR) {
        return value;
    }

    /* pokud cislo -> rovnou vrati*/
    if (value->type == TYPE_INTEGER) {
        /*printf("int\n"); */
        return value;
    }

    /* pokud symbol -> dohleda v environmentu */
    if (value->type == TYPE_SYMBOL) {
        /*printf("symbol\n"); */

        char *name = (char*)value->data;
        /* vestavene logicke konstanty */
        if (strcmp(name, "T") == 0 || strcmp(name, "NIL") == 0) {
            /* printf("wdojwdo"); */
            return value;   /* vrati primo T / NIL, nehledat v env */
        }

        return evaluate_symbol(value);
    }

    /* pokud list -> prvni operator*/
    if (value->type == TYPE_LIST) {
        /*printf("list\n"); */
        intern_list = (List*)value->data;
        /* vnori a vyhodnoti od prvniho */
        first = intern_list->first_node;

        /* seznam bez prvku vyvola chybu */
        if (!first){
            /*printf("Empty list\n"); */
            return alloc_value(TYPE_ERROR, my_strdup("Empty list"));
        }

        /* prvvni prvek musi byt nazvem funkce */
        if (first->value->type != TYPE_SYMBOL) {
            return alloc_value(TYPE_ERROR, my_strdup("Operator must be symbol"));
        }

        /* jmeno operatoru (+, set, if, while atd.) */
        op_name = (char*)first->value->data;

        /* Sestaveni seznamu argumentu */
        arg = first->next_node;
        /* POZOR: args zatim NEalokujeme, protoze specialni formy se chovaji jinak */

        /*
         SPECIALNI FUNKCE KTERE SE MUSI CHOVAT JINAK
         */

        /* osetreni quote */
        if (strcmp(op_name, "quote") == 0 ) {

            if (!arg)
                return alloc_value(TYPE_ERROR, my_strdup("quote: missing argument"));
            /* musi vratit kopii argumentu bez overeni evaluate */
            /*printf("nakonec se stane quote 2");*/
            return builtin_quote_copy(arg->value);
        }

        /* osetreni if */
        if (strcmp(op_name, "if") == 0 ) {
            int cond_true;
            Value *cond;

            if (!arg)
                return alloc_value(TYPE_ERROR, my_strdup("if: missing condition"));

            /* vyhodnoceni podminky  */
            cond = evaluate(arg->value);

            /* true vetev */
            arg = arg->next_node;
            if (!arg)
                return alloc_value(TYPE_ERROR, my_strdup("if: missing true-branch"));

            /* TRUE ? */
            cond_true = 0;

            if (cond->type == TYPE_SYMBOL && strcmp((char*)cond->data, "T") == 0)
            {
                cond_true = 1;
            }

            /* kdyz true -> evaluje 3. parametr */
            if (cond_true) {
                return evaluate(arg->value);
            }

            /* kdyz false */
            arg = arg->next_node;
            /* kdyz neni vetev false -> vrati NIL */
            if (!arg) {
                return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
            }

            /* evaluuj else vetev */
            return evaluate(arg->value);
        }

        /* osetreni while */
        /*if (strcmp(op_name, "while") == 0) {
            return builtin_while(first->next_node);
        }*/
        if (strcmp(op_name, "while") == 0) {

            List *args_while = alloc_list();
            Node *tmp = first->next_node;

            while (tmp) {
                list_append(args_while, tmp->value);
                tmp = tmp->next_node;
            }

            Value *r = builtin_while(args_while);
            /* args_while obsahuje jen odkazy na AST, proto staci shallow free */
            free_list_shallow(args_while);
            return r;
        }

        /* osetreni set – predavame NEVYHODNOCENE argumenty */
        if (strcmp(op_name, "set") == 0) {
            List *args_set = alloc_list();
            Node *tmp = first->next_node;

            while (tmp) {
                list_append(args_set, tmp->value);  /* raw AST Value* */
                tmp = tmp->next_node;
            }

            Value *r = builtin_set(args_set);
            /* zase jen wrapper nad AST, staci shallow free */
            free_list_shallow(args_set);
            return r;
        }

        /*
         NORMALNI METODA VYHODNOCOVANI
         */

        /* vyhledani fce v env */
        fn_val = env_seeker(op_name);
        if (!fn_val || fn_val->type != TYPE_FUNCTION || fn_val->data == NULL) {
            return alloc_value(TYPE_ERROR, my_strdup("Unknown operator"));
        }

        /* tady teprve alokujeme args pro bezne funkce */
        args = alloc_list();

        /* osetreni  inc dec */
        if (strcmp(op_name, "inc") == 0 || strcmp(op_name, "dec") == 0){
            /* kontrola minimalne jednoho argumentu */
            if (!arg) {
                free_list_shallow(args);
                return alloc_value(TYPE_ERROR, my_strdup("Missing Var name"));
            }

            /* prvni argument: symbol nebo (quote symbol) */
            Value *name_val = unwrap_quote_any(arg->value);
            if (!name_val || name_val->type != TYPE_SYMBOL) {
                free_list_shallow(args);
                return alloc_value(TYPE_ERROR, my_strdup("inc/dec: first arg must be symbol (or 'symbol)"));
            }

            /* prvni parametr: nevyhodnoceny symbol (resp. rozbaleny) */
            list_append(args, name_val);
            arg = arg->next_node;

            /* druhy parametr a dalsi normalne pres evaluate() */
            while (arg) {
                list_append(args, evaluate(arg->value));
                arg = arg->next_node;
            }
        }
        /* pro bezne fce*/
        else {

            /* evaluate na vsechny argumenty */
            while (arg) {
                list_append(args, evaluate(arg->value));
                arg = arg->next_node;
            }
        }

        /* zavolani vestavenych fci  */
        wrap = (Function_wrapper*)fn_val->data;
        Value *result = wrap->func(args);

        /* args obsahuje jen ukazatele na hodnoty, ktere ziji jinde,
           proto uvolnime pouze uzly a seznam (shallow). */
        free_list_shallow(args);

        return result;
    }

    /* kdyz to neni nic z hornich ==> je to jiste chybny vyraz */
    return alloc_value(TYPE_ERROR, my_strdup("Invalid expression"));
}