#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "environment.h"
#include "lisp.h"
Value* evaluate(Value *value){

    /* pokud cislo -> rovnou vrati*/
    if (value->type == TYPE_INTEGER) {
        return value;
    }

    /* pokud symbol -> dohleda v environmentu */
    if (value->type == TYPE_SYMBOL)
        return env_lookup(value->data);

    /* pokud list -> prvni operator*/
    if (value->type == TYPE_LIST) {
        List *intern_list = (List*)value->data;
        /* vnori a vyhodnoti od prvniho */
        Node *first = intern_list->first_node;

        if (!first){
            return alloc_value(TYPE_ERROR, "Empty list");
        }

        /* rekurzivne zavola fci s prvnim prvkem */
        Value *firts_element = evaluate(first->value);

        /* finalni overeni ze jde o znamou fci */
        if (firts_element->type == TYPE_FUNCTION && firts_element->data != NULL) {
            // seber argumenty
            List args = {0, NULL, NULL};


            Node *arg_node = first->next_node;
            while (arg_node) {
                list_append(&args, evaluate(arg_node->value));
                arg_node = arg_node->next_node;
            }

            // Zavolej proceduru
            Value* (*func)(List*) = firts_element->data;
            return func(&args);
        }
        return alloc_value(TYPE_ERROR, "Unknown operator");
    }
    return alloc_value(TYPE_ERROR, "Invalid expression");
}
