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
Value* env_seeker(char *name);

/* Nastaveni / prepsani hodnoty promenne */
void env_set(char *name, Value *val);


void env_add_builtin(char *name, BuiltinFn fn);

Value* copy_value(Value *v);

Value* evaluate_symbol(Value *value);

void env_free();

#endif
