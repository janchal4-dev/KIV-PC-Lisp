#include <stdlib.h>
#include <string.h>
#include "environment.h"
#include "list.h"
#include "lisp.h"
#include "functions.h"
#include "gc.h"

/* registrace vestavene funkce do globalniho prostredi */
void env_add_builtin(char *name, BuiltinFn fn) {
    Value *v;
    Function_wrapper *wrap;

    wrap = (Function_wrapper*)malloc(sizeof(Function_wrapper));
    wrap->func = fn;

    /* garbage collector - registrace */
    gc_register_persistent(wrap, GC_KIND_FUNCWRAP);
    v = alloc_value_persistent(TYPE_FUNCTION, wrap);
    env_set(name, v);
}


List *global_env = NULL;

/*
 * Inicializace globalniho prostredi
 *
 * - vytvori prazdny seznam binding
 * - zaregistruje prostredi v garbage collectoru
 * - zaregistruje vsechny vestavene funkce jazyka
 *
 * - volana jednou pri startu interpreteru
 */

void env_init() {
    /* tvrala alokace */
    global_env = alloc_list_persistent();

    env_add_builtin("+", builtin_sum);
    env_add_builtin("-", builtin_sub);
    env_add_builtin("*", builtin_mul);
    env_add_builtin("/", builtin_dev);
    env_add_builtin("INC", builtin_inc);
    env_add_builtin("DEC", builtin_dec);
    env_add_builtin("=", builtin_eq);
    env_add_builtin("/=", builtin_not_eq);
    env_add_builtin("<", builtin_next_greater);
    env_add_builtin(">", builtin_next_smaller);
    env_add_builtin("<=", builtin_next_equal_or_greater);
    env_add_builtin(">=", builtin_next_equal_or_smaller);
    env_add_builtin("MAX", builtin_max_val);
    env_add_builtin("MIN", builtin_min_val);
    env_add_builtin("SET", builtin_set);
    env_add_builtin("LIST", builtin_list);
    env_add_builtin("ATOM", builtin_atom);
    env_add_builtin("CAR", builtin_car);
    env_add_builtin("NTH", builtin_nth);
    env_add_builtin("CDR", builtin_cdr);
    env_add_builtin("LENGTH", builtin_length);
    env_add_builtin("BRK", builtin_brk);
    env_add_builtin("PRINT", builtin_print);


    env_set("if", alloc_value(TYPE_FUNCTION, NULL));
}

/* vyhledani hodnoty promenne */
Value* env_seeker(char *name) {
    Node *node = global_env->first_node;

    while (node) {
        Value *value = node->value;

        if (value->type == TYPE_BINDING) {
            Binding *binded = (Binding*)value->data;

            if (strcmp(binded->name, name) == 0) {
                /*kdyz najdeme vratime*/
                return binded->value;
            }
        }
        node = node->next_node;
    }

    return alloc_value(TYPE_ERROR, "Undefined variable");
}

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
Value *clone_value_persistent(Value *src) {
    if (!src) return NULL;

    switch (src->type) {
        case TYPE_INTEGER:
            return alloc_value_persistent(
                TYPE_INTEGER,
                allocate_integer_persistent(*(int*)src->data)
            );

        case TYPE_SYMBOL:
            return alloc_value_persistent(
                TYPE_SYMBOL,
                my_strdup(src->data)
            );

        case TYPE_LIST: {
            List *old = src->data;
            List *new = alloc_list_persistent();

            Node *n = old->first_node;
            while (n) {
                list_append(new, clone_value_persistent(n->value));
                n = n->next_node;
            }
            return alloc_value_persistent(TYPE_LIST, new);
        }

        default:
            return alloc_value_persistent(src->type, src->data);
    }
}

/* nastaveni nebo prepsani promenne v globalnim prostredi  */
void env_set(char *name, Value *new_value)
{
    Node *node;
    Binding *b;
    Value *stored;

    /* ulozeni trvale kopie */
    stored = clone_value_persistent(new_value);

    node = global_env->first_node;

    /* pokud proměnná existuje, přepíšeme ji */
    while (node) {
        Value *v = node->value;

        if (v->type == TYPE_BINDING) {
            b = (Binding*)v->data;

            if (strcmp(b->name, name) == 0) {
                b->value = stored;
                return;
            }
        }
        node = node->next_node;
    }

    /* jinak vytvori novy binding */
    b = malloc(sizeof(Binding));
    b->name = my_strdup(name);
    b->value = stored;

    gc_register_persistent(b, GC_KIND_BINDING);

    list_append(
        global_env,
        alloc_value_persistent(TYPE_BINDING, b)
    );
}
