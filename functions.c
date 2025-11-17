#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "lisp.h"
#include "list.h"
#include "environment.h"

Value* builtin_sum(List *args) {
    /*printf("PLUS got len=%d\n", args->len); */

    int sum = 0;
    Node *n = args->first_node;

    while (n) {
        Value *v = n->value;

        if (v->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Non-integer in +");

        sum += *(int*)v->data;
        n = n->next_node;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(sum));
}


Value* builtin_set(List *args) {
    if (args->len != 2)
        return alloc_value(TYPE_ERROR, "SET needs 2 arguments");

    Value *name = args->first_node->value;
    Value *val  = args->first_node->next_node->value;

    if (name->type != TYPE_SYMBOL)
        return alloc_value(TYPE_ERROR, "SET: first arg must be symbol");

    env_set((char*)name->data, val);
    return val;
}
