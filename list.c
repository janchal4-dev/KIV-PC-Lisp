#include <stdlib.h>

#include "list.h"
#include "lisp.h"
#include "gc.h"


/*
 * Alokace docasneho seznamu.
 *
 * Seznam je urcen pro mezivysledky evaluace
 * a bude uvolnen volanim gc_free_temporaries().
 *
 * Uzly (Node) pridavane do tohoto seznamu
 * jsou take registrovany jako docasne objekty.
 */
List *alloc_list() {
    List *new_list;

    new_list = (List *)malloc(sizeof(List));
    if (new_list == NULL) {
        return NULL;
    }

    new_list->len = 0;
    new_list->first_node = NULL;
    new_list->last_node = NULL;
    new_list->persistent = 0;

    /* registrace Listu do GC */
    gc_register(new_list, GC_KIND_LIST);

    return new_list;
}


/*
 * Alokace persistentniho seznamu.
 *
 * Tento typ seznamu se pouziva pro struktury,
 * ktere musi prezit cely beh programu
 * (napr. globalni prostredi nebo hodnoty ulozene v SET).
 *
 * Seznam i jeho uzly jsou registrovany
 * jako persistentni objekty v GC.
 */
List *alloc_list_persistent(void) {
    List *new_list;

    new_list = (List *)malloc(sizeof(List));
    if (new_list == NULL) {
        return NULL;
    }

    new_list->len = 0;
    new_list->first_node = NULL;
    new_list->last_node = NULL;
    new_list->persistent = 1;

    /* registrace Listu do GC */
    gc_register_persistent(new_list, GC_KIND_LIST);

    return new_list;
}


/*
 * Pridani hodnoty na konec seznamu.
 *
 * Funkce:
 *  - alokuje novy uzel (Node)
 *  - priradi mu hodnotu typu Value
 *  - vlozi jej na konec spojoveho seznamu
 *
 * Zivotnost uzlu (docasna / persistentni)
 * je odvozena od zivotnosti seznamu,
 * do ktereho je uzel vkladany.
 */
void list_append(List *lst, Value *v) {
    Node *n;

    n = (Node *)malloc(sizeof(Node));
    if (n == NULL) {
        return;
    }

    n->value = v;
    n->next_node = NULL;

    /* registrace Node do GC */
    /*gc_register(n, GC_KIND_NODE);*/
    if (lst->persistent) {
        gc_register_persistent(n, GC_KIND_NODE);
    } else {
        gc_register(n, GC_KIND_NODE);
    }

    if (lst->last_node)
        lst->last_node->next_node = n;
    else
        lst->first_node = n;

    lst->last_node = n;
    lst->len++;
}
