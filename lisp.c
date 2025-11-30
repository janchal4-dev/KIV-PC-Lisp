#include <stdlib.h>
#include <string.h>
#include "lisp.h"
#include "environment.h"

Value *alloc_value(Value_type type, void *data) {
    Value *v = malloc(sizeof(Value));
    if (!v) {
        return NULL;
    }

    v->type = type;
    v->data = data;
    v->owned = 1;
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
        strcmp((char*)n->value->data, "quote") == 0)
    {
        return p->value;
    }

    return v;
}

/* kopirovani stringu do nove alokovane pameti*/
char *my_strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *out = malloc(len);
    if (!out) return NULL;
    memcpy(out, s, len);
    return out;
}

/*
 UVOLNOVANI PAMETI
*/
/* prototypy funkci */
void free_value(Value *v);
void free_list_deep(List *lst);

/* uvolneni listu */
/* uvolnuje jen Node */
void free_list_shallow(List *lst) {
    if (!lst) return;
    Node *cur = lst->first_node;
    while (cur) {
        Node *next = cur->next_node;
        free(cur);
        cur = next;
    }
    free(lst);
}
/* uvolnuje kompletni Value */
void free_list_deep(List *lst) {
    if (!lst) return;
    Node *cur = lst->first_node;
    while (cur) {
        Node *next = cur->next_node;
        free_value(cur->value);
        free(cur);
        cur = next;
    }
    free(lst);
}



/* rozhodovani o typu */
void free_value2(Value *v) {
    if (!v) return;


    switch (v->type) {
        case TYPE_INTEGER:
        case TYPE_SYMBOL:
        case TYPE_ERROR:
            free(v->data);
            break;


        case TYPE_LIST:
            free_list_deep((List*)v->data);
            break;

        case TYPE_FUNCTION:
            /* uvolni obalovaci strukturu */
            free(v->data);
            break;

        case TYPE_BRK:
            /* podle implementace */
            break;

        case TYPE_BINDING: {
            Binding *b = (Binding*)v->data;
            free(b->name);
            free(b);
            break;
        }


        default:
            break;
    }
    free(v);
}



void free_value(Value *v) {
    if (!v) return;

    switch (v->type) {
        case TYPE_INTEGER:
        case TYPE_SYMBOL:
        case TYPE_ERROR:
            /* data je mallocovana (allocate_integer, my_strdup) */
            free(v->data);
            break;

        case TYPE_LIST:
            /* rekurzivne zlikviduje vnoreny seznam */
            free_list_deep((List*)v->data);
            break;

        case TYPE_FUNCTION:
        case TYPE_BRK:
        case TYPE_BINDING:
            /* tyhle typy NEPATRI k AST z parseru
               – jsou pouzivane v environmentu,
               env_free je vyresi pozdeji.
               Tady na ne nesahame (ani na data, ani na v->data). */
            break;

        default:
            break;
    }

    /* uvolnime samotnou Value strukturu */
    free(v);
}


void free_tokens(char **tokens, int count) {
    int i;
    for (i = 0; i < count; i++)
        free(tokens[i]);

    free(tokens);
}

void free_binding(Binding *b) {
    if (!b) return;
    free(b->name);
    free_value(b->value);
    free(b);
}
