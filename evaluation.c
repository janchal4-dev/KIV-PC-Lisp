#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "environment.h"
#include "lisp.h"


Value* evaluate(Value *value){
    /* printf("EVAL type=%d, data=%p\n", value->type, value->data); */

    /* pokud cislo -> rovnou vrati*/
    if (value->type == TYPE_INTEGER) {
        /*printf("int\n"); */
        return value;
    }

    /* pokud symbol -> dohleda v environmentu */
    if (value->type == TYPE_SYMBOL) {
        /*printf("symbol\n"); */
        return env_seeker(value->data);
    }

    /* pokud list -> prvni operator*/
    if (value->type == TYPE_LIST) {
        /*printf("list\n"); */
        List *intern_list = (List*)value->data;
        /* vnori a vyhodnoti od prvniho */
        Node *first = intern_list->first_node;

        /* seznam bez prvku vyvola chybu */
        if (!first){
            /*printf("Empty list\n"); */
            return alloc_value(TYPE_ERROR, "Empty list");
        }

        /* prvvni prvek musi byt nazvem funkce */
        if (first->value->type != TYPE_SYMBOL) {
            return alloc_value(TYPE_ERROR, "Operator must be symbol");
        }

        /* jmeno operatoru (+, set, if, while atd.) */
        char *op_name = (char*)first->value->data;

        /* vyhledani fce v env */
        Value *fn_val = env_seeker(op_name);
        if (!fn_val || fn_val->type != TYPE_FUNCTION || fn_val->data == NULL) {
            return alloc_value(TYPE_ERROR, "Unknown operator");
        }

        /* SestavenI seznamu argumentu */
        List *args = alloc_list();
        Node *arg = first->next_node;

        /* osetreni set inc dec */
        if (strcmp(op_name, "set") == 0 || strcmp(op_name, "inc") == 0 || strcmp(op_name, "dec") == 0){
            /* kontrola minimálne dvou argumentu */
            if (!arg) {
                return alloc_value(TYPE_ERROR, "Missing Var name");
            }

            /* preskoceni prvniho parametru (aby se nevyhodnocoval nazev promenne) */
            list_append(args, arg->value);
            arg = arg->next_node;

            /* druhý parametr normálně evaluate() */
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
        Value* (*func)(List*) = fn_val->data;

        /*printf("Passed\n"); */

        return func(args);
    }
    /* kdyz to neni nic z hornich ==> je to jiste chybny vyraz */
    return alloc_value(TYPE_ERROR, "Invalid expression");
}
