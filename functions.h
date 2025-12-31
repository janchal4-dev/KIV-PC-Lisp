#ifndef FUNCTIONS_H
#define FUNCTIONS_H

#include "lisp.h"

/* Aritmeticke operatory.
 *
 * Tyto funkce predstavuji verejne rozhrani
 * vestavenych aritmetickych operaci jazyka.
 *
 * Vlastni implementace je sdilena v internich
 * "base" funkcich, aby se predeslo duplicitam
 * kodu a zajistila jednotna kontrola argumentu.
 */

/* scitani + */
Value* builtin_sum(List *args);
/* odecitani - */
Value* builtin_sub(List *args);
/* nasobeni * */
Value* builtin_mul(List *args);
/* deleni */
Value* builtin_dev(List *args);


/* Inkrementace
 *
 * - zvysije hodnotu promenne
 * - vraci novou hodnotu promenne nebo TYPE_ERROR
 */
Value* builtin_inc(List *args);


/* Dekrementace
 *
 * - snizuje hodnotu promenne
 * - vraci novou hodnotu promenne nebo TYPE_ERROR
 */
Value* builtin_dec(List *args);


/*
 * Ulozeni do promenne
 * -podporuje prirazeni do promenne nebo seznamu
 * -vraci pridanou hodnotu nebo TYPE_ERROR pri chybe
 */
Value* builtin_set(List *args);

/* Operatory porovnani.
 *
 * Tyto funkce jsou tenke obaly nad sdilenymi
 * internimi implementacemi porovnavani sekvenci.
 *
 * Vraci symbol "T" nebo "NIL",
 * pripadne TYPE_ERROR pri chybe argumentu.
 */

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


/* Operatory MIN a MAX.
 *
 * Verejne rozhrani nad sdilenou implementaci,
 * ktera prochazi celou sekvenci argumentu
 * a vraci minimalni nebo maximalni hodnotu.
 */

/* vraceni maximalni hodnoty sekvence */
Value* builtin_max_val(List *args);
/* vraceni minimalni hodnoty sekvence */
Value* builtin_min_val(List *args);


/* QUOTE.
 *
 * Verejne rozhrani pro vytvoreni kopie vyrazu
 * bez jeho vyhodnoceni.
 *
 * Funkce provadi hlubokou kopii struktury
 * a slouzi jak pro QUOTE, tak pro manipulaci
 * se seznamy.
 */
Value *builtin_quote_copy(Value *v);


/* List
 *
 * -vytvari list z argumentu
 * -vrati bud list nebo TYPE_ERROR
 */
Value* builtin_list(List *args);


/* Atomicita
 *
 * -kdyz je argument cokoliv jineho nez seznam vrati T, jinak NIL
 * -pri chybe vrati TYPE_ERROR
 */
Value* builtin_atom(List *args);


/* Vraceni prvku seznamu
 *
 * -vraci prvni prvek seznamu nebo TYPE_ERROR
 */
Value* builtin_car(List *args);


/* Vraceni n-teho prvku seznamu
 *
 * -vraci n-ty prvek seznamu nebo TYPE_ERROR
 */
Value* builtin_nth(List *args);

/* *Vraceni seznamu bez prvniho prvku
 *
 * -vraci seznam bez prvniho prvku nebo TYPE_ERROR
 */
Value* builtin_cdr(List *args);


/* Vraceni delky seznamu
 *
 * -vraci delku seznamu nebo TYPE_ERROR
 */
Value* builtin_length(List *args);


/*
 * BREAK.
 *
 * -Pouziva se uvnitr WHILE k okamzitemu ukonceni cyklu.
 */
Value* builtin_brk(List *args);


/* Cyklus WHILE
 *
 * Chovani:
 *  - vyhodnocuje podminku pred kazdou iteraci
 *  - vykonava telo cyklu dokud je podminka T
 *  - okamzite ukoncen BREAK
 *
 * Vraci:
 *  - hodnotu posledniho vykonaneho vyrazu
 *  - NIL bez alespon jednoho pruchodu
 *  - TYPE_ERROR pri chybe
 */
Value* builtin_while(List *args);


/*
 * Vypis hodnot
 *
 * -vytiskne hodnotu a vrati NIL
 */
Value* builtin_print(List *args);


/*
 * Rekurzivni vypis hodnoty interpretu.
 *
 * Pouziva se predevsim ve verbose (-v) modu
 * pro prehledne zobrazeni struktury hodnot.
 *
 */
void print_value(Value *v);


/*
 * Globalni prepinac verbose modu (-v).
 *
 * Pokud je zapnut, interpreter vypisuje
 * mezivysledky evaluace (napr. ve WHILE).
 */
extern int v_mode_on;

#endif

