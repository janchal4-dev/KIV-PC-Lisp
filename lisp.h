#ifndef LISP_H
#define LISP_H

#define ERR_NO_ERROR              0
#define ERR_INVALID_INPUT_FILE    1
#define ERR_SYNTAX_ERROR          2
#define ERR_FILE_ACCESS_FAILURE   3
#define ERR_OUT_OF_MEMORY         4


#include <string.h>

typedef enum {
    TYPE_INTEGER,   /* 0 */
    TYPE_SYMBOL,    /* 1 */
    TYPE_LIST,      /* 2 */
    TYPE_FUNCTION,  /* 3 */
    TYPE_BINDING,   /* 4 */
    TYPE_ERROR,     /* 5 */
    TYPE_BRK        /* 6 */
} Value_type;


typedef struct {
    int type;
    void *data;
} Value;

typedef struct Node{
    Value *value;
    struct Node *next_node;
} Node;

typedef struct {
    int len;
    Node *first_node;
    Node *last_node;
    int persistent;
} List;

/* funkce pro alokaci */
Value *alloc_value(Value_type type, void *data);
Value *alloc_value_persistent(Value_type type, void *data);


int *allocate_integer(int n);
int *allocate_integer_persistent(int n);
/* typ pro vsechny funkce*/
typedef Value* (*BuiltinFn)(List*);

/* strukltura na zabaleni pointeru na fci - kvuli ANSI*/
typedef struct {
    BuiltinFn func;
} Function_wrapper;

/* !!!!!!!!!!!!!!!  tohle vsechno musí nutně z .h to by mi Ekstein zabil */
/* kopirovac stringu do nove alokovane pameti*/
static char *my_strdup(const char *s) {
    size_t len = strlen(s) + 1;
    char *out = malloc(len);
    if (!out) return NULL;
    memcpy(out, s, len);
    return out;
}

/* pokud dostanu symbol nebo (quote symbol) tak vratim vnitrek */
Value *unwrap_quote_any(Value *v);

/* konstruktor pro break */
/*Value *make_break() {
    return alloc_value(TYPE_BRK, NULL);
}*/


#endif


