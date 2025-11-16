#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "lisp.h"
#include "list.h"

typedef struct {
    char *name;
    Value *value;
} Binding;

extern List *global_env;

/* Inicializace prostredi */
void env_init();

/* Nalezeni hodnoty promenne */
Value* env_lookup(char *name);

/* Nastaveni / prepsani hodnoty promenne */
void env_set(char *name, Value *val);

#endif
