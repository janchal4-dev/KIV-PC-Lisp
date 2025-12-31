#include <stdlib.h>
#include "gc.h"
#include "lisp.h"
#include "list.h"
#include "environment.h"
#include "functions.h"

/* spojovy seznam registrovanych objektu */
static GCObject *gc_objects = NULL;

static List *gc_global_env = NULL;

/*
 * Interni funkce pro registraci objektu do GC.
 *
 * - Alokuje zaznam GCObject
 * - Nastavi typ objektu a jeho zivotnost
 * - Vlozi zaznam na zacatek seznamu
 */
static void gc_register_internal(void *ptr, GCKind kind, GCLifetime lifetime)
{
    GCObject *obj;

    if (ptr == NULL) {
        return;
    }

    obj = (GCObject *)malloc(sizeof(GCObject));
    /* dosla pamet*/
    if (obj == NULL) {
        return;
    }

    obj->ptr = ptr;
    obj->kind = (int)kind;
    /*obj->marked = 0; */
    obj->lifetime = lifetime;
    /* vlozeni na zacatek seznamu */
    obj->next = gc_objects;
    gc_objects = obj;
}

/*
 * Registrace docasneho objektu.
 *
 * - k uvolneni dojde po dokonceni jedne evaluace vyrazu.
 */
void gc_register(void *ptr, GCKind kind) {
    gc_register_internal(ptr, kind, GC_LIFETIME_TEMP);
}

/*
 * Registrace trvaleho objektu.
 *
 * - k uvolneni dojde po dokonceni behu celeho porgramu
 */
void gc_register_persistent(void *ptr, GCKind kind) {
    gc_register_internal(ptr, kind, GC_LIFETIME_PERSISTENT);
}


/*
 * Uvolneni skutecneho objektu podle jeho druhu.
 *
 * - Funkce rozlisuje typy objektu a provadi korektni
 * - uvolneni vnitrnich struktur (napr. jmeno bindingu,
 * data symbolu).
 *
 */
static void gc_free_object_payload(GCObject *obj)
{
    switch (obj->kind) {
        case GC_KIND_NODE:
            free((Node*)obj->ptr);
            break;

        case GC_KIND_BINDING: {
            Binding *b = obj->ptr;
            free(b->name);
            free(b);
            break;
        }

        case GC_KIND_FUNCWRAP:
            free(obj->ptr);
            break;

        case GC_KIND_VALUE: {
            Value *v = obj->ptr;
            if (v->type == TYPE_SYMBOL)
                free(v->data);
            free(v);
            break;
        }

        case GC_KIND_LIST:
            free(obj->ptr);
            break;

        case GC_KIND_INT:
            free(obj->ptr);
            break;
    }
}

/*
 * Uvolneni vsech docasnych objektu.
 *
 * - Funkce prochazi seznam registrovanych objektua odstrani ty, ktere byly oznaceny jako docasne.
 * - Persistentni objekty zustavaji zachovany.
 * - Tento mechanizmus simuluje chovani jednoduchy generacni pameti.
 */

void gc_free_temporaries(void)
{
    GCObject *curr = gc_objects;
    GCObject *prev = NULL;

    while (curr) {
        GCObject *next = curr->next;

        if (curr->lifetime == GC_LIFETIME_TEMP) {
            /* uvolni samotny objekt podle kind */
            gc_free_object_payload(curr);

            if (prev)
                prev->next = next;
            else
                gc_objects = next;

            free(curr);
        } else {
            prev = curr;
        }

        curr = next;
    }
}

/*
 * Uvolneni vsech objektu spravovanych garbage collectorem.
 *
 * - Funkce je volana tesne pred ukoncenim programu a slouzi k uplnemu uklidu pameti.
 */
void gc_free_everything(void)
{
    GCObject *curr = gc_objects;

    while (curr) {
        GCObject *next = curr->next;
        gc_free_object_payload(curr);
        free(curr);
        curr = next;
    }

    gc_objects = NULL;
    gc_global_env = NULL;
}