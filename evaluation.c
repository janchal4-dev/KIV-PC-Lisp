#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "evaluation.h"
#include "environment.h"
#include "lisp.h"
#include "functions.h"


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

    if (!first)
        return alloc_value(TYPE_ERROR, "Empty list");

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
    if (!strcmp(op, "list")) {
        List *new = alloc_list();
        if (!new)
            return alloc_value(TYPE_ERROR, "list: out of memory");

        while (arg) {
            list_append(new, builtin_quote_copy(arg->value));
            arg = arg->next_node;
        }

        return alloc_value(TYPE_LIST, new);
    }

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

        if (cond->type == TYPE_SYMBOL && !strcmp(cond->data, "T"))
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
    return wrap->func(args);
}


Value* evaluate2(Value *value){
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

        char *name = (char*)value->data;
        /* vestavene logicke konstanty */
        if (strcmp(name, "T") == 0 || strcmp(name, "NIL") == 0) {
            /* printf("wdojwdo"); */
            return value;   /* vrať přímo T / NIL, nehledat v env */
        }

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

        /* osetreni if */
        if (strcmp(op_name, "if") == 0 ) {
            int cond_true;
            Value *cond;

            if (!arg)
                return alloc_value(TYPE_ERROR, "if: missing condition");

            /* vyhodnoceni podminky  */
            cond = evaluate(arg->value);

            /* treue vetev */
            arg = arg->next_node;
            if (!arg)
                return alloc_value(TYPE_ERROR, "if: missing true-branch");

            /* TRUE ? */
            cond_true = 0;

            if (cond->type == TYPE_SYMBOL && strcmp((char*)cond->data, "T") == 0)
            {
                cond_true = 1;
            }

            /* kdyz true -> evaluje 3. parametd */
            if (cond_true) {
                return evaluate(arg->value);
            }

            /* kdyz false */
            arg = arg->next_node;
            /* kdyz neni vetev false -> vrati NIL */
            if (!arg) {
                return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
            }

            /* 4) evaluuj else větev */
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

            return builtin_while(args_while);
        }

        /* osetreni set – předáváme NEVYHODNOCENÉ argumenty */
        if (strcmp(op_name, "set") == 0) {
            List *args_set = alloc_list();
            Node *tmp = first->next_node;

            while (tmp) {
                list_append(args_set, tmp->value);  /* raw AST Value* */
                tmp = tmp->next_node;
            }

            return builtin_set(args_set);
        }





        /*
         NORMALNI METODA VYHODNOCOVANI
         */

        /* vyhledani fce v env */
        fn_val = env_seeker(op_name);
        if (!fn_val || fn_val->type != TYPE_FUNCTION || fn_val->data == NULL) {
            return alloc_value(TYPE_ERROR, "Unknown operator");
        }

        /* osetreni  inc dec */
        if (strcmp(op_name, "inc") == 0 || strcmp(op_name, "dec") == 0){
            /* kontrola minimálne dvou argumentu */
            if (!arg) {
                return alloc_value(TYPE_ERROR, "Missing Var name");
            }

            /* první argument: symbol nebo (quote symbol) */
            Value *name_val = unwrap_quote_any(arg->value);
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
