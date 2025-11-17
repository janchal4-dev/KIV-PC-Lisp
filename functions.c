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
            return alloc_value(TYPE_ERROR, "Non-integer in *");

        sum *= *(int*)v->data;
        n = n->next_node;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(sum));
}


/*
  deleni /
  */
Value* builtin_dev(List *args) {
    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "Dev needs at least 1 argument");

    Node *n = args->first_node;

    /* overeni ze jde skutecne o int*/
    if (n->value->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "Non-integer in -");

    int result = *(int*)n->value->data;
    n = n->next_node;

    /* kdyz ma jen jeden argument ==> deli nulu argumentem ==> vysledek 0 */
    if (!n) {
        return alloc_value(TYPE_INTEGER, allocate_integer(0));
    }

    /* delici cyklus */
    while (n) {
        Value *v = n->value;

        if (v->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Non-integer in /");

        result /= *(int*)v->data;
        n = n->next_node;
    }
    return alloc_value(TYPE_INTEGER, allocate_integer(result));
}

/*
 Inkrementace
 */
// Value* builtin_inc(List *args) {
//     /*printf("incrementation's running \n");*/
//     if (args->len == 0)
//         return alloc_value(TYPE_ERROR, "Inc needs at least 1 argument");
//
//     Node *n = args->first_node;
//     Value *name = n->value;
//
//     /* overeni ze jde skutecne o int */
//     if (n->value->type != TYPE_INTEGER)
//         return alloc_value(TYPE_ERROR, "Inc: first argument must be integer");
//
//     Value *val = env_seeker(name->data);
//     if (val->type != TYPE_INTEGER)
//         return alloc_value(TYPE_ERROR, "inc: variable is not integer");
//
//     int x = *(int*)val->data;
//
//     /* kdyz ma cislo delku >1 at vezme i tu*/
//     n = n->next_node;
//
//     /* kdyz cislo nezadano !!!!!!!!!!!!!! jeste zjisitit jestli nemá return na erroru*/
//     int inc_value = 1;
//
//     n = n->next_node;
//     if (n) {
//         if (n->value->type != TYPE_INTEGER)
//             return alloc_value(TYPE_ERROR, "inc: second argument must be integer");
//         inc_value = *(int*)n->value->data;
//     }
//
//     int new_value = x + inc_value;
//
//     // uložit zpět do proměnné
//     env_set(name->data, alloc_value(TYPE_INTEGER, allocate_integer(new_value)));
//
//     return alloc_value(TYPE_INTEGER, allocate_integer(new_value));
// }

Value* builtin_inc(List *args) {

}


/*
 Dekrementace
 */

Value* builtin_dec(List *args) {
    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "Dec needs at least 1 argument");

    Node *n = args->first_node;

    /* overeni ze jde skutecne o int */
    if (n->value->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "Dec: first argument must be integer");

    int base = *(int*)n->value->data;

    /* kdyz ma cislo delku >1 at vezme i tu*/
    n = n->next_node;

    /* kdyz cislo nezadano !!!!!!!!!!!!!! jeste zjisitit jestli nemá return na erroru*/
    int dec_value = 1;

    if (n != NULL) {
        if (n->value->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Dec: second argument must be integer");
        dec_value = *(int*)n->value->data;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(base - dec_value));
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
