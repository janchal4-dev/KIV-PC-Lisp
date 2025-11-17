#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "lisp.h"

Value* builtin_sum(List *args);

Value* builtin_set(List *args);

Value* builtin_sub(List *args);
#endif
