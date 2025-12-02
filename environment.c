#include <stdlib.h>
#include <string.h>
#include "environment.h"
#include "list.h"
#include "lisp.h"
#include "functions.h"
#include "gc.h"


void env_add_builtin(char *name, BuiltinFn fn) {
    Value *v;
    Function_wrapper *wrap;

    wrap = (Function_wrapper*)malloc(sizeof(Function_wrapper));
    wrap->func = fn;

    /* garbage collector - registrace */
    gc_register(wrap, GC_KIND_FUNCWRAP);

    v = alloc_value(TYPE_FUNCTION, wrap);
    env_set(name, v);
}


List *global_env = NULL;

/* inicializace prazdneho seznamu */
void env_init() {
    global_env = alloc_list();

    /* garbage collector - registrace */
    gc_set_global_env(global_env);

    env_add_builtin("+", builtin_sum);
    env_add_builtin("-", builtin_sub);
    env_add_builtin("*", builtin_mul);
    env_add_builtin("/", builtin_dev);
    env_add_builtin("inc", builtin_inc);
    env_add_builtin("dec", builtin_dec);
    env_add_builtin("=", builtin_eq);
    env_add_builtin("/=", builtin_not_eq);
    env_add_builtin("<", builtin_next_greater);
    env_add_builtin(">", builtin_next_smaller);
    env_add_builtin("<=", builtin_next_equal_or_greater);
    env_add_builtin(">=", builtin_next_equal_or_smaller);
    env_add_builtin("max", builtin_max_val);
    env_add_builtin("min", builtin_min_val);
    env_add_builtin("set", builtin_set);
    env_add_builtin("list", builtin_list);
    env_add_builtin("atom", builtin_atom);
    env_add_builtin("car", builtin_car);
    env_add_builtin("nth", builtin_nth);
    env_add_builtin("cdr", builtin_cdr);
    env_add_builtin("length", builtin_length);
    env_add_builtin("brk", builtin_brk);
    env_add_builtin("print", builtin_print);



    env_set("if", alloc_value(TYPE_FUNCTION, NULL));




}

/* vyhledani hodnoty promenne */
Value* env_seeker(char *name) {
    Node *node = global_env->first_node;

    while (node) {
        Value *value = node->value;

        if (value->type == TYPE_BINDING) {
            Binding *binded = (Binding*)value->data;

            if (strcmp(binded->name, name) == 0) {
                /*kdyz najdeme vratime*/
                return binded->value;
            }
        }
        node = node->next_node;
    }

    return alloc_value(TYPE_ERROR, "Undefined variable");
}

/* nastavi promennou */
void env_set(char *name, Value *new_value) {
    Node *node;
    Value *value;
    Binding *b;

    node = global_env->first_node;

    /* prochazeni seznamu kdyby nahodou uz existovala */
    while (node) {
        value = node->value;

        if (value->type == TYPE_BINDING) {
            b = (Binding*)value->data;
            /* kdyz promenna existuje -> prepise */
            if (strcmp(b->name, name) == 0) {
                b->value = new_value;
                return;
            }
        }
        node = node->next_node;
    }

    /* vytvoreni nove promenne */
    b = malloc(sizeof(Binding));
    /*b->name = strdup(name); */
    b->name = my_strdup(name);
    b->value = new_value;

    /* garbage collector - registrace */
    gc_register(b, GC_KIND_BINDING);

    list_append(global_env, alloc_value(TYPE_BINDING, b));
}
