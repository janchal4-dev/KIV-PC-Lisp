#include <stdlib.h>
#include <string.h>
#include "lisp.h"
#include "list.h"
#include "gc.h"
#include "stdio.h"

/* alokace docasna - jen pro jeden pruchod*/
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
/* alokace trvala - uvolneni az na konci behu programu */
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

int *allocate_integer00(int n) {
    int *p = malloc(sizeof(int));
    if (!p) {
        /*return NULL;*/
        fprintf(stderr, "Error: Out of memory\n");
        gc_free_everything();
        exit(ERR_OUT_OF_MEMORY);
    }
    *p = n;
    return p;
}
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


/* pokud dostanu symbol nebo (quote symbol) tak vratim vnitrek */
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

/* kopirovac stringu do nove alokovane pameti*/
char *my_strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *out = malloc(len);
    if (!out) return NULL;
    memcpy(out, s, len);
    return out;
}
