#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "lisp.h"
#include "list.h"
#include "environment.h"
 /*
  scitani +
  */
Value* builtin_sum(List *args) {
    /*printf("PLUS got len=%d\n", args->len); */

    int sum = 0;
    Node *n = args->first_node;

    while (n) {
        Value *v = n->value;

        /* overeni ze pracujeme s integerem*/
        if (v->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Non-integer in +");

        sum += *(int*)v->data;
        n = n->next_node;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(sum));
}

/*
  odecitani -
  */
Value* builtin_sub(List *args) {
    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "Sub needs at least 1 argument");

    Node *n = args->first_node;

    /* overeni ze jde skutecne o int*/
    if (n->value->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "Non-integer in -");

    int result = *(int*)n->value->data;
    n = n->next_node;

    /* kdyz ma jen jeden argument ==> jeho negace */
    if (!n) {
        return alloc_value(TYPE_INTEGER, allocate_integer(-result));
    }

    /* odecitaci cyklus */
    while (n) {
        Value *v = n->value;

        if (v->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Non-integer in -");

        result -= *(int*)v->data;
        n = n->next_node;
    }
    return alloc_value(TYPE_INTEGER, allocate_integer(result));
}

/*
  nasobeni *
  */
Value* builtin_mul(List *args) {
    /*printf("PLUS got len=%d\n", args->len); */

    int sum = 1;
    Node *n = args->first_node;

    while (n) {
        Value *v = n->value;

        /* overeni ze pracujeme s integerem*/
        if (v->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Non-integer in +");

        sum *= *(int*)v->data;
        n = n->next_node;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(sum));
}

/*
  ulozeni do promenne
  */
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
