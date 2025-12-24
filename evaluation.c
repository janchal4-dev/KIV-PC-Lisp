#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "evaluation.h"
#include "environment.h"
#include "lisp.h"
#include "functions.h"

/* globalni overeni print*/
int last_call_was_print = 0;


/* Pomocné: je to numerický operátor? (tam zakážeme NIL operand) */
static int is_numeric_operator(const char *op) {
    return (strcmp(op, "+")  == 0) ||
           (strcmp(op, "-")  == 0) ||
           (strcmp(op, "*")  == 0) ||
           (strcmp(op, "/")  == 0) ||
           (strcmp(op, "<")  == 0) ||
           (strcmp(op, ">")  == 0) ||
           (strcmp(op, "<=") == 0) ||
           (strcmp(op, ">=") == 0) ||
           (strcmp(op, "=")  == 0) ||
           (strcmp(op, "/=") == 0) ||
           (strcmp(op, "max")== 0) ||
           (strcmp(op, "min")== 0);
}

/* Pomocné: NIL jako operand není číslo */
static int is_nil(Value *v) {
    return v && v->type == TYPE_SYMBOL && v->data && strcmp((char*)v->data, "NIL") == 0;
}

Value* evaluate(Value *value)
{
    List *lst, *args;
    Node *first, *arg;
    char *op;
    Value *fn_val;
    Function_wrapper *wrap;

    /* ---------- NULL ---------- */
    if (!value)
        return alloc_value(TYPE_ERROR, "Invalid expression");

    /* ---------- ATOMY ---------- */

    if (value->type == TYPE_INTEGER)
        return value;

    if (value->type == TYPE_SYMBOL) {
        char *name = (char*)value->data;

        if (name && (!strcmp(name, "T") || !strcmp(name, "NIL")))
            return value;

        return env_seeker(name); /* musí vrátit TYPE_ERROR pokud neexistuje */
    }

    /* ---------- LIST ---------- */

    if (value->type != TYPE_LIST)
        return alloc_value(TYPE_ERROR, "Invalid expression");

    lst = (List*)value->data;
    first = lst ? lst->first_node : NULL;

    if (!first) {
        /*return alloc_value(TYPE_ERROR, "Empty list");*/
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
    }
    /* ---------- OPERATOR ---------- */

    if (!first->value || first->value->type != TYPE_SYMBOL) {
        return alloc_value(TYPE_ERROR, "First element is neither an operator nor a function");
    }
    op = (char*)first->value->data;
    if (!op)
        return alloc_value(TYPE_ERROR, "First element is neither an operator nor a function");

    arg = first->next_node;

    /* ---------- SPECIAL FORMS ---------- */

    /* quote */
    if (!strcmp(op, "quote")) {
        if (!arg)
            return alloc_value(TYPE_ERROR, "quote: missing argument");
        return builtin_quote_copy(arg->value);
    }

    /* list (nevyhodnocuje argumenty) */
    /*if (!strcmp(op, "list")) {
        List *new = alloc_list();
        if (!new)
            return alloc_value(TYPE_ERROR, "list: out of memory");

        while (arg) {
            list_append(new, builtin_quote_copy(arg->value));
            arg = arg->next_node;
        }

        return alloc_value(TYPE_LIST, new);
    }*/

    /* if */
    if (!strcmp(op, "if")) {
        if (!arg)
            return alloc_value(TYPE_ERROR, "if: missing condition");

        Value *cond = evaluate(arg->value);
        if (cond->type == TYPE_ERROR)
            return cond;

        arg = arg->next_node;
        if (!arg)
            return alloc_value(TYPE_ERROR, "if: missing true branch");

        if (cond->type == TYPE_SYMBOL && !strcmp(cond->data, "T")) /* nahradilo T - case insensitive*/
            return evaluate(arg->value);

        arg = arg->next_node;
        if (!arg)
            return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

        return evaluate(arg->value);
    }

    /* while */
    if (!strcmp(op, "while")) {
        List *wargs = alloc_list();
        if (!wargs)
            return alloc_value(TYPE_ERROR, "while: out of memory");

        Node *n = first->next_node;
        while (n) {
            list_append(wargs, n->value); /* RAW AST */
            n = n->next_node;
        }

        return builtin_while(wargs);
    }

    /* set */
    if (!strcmp(op, "set")) {
        List *sargs = alloc_list();
        if (!sargs)
            return alloc_value(TYPE_ERROR, "set: out of memory");

        Node *n = first->next_node;
        while (n) {
            list_append(sargs, n->value); /* RAW AST */
            n = n->next_node;
        }

        return builtin_set(sargs);
    }

    /* inc / dec */
    if (!strcmp(op, "inc") || !strcmp(op, "dec")) {
        if (!arg)
            return alloc_value(TYPE_ERROR, "inc/dec: missing variable");

        Value *name = unwrap_quote_any(arg->value);
        if (!name || name->type != TYPE_SYMBOL)
            return alloc_value(TYPE_ERROR,
                "inc/dec: first arg must be symbol");

        args = alloc_list();
        if (!args)
            return alloc_value(TYPE_ERROR, "out of memory");

        list_append(args, name);
        arg = arg->next_node;

        while (arg) {
            Value *ev = evaluate(arg->value);
            if (ev->type == TYPE_ERROR)
                return ev;
            list_append(args, ev);
            arg = arg->next_node;
        }

        fn_val = env_seeker(op);
        wrap = (Function_wrapper*)fn_val->data;

        /* netisknuti NIL z print */
        last_call_was_print = (!strcmp(op, "print"));

        return wrap->func(args);
    }

    /* ---------- NORMAL FUNCTION CALL ---------- */

    fn_val = env_seeker(op);
    if (!fn_val || fn_val->type != TYPE_FUNCTION || !fn_val->data)
        return alloc_value(TYPE_ERROR, "Unknown operator");

    args = alloc_list();
    if (!args)
        return alloc_value(TYPE_ERROR, "out of memory");

    while (arg) {
        Value *ev = evaluate(arg->value);

        /* CHYBA ARGUMENTU */
        if (ev->type == TYPE_ERROR)
            return ev;

        /* NIL jako operand */
        if (is_numeric_operator(op) && is_nil(ev))
            return alloc_value(TYPE_ERROR, "NIL is not a number");

        list_append(args, ev);
        arg = arg->next_node;
    }

    wrap = (Function_wrapper*)fn_val->data;

    /* netisknuti NIL z print */
    last_call_was_print = (!strcmp(op, "print"));

    return wrap->func(args);
}
