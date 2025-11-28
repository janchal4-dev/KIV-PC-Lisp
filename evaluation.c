#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "evaluation.h"
#include "environment.h"
#include "lisp.h"
#include "functions.h"
/* pokud dostanu symbol nebo (quote symbol), vrátím samotný symbol */
static Value *unwrap_quoted_symbol(Value *v){
    List *lst;
    Node *n;
    /*printf("kontrola ");*/

    if (!v) return NULL;

    /* obyčejný symbol necháme být */
    if (v->type == TYPE_SYMBOL) {
        return v;
    }

    /* (quote něco) – chceme ten druhý prvek, pokud je to symbol */
    if (v->type == TYPE_LIST) {
        lst = (List*)v->data;
        if (!lst || lst->len != 2) {
            return v;
        }

        n = lst->first_node;
        if (!n || !n->next_node) return v;

        if (n->value->type == TYPE_SYMBOL &&
            strcmp((char*)n->value->data, "quote") == 0) {
            /*printf("nakonec se stane quote ");*/

            /* vrátíme druhý prvek – to je to X v (quote X) */
            return n->next_node->value;
            }
    }

    return v;
}


Value* evaluate(Value *value){
    List *intern_list, *args;
    Node *first, *arg;
    char *op_name;
    Function_wrapper *wrap;
    Value *fn_val;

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
        intern_list = (List*)value->data;
        /* vnori a vyhodnoti od prvniho */
        first = intern_list->first_node;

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
        op_name = (char*)first->value->data;

        /* SestavenI seznamu argumentu */
        arg = first->next_node;
        args = alloc_list();


        /*
         SPECIALNI FUNKCE KTERE SE MUSI CHOVAT JINAK
         */

        /* osetrerni quote */
        if (strcmp(op_name, "quote") == 0 ) {

            if (!arg)
                return alloc_value(TYPE_ERROR, "quote: missing argument");
            /* musi vratit kopii argumentu bez overeni evaluate */
            /*printf("nakonec se stane quote 2");*/
            return builtin_quote_copy(arg->value);
        }

        /* osetreni listu */
        // if (strcmp(op_name, "list") == 0) {
        //     List *new_list = alloc_list();
        //     Node *a = first->next_node;
        //
        //     while (a) {
        //         list_append(new_list, builtin_quote_copy(a->value));
        //         a = a->next_node;
        //     }
        //     /* taky se musi vyhnout evaluate*/
        //     return alloc_value(TYPE_LIST, new_list);
        // }


        /*
         NORMALNI METODA VYHODNOCOVANI
         */

        /* vyhledani fce v env */
        fn_val = env_seeker(op_name);
        if (!fn_val || fn_val->type != TYPE_FUNCTION || fn_val->data == NULL) {
            return alloc_value(TYPE_ERROR, "Unknown operator");
        }

        /* osetreni set inc dec */
        if (strcmp(op_name, "set") == 0 || strcmp(op_name, "inc") == 0 || strcmp(op_name, "dec") == 0){
            /* kontrola minimálne dvou argumentu */
            if (!arg) {
                return alloc_value(TYPE_ERROR, "Missing Var name");
            }

            /* první argument: symbol nebo (quote symbol) */
            Value *name_val = unwrap_quoted_symbol(arg->value);
            if (!name_val || name_val->type != TYPE_SYMBOL) {
                return alloc_value(TYPE_ERROR, "set/inc/dec: first arg must be symbol (or 'symbol)");
            }

            /* preskoceni prvniho parametru (aby se nevyhodnocoval nazev promenne) */
            list_append(args, name_val);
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
        /*Value* (*func)(List*) = fn_val->data;
        return func(args);*/
        wrap = (Function_wrapper*)fn_val->data;
        return wrap->func(args);

    }
    /* kdyz to neni nic z hornich ==> je to jiste chybny vyraz */
    return alloc_value(TYPE_ERROR, "Invalid expression");
}
