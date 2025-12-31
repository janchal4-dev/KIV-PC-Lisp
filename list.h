#ifndef LIST_H
#define LIST_H

#include "lisp.h"


/*
 * Alokace docasneho seznamu.
 *
 * Seznam je urcen pro mezivysledky evaluace
 * a bude uvolnen volanim gc_free_temporaries().
 *
 * Uzly (Node) pridavane do tohoto seznamu
 * jsou take registrovany jako docasne objekty.
 */
List *alloc_list();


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
List *alloc_list_persistent();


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
void list_append(List *lst, Value *v);
#endif
