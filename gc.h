#ifndef GC_H
#define GC_H

#include "lisp.h"
#include "list.h"

/* co bude garbage collector sledovat */
typedef enum {
    GC_KIND_VALUE = 0,
    GC_KIND_LIST  = 1,
    GC_KIND_NODE  = 2,
    GC_KIND_BINDING = 3,
    GC_KIND_FUNCWRAP = 4,
    GC_KIND_INT = 5,
} GCKind;


/* registrace nove alokovaneho objektu */
void gc_register(void *ptr, GCKind kind);
void gc_register_persistent(void *ptr, GCKind kind);

/* zatím jen deklarace – implementaci doděláme v dalších krocích */
void gc_set_global_env(List *env);
void gc_collect(Value *root);
void gc_shutdown(void);


void gc_free_everything(void);
void gc_free_temporaries(void);

#endif
