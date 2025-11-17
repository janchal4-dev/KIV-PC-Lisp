#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "lisp.h"
/* scitani + */
Value* builtin_sum(List *args);
/* odecitani - */
Value* builtin_sub(List *args);
/* nasobeni * */
Value* builtin_mul(List *args);


/* prirazeni do pormenne */
Value* builtin_set(List *args);

#endif
