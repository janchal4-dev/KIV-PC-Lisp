#include <stdlib.h>
#include <string.h>
#include "lisp.h"
#include "list.h"

Value *alloc_value(Value_type type, void *data) {
    Value *v = malloc(sizeof(Value));
    if (!v) {
        return NULL;
    }

    v->type = type;
    v->data = data;
    return v;
}

int *allocate_integer(int n) {
    int *p = malloc(sizeof(int));
    if (!p) {
        return NULL;
    }
    *p = n;
    return p;
}
