#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "lisp.h"
#include "list.h"

typedef struct {
    char *name;
    Value *value;
} Binding;

extern List *global_env;


/*
 * Inicializace globalniho prostredi
 *
 * - vytvori prazdny seznam binding
 * - zaregistruje prostredi v garbage collectoru
 * - zaregistruje vsechny vestavene funkce jazyka
 *
 * - volana jednou pri startu interpreteru
 */
void env_init();

/* nastaveni nebo prepsani promenne v globalnim prostredi  */
Value* env_seeker(char *name);

/* nastaveni / prepsani hodnoty promenne */
void env_set(char *name, Value *val);

/* registrace vestavene funkce do globalniho prostredi */
void env_add_builtin(char *name, BuiltinFn fn);

/*
 * Vytvoreni trvale kopie hodnoty.
 *
 * - Pouziva se za ucelem zabraneni smazani hodnot, ktere potrebuju prezit vice nez jeden pruchod
 *   mnohonasobne zacykleneho evaluate
 *
 * - skalarni hodnoty kopirovany primo
 * - seznamy hluboce
 * - vysledna hodnota vzdy trvala
 */
Value *clone_value_persistent(Value *src);

#endif
