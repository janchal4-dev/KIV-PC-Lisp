#include <stdlib.h>
#include <string.h>
#include "lisp.h"
#include "list.h"
#include "gc.h"
#include "stdio.h"

/*
 * Alokace docasne hodnoty interpretu.
 *
 * Funkce vytvori strukturu Value, ktera je:
 *  - platna pouze po dobu jednoho evaluacniho kroku
 *  - automaticky uvolnena volanim gc_free_temporaries()
 *
 * Pouziva se pro mezivysledky vyhodnoceni vyrazu,
 * ktere nemusi prezit konec aktualni evaluace.
 */
Value *alloc_value(Value_type type, void *data) {
    Value *v;

    v = (Value *)malloc(sizeof(Value));
    if (!v) {
        return NULL;
    }

    v->type = type;
    v->data = data;

    /* zaregistrujeme Value do GC */
    gc_register(v, GC_KIND_VALUE);

    return v;
}


/*
 * Alokace persistentni hodnoty interpretu.
 *
 * Tato funkce se pouziva pro hodnoty, ktere musi
 * prezit cely beh programu, napriklad:
 *  - hodnoty ulozene v prostredi
 *  - builtin funkce
 *
 * Pri selhani alokace je program okamzite ukoncen,
 * protoze dalsi beh by vedl k nekonzistentnimu stavu.
 */
Value *alloc_value_persistent(Value_type type, void *data) {
    Value *v;

    v = (Value *)malloc(sizeof(Value));
    if (!v) {
        /*return NULL;*/
        fprintf(stderr, "Error: Out of memory\n");
        gc_free_everything();
        exit(ERR_OUT_OF_MEMORY);
    }

    v->type = type;
    v->data = data;
    /* zaregistrujeme Value do GC */
    gc_register_persistent(v, GC_KIND_VALUE);
    return v;
}


/*
 * Alokace celeho cisla spravovaneho GC.
 *
 * Hodnota je alokovana samostatne a zaregistrovana
 * v garbage collectoru.
 *
 * Varianta allocate_integer vytvari docasnou hodnotu,
 * ktera je uvolnena po dokonceni evaluace.
 */
int *allocate_integer(int n)
{
    int *p;

    p = (int *)malloc(sizeof(int));
    if (p == NULL) {
        /*return NULL;*/
        fprintf(stderr, "Error: Out of memory\n");
        gc_free_everything();
        exit(ERR_OUT_OF_MEMORY);
    }

    *p = n;

    /* zaregistrujeme i int */
    gc_register(p, GC_KIND_INT);

    return p;
}


/*
 * Alokace persistentniho celeho cisla.
 *
 * Pouziva se pri ukladani hodnot do prostredi,
 * aby nebyly odstraneny pri cisteni docasne pameti.
 */
int *allocate_integer_persistent(int n)
{
    int *p;

    p = (int *)malloc(sizeof(int));
    if (p == NULL) {
        /*return NULL;*/
        fprintf(stderr, "Error: Out of memory\n");
        gc_free_everything();
        exit(ERR_OUT_OF_MEMORY);
    }

    *p = n;

    /* zaregistrujeme i int */
    gc_register_persistent(p, GC_KIND_INT);

    return p;
}


/*
 * Odstraneni QUOTE obalu z vyrazu.
 *
 * Pokud je hodnota ve tvaru: (QUOTE x)
 *      funkce vrati primo hodnotu x.
 *
 * Pokud hodnota QUOTE neobsahuje,
 *      vrati se puvodni hodnota beze zmeny.
 *
 * Funkce je pouzivana pro jednotne zpracovani
 * symbolu a citovanych vyrazu.
 */
Value *unwrap_quote_any(Value *v){
    List *lst;
    Node *n, *p;

    if (!v) return NULL;

    if (v->type != TYPE_LIST)
        return v;

    lst = (List*)v->data;

    if (lst->len != 2)
        return v;

    n = lst->first_node;
    p = n->next_node;

    if (!n || !p)
        return v;

    if (n->value->type == TYPE_SYMBOL &&
        strcmp((char*)n->value->data, "QUOTE") == 0)
    {
        return p->value;
    }

    return v;
}


/*
 * Vlastni implementace strdup.
 *
 * Alokuje novy retezec a zkopiruje obsah vstupu.
 * Pouziva se pro vytvareni symbolu a chybovych
 * hlasek bez sdileni pameti.
 */
char *my_strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *out = malloc(len);
    if (!out) return NULL;
    memcpy(out, s, len);
    return out;
}
