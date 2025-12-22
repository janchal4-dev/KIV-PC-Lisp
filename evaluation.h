#ifndef EVALUATION_H
#define EVALUATION_H

#include "lisp.h"

Value* evaluate(Value *value);

/* globalni overeni print*/
extern int last_call_was_print;


#endif
