#include <stdlib.h>
#include <string.h>
#include "environment.h"
#include "list.h"
#include "lisp.h"
#include "functions.h"


/* vytvoreni Value typu FUNCTION*/
/*void env_add_builtin(char *name, Value* (*fn)(List*)) {
    Value *v = alloc_value(TYPE_FUNCTION, fn);
    env_set(name, v);
}*/
/*
typedef struct {
    Value* (*func)(List*);
} Function;


void env_add_builtin(char *name, Value* (*fn)(List*)) {
    Function *F = malloc(sizeof(Function));
    F->func = fn;

    Value *v = alloc_value(TYPE_FUNCTION, F);
    env_set(name, v);
}

/*
void env_add_builtin(char *name, BuiltinFn fn) {
    Value *v = alloc_value(TYPE_FUNCTION, (void*)fn);
    env_set(name, v);
}
*/
void env_add_builtin(char *name, BuiltinFn fn) {
    Value *v = alloc_value(TYPE_FUNCTION, (void*)fn);
    env_set(name, v);
}

List *global_env = NULL;

/* inicializace prazdneho seznamu */
void env_init() {
    global_env = alloc_list();
    env_add_builtin("+", builtin_sum);
    env_add_builtin("-", builtin_sub);
    env_add_builtin("*", builtin_mul);
    env_add_builtin("/", builtin_dev);
    env_add_builtin("inc", builtin_inc);
    env_add_builtin("dec", builtin_dec);

    env_add_builtin("set", builtin_set);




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
    Node *node = global_env->first_node;

    /* prochazeni seznamu kdyby nahodou uz existovala */
    while (node) {
        Value *value = node->value;

        if (value->type == TYPE_BINDING) {
            Binding *b = (Binding*)value->data;
            /* kdyz promenna existuje -> prepise */
            if (strcmp(b->name, name) == 0) {
                b->value = new_value;
                return;
            }
        }
        node = node->next_node;
    }

    /* vytvoreni nove promenne */
    Binding *b = malloc(sizeof(Binding));
    /*b->name = strdup(name); */
    b->name = my_strdup(name);
    b->value = new_value;

    list_append(global_env, alloc_value(TYPE_BINDING, b));
}
