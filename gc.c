#include <stdlib.h>
#include "gc.h"
#include "lisp.h"
#include "list.h"
#include "environment.h"
#include "functions.h"

typedef enum {
    GC_LIFETIME_TEMP,
    GC_LIFETIME_PERSISTENT
} GCLifetime;


/* záznam o jednom sledovaném objektu - dát do .h nakonec*/
typedef struct GCObject {
    void *ptr;
    int kind;
    /*int marked;*/
    GCLifetime lifetime;
    struct GCObject *next;
} GCObject;


/* jednosměrný seznam všech registrovaných objektů */
static GCObject *gc_objects = NULL;

/* případně si uložíme ukazatel na globální environment
   (zatím nepoužito, využijeme později v mark fázi) */
static List *gc_global_env = NULL;

void gc_register_internal(void *ptr, GCKind kind, GCLifetime lifetime)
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
    /*obj->marked = 0; */
    obj->lifetime = lifetime;
    /* vložíme na začátek seznamu */
    obj->next = gc_objects;
    gc_objects = obj;
}


void gc_register(void *ptr, GCKind kind) {
    gc_register_internal(ptr, kind, GC_LIFETIME_TEMP);
}

void gc_register_persistent(void *ptr, GCKind kind) {
    gc_register_internal(ptr, kind, GC_LIFETIME_PERSISTENT);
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


void gc_free_temporaries(void)
{
    GCObject *curr = gc_objects;
    GCObject *prev = NULL;

    while (curr) {
        GCObject *next = curr->next;

        if (curr->lifetime == GC_LIFETIME_TEMP) {
            /* uvolni samotný objekt podle kind */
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





void gc_free_everything000000(void)
{
    GCObject *curr;
    GCObject *prev;
    GCObject *next;
    Value *v;
    List *lst;
    Node *node;
    Binding *b;
    Function_wrapper *fw;
    int *ip;

    /* 1. průchod – uvolníme NODE, BINDING, FUNCWRAP */
    prev = NULL;
    curr = gc_objects;
    while (curr != NULL) {
        next = curr->next;

        if (curr->kind == GC_KIND_NODE ||
            curr->kind == GC_KIND_BINDING ||
            curr->kind == GC_KIND_FUNCWRAP) {

            if (curr->kind == GC_KIND_NODE) {
                node = (Node *)curr->ptr;
                if (node != NULL) {
                    /* node->value má vlastní GCObject – nefreeovat */
                    free(node);
                }
            } else if (curr->kind == GC_KIND_BINDING) {
                b = (Binding *)curr->ptr;
                if (b != NULL) {
                    /* name je strdupovaný řetězec */
                    free(b->name);
                    /* b->value má vlastní GCObject – nefreeovat */
                    free(b);
                }
            }else if (curr->kind == GC_KIND_FUNCWRAP) {
                fw = (Function_wrapper *)curr->ptr;
                if (fw != NULL) {
                    free(fw);
                }

            }

            if (prev == NULL) {
                gc_objects = next;
            } else {
                prev->next = next;
            }
            free(curr);
        } else {
            prev = curr;
        }

        curr = next;
    }

    /* 2. průchod – uvolníme VALUE */
    prev = NULL;
    curr = gc_objects;
    while (curr != NULL) {
        next = curr->next;

        if (curr->kind == GC_KIND_VALUE) {
            v = (Value *)curr->ptr;
            if (v != NULL) {
                /* INTEGER a LIST data se uvolní zvlášť */
                if (v->type == TYPE_SYMBOL) {
                    free(v->data);
                }
                /* TYPE_INTEGER: v->data je int*, uvolní se v GC_KIND_INT */
                /* TYPE_LIST: v->data je List*, uvolní se v GC_KIND_LIST */
                free(v);
            }

            if (prev == NULL) {
                gc_objects = next;
            } else {
                prev->next = next;
            }
            free(curr);
        } else {
            prev = curr;
        }

        curr = next;
    }

    /* 3. průchod – uvolníme LIST */
    prev = NULL;
    curr = gc_objects;
    while (curr != NULL) {
        next = curr->next;

        if (curr->kind == GC_KIND_LIST) {
            lst = (List *)curr->ptr;
            if (lst != NULL) {
                /* Nodes už jsou pryč (1. průchod) */
                free(lst);
            }

            if (prev == NULL) {
                gc_objects = next;
            } else {
                prev->next = next;
            }
            free(curr);
        } else {
            prev = curr;
        }

        curr = next;
    }

    /* 4. průchod – uvolníme INT */
    prev = NULL;
    curr = gc_objects;
    while (curr != NULL) {
        next = curr->next;

        if (curr->kind == GC_KIND_INT) {
            ip = (int *)curr->ptr;
            if (ip != NULL) {
                free(ip);
            }

            if (prev == NULL) {
                gc_objects = next;
            } else {
                prev->next = next;
            }
            free(curr);
        } else {
            prev = curr;
        }

        curr = next;
    }

    gc_objects = NULL;
    gc_global_env = NULL;
}

