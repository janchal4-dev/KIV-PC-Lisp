#include <stdlib.h>
#include "gc.h"
#include "lisp.h"
#include "list.h"

/* záznam o jednom sledovaném objektu */
typedef struct GCObject {
    void *ptr;
    int kind;
    int marked;
    struct GCObject *next;
} GCObject;

/* jednosměrný seznam všech registrovaných objektů */
static GCObject *gc_objects = NULL;

/* případně si uložíme ukazatel na globální environment
   (zatím nepoužito, využijeme později v mark fázi) */
static List *gc_global_env = NULL;

void gc_register(void *ptr, GCKind kind)
{
    GCObject *obj;

    if (ptr == NULL) {
        return;
    }

    obj = (GCObject *)malloc(sizeof(GCObject));
    if (obj == NULL) {
        /* když dojde paměť v GC metadatech, program už stejně moc nepřežije;
           zatím jen tichý fail */
        return;
    }

    obj->ptr = ptr;
    obj->kind = (int)kind;
    obj->marked = 0;

    /* vložíme na začátek seznamu */
    obj->next = gc_objects;
    gc_objects = obj;
}

void gc_set_global_env(List *env)
{
    gc_global_env = env;
}

/* Zatím prázdné – doděláme v dalších krocích */
void gc_collect(Value *root)
{
    (void)root;
    /* TODO: implementace mark-and-sweep v dalších krocích */
}

void gc_shutdown(void)
{
    GCObject *obj;
    GCObject *next;

    /* Zatím jen uvolníme metadata GC, ne samotné objekty.
       O skutečné uvolňování dat se postaráme později. */

    obj = gc_objects;
    while (obj != NULL) {
        next = obj->next;
        free(obj);
        obj = next;
    }

    gc_objects = NULL;
    gc_global_env = NULL;
}
