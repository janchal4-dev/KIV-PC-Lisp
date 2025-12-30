#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "lisp.h"
/* scitani + */
Value* builtin_sum(List *args);
/* odecitani - */
Value* builtin_sub(List *args);
/* nasobeni * */
Value* builtin_mul(List *args);
/* deleni */
Value* builtin_dev(List *args);
/* inkrementace */
Value* builtin_inc(List *args);
/* dekrementace */
Value* builtin_dec(List *args);
/* prirazeni do pormenne */
Value* builtin_set(List *args);
/* porovnani na shodu */
Value* builtin_eq(List *args);
/* porovnani na neshodu */
Value* builtin_not_eq(List *args);
/* porovnani mensi nez*/
Value* builtin_next_greater(List *args);
/* porovnani vetsi nez*/
Value* builtin_next_smaller(List *args);
/* porovnani dalsi vetsi roven */
Value* builtin_next_equal_or_greater(List *args);
/* porovnani dalsi mensi roven */
Value* builtin_next_equal_or_smaller(List *args);
/* vraceni maximalni hodnoty sekvence */
Value* builtin_max_val(List *args);
/* vraceni minimalni hodnoty sekvence */
Value* builtin_min_val(List *args);
/* quote - nevyhodnoceni vyrazu */
Value *builtin_quote_copy(Value *v);
/* list - */
Value* builtin_list(List *args);
/* atomicita - kdyz je argument cokoliv jineho nez seznam vrati T */
Value* builtin_atom(List *args);
/* vraceni prvniho prvku seznamu */
Value* builtin_car(List *args);
/* vraceni n-teho prvku seznamu */
Value* builtin_nth(List *args);
/*  vraceni seznamu bez prvniho prvku */
Value* builtin_cdr(List *args);
/* vraceni delky seznamu */
Value* builtin_length(List *args);
/*  break - preruseni cyklu */
Value* builtin_brk(List *args);
/* cyklus while */
Value* builtin_while(List *args);
/* vypis hodnot */
Value* builtin_print(List *args);

/* vypis hodnot pri -v modu*/
void print_value(Value *v);
/* -v mod - zaply */
extern int v_mode_on;

#endif

