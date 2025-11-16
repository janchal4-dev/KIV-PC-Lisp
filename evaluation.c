#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "environment.h"
#include "lisp.h"
// Value* evaluate(Value *value){
//     printf("EVAL type=%d, data=%p\n", value->type, value->data);
//
//     /* pokud cislo -> rovnou vrati*/
//     if (value->type == TYPE_INTEGER) {
//         printf("int\n");
//         return value;
//     }
//
//     /* pokud symbol -> dohleda v environmentu */
//     if (value->type == TYPE_SYMBOL) {
//         printf("symbol\n");
//         return env_seeker(value->data);
//     }
//
//     /* pokud list -> prvni operator*/
//     if (value->type == TYPE_LIST) {
//         printf("list\n");
//         List *intern_list = (List*)value->data;
//
//         /* vnori a vyhodnoti od prvniho */
//         Node *first = intern_list->first_node;
//
//         /* seznam bez prvku vyvola chybu */
//         if (!first){
//             printf("Empty list\n");
//             return alloc_value(TYPE_ERROR, "Empty list");
//         }
//
//         /* prvvni prvek by mel byt nazvem funkce */
//         Value *firts_element = evaluate(first->value);
//
//         /* finalni overeni ze jde o znamou fci */
//         if (firts_element->type == TYPE_FUNCTION && firts_element->data != NULL) {
//             /**/
//             printf("Function\n");
//             List *args = alloc_list();
//
//             Node *arg_node = first->next_node;
//             /* rekurziivni vyhodnocovani argumentu */
//             while (arg_node) {
//                 printf("arg_node=%p\n", arg_node);
//                 list_append(args, evaluate(arg_node->value));
//                 arg_node = arg_node->next_node;
//             }
//
//             /* zavola implementovane funkce */
//             Value* (*func)(List*) = firts_element->data;
//             printf("Passed");
//             return func(args);
//         }
//         return alloc_value(TYPE_ERROR, "Unknown operator");
//     }
//     /* pokud vyraz neni ani int, ani symbol, ani fce */
//     return alloc_value(TYPE_ERROR, "Invalid expression");
// }

Value* evaluate(Value *value){
    printf("EVAL type=%d, data=%p\n", value->type, value->data);

    if (value->type == TYPE_INTEGER) {
        return value;
    }

    if (value->type == TYPE_SYMBOL)
        return env_seeker(value->data);

    if (value->type == TYPE_LIST) {
        List *intern_list = (List*)value->data;
        Node *first = intern_list->first_node;

        if (!first){
            return alloc_value(TYPE_ERROR, "Empty list");
        }

        // první prvek – očekáváme symbol operátoru
        if (first->value->type != TYPE_SYMBOL) {
            return alloc_value(TYPE_ERROR, "Operator must be symbol");
        }

        char *op_name = (char*)first->value->data;
        Value *fn_val = env_seeker(op_name);
        if (!fn_val || fn_val->type != TYPE_FUNCTION || fn_val->data == NULL) {
            return alloc_value(TYPE_ERROR, "Unknown operator");
        }

        List *args = alloc_list();
        Node *arg_node = first->next_node;

        /* --- SPECIÁLNÍ FORM: (set name expr) --- */
        if (strcmp(op_name, "set") == 0) {
            // 1) první argument NEevaluujeme (musí být symbol)
            if (!arg_node) {
                return alloc_value(TYPE_ERROR, "SET: missing name");
            }
            list_append(args, arg_node->value);  // raw symbol
            arg_node = arg_node->next_node;

            // 2) zbytek (u nás jen jedna hodnota) vyhodnotíme normálně
            while (arg_node) {
                list_append(args, evaluate(arg_node->value));
                arg_node = arg_node->next_node;
            }
        } else {
            /* --- BĚŽNÉ FUNKCE: všechny argumenty evaluujeme --- */
            while (arg_node) {
                list_append(args, evaluate(arg_node->value));
                arg_node = arg_node->next_node;
            }
        }

        // Zavolání implementované funkce
        Value* (*func)(List*) = fn_val->data;
        printf("Passed");
        return func(args);
    }

    return alloc_value(TYPE_ERROR, "Invalid expression");
}

