#ifndef EVALUATION_H
#define EVALUATION_H

#include "lisp.h"

/*
 * Hlavni evaluacni funkce interpretu.
 *
 * Funkce rekurzivne vyhodnocuje vyrazy jazyka Lisp:
 * - atomy (cisla, symboly)
 * - seznamy (funkcni volani, specialni formy)
 *
 * Evaluace normalne vola env_seeker, s vyjimkou
 * specialnich forem jako IF, WHILE, SET a QUOTE,
 * ktere ridí vlastni evaluacni strategii.
 *
 * Funkce vraci:
 * - vyslednou hodnotu vyrazu
 * - nebo hodnotu typu TYPE_ERROR pri chybe
 */
Value* evaluate(Value *value);

/*
 * Globalni priznak pouzivany pro chovani PRINT.
 *
 * -Pokud posledni vyhodnocena funkce byla PRINT, interpreter potlaci implicitni tisk hodnoty NIL.
 *
 * Tento stav je nezbytny pro interaktivni mod dle zadani
 */
extern int last_call_was_print;


#endif
