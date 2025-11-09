#include <stdlib.h>
#include <string.h>
#include "env.h"

typedef struct Var {
    char *name;
    Node *value;
    struct Var *next;
} Var;

static Var *env = NULL;

void env_set(char *name, Node *value) {
    Var *v = env;
    while (v) {
        if (strcmp(v->name, name) == 0) {
            v->value = value;
            return;
        }
        v = v->next;
    }

    Var *newVar = malloc(sizeof(Var));
    newVar->name = name;
    newVar->value = value;
    newVar->next = env;
    env = newVar;
}

Node *env_get(char *name) {
    Var *v = env;
    while (v) {
        if (strcmp(v->name, name) == 0)
            return v->value;
        v = v->next;
    }
    return NULL;
}
