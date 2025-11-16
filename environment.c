#include <stdlib.h>
#include <string.h>
#include "environment.h"
#include "list.h"
#include "lisp.h"

List *global_env = NULL;

/* inicializace */

void env_init() {
    global_env = alloc_list();
}

/* ------------------ LOOKUP VARIABLE ------------------ */

Value* env_lookup(char *name) {
    Node *n = global_env->first_node;

    while (n) {
        Value *v = n->value;

        if (v->type == TYPE_BINDING) {
            Binding *b = (Binding*)v->data;

            if (strcmp(b->name, name) == 0) {
                return b->value;
            }
        }
        n = n->next_node;
    }

    return alloc_value(TYPE_ERROR, "Undefined variable");
}

/* ------------------ SET VARIABLE ------------------ */

void env_set(char *name, Value *val) {
    Node *n = global_env->first_node;

    /* Když už existuje — přepiš */
    while (n) {
        Value *v = n->value;

        if (v->type == TYPE_BINDING) {
            Binding *b = (Binding*)v->data;

            if (strcmp(b->name, name) == 0) {
                b->value = val;
                return;
            }
        }
        n = n->next_node;
    }

    /* Jinak vytvoř NOVÝ binding */

    Binding *b = malloc(sizeof(Binding));
    b->name = strdup(name);
    b->value = val;

    list_append(global_env, alloc_value(TYPE_BINDING, b));
}
