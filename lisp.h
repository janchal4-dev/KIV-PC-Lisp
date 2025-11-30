#ifndef LISP_H
#define LISP_H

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
    int owned;
} Value;

typedef struct Node{
    Value *value;
    struct Node *next_node;
} Node;

typedef struct {
    int len;
    Node *first_node;
    Node *last_node;
} List;

/* funkce pro alokaci */
Value *alloc_value(Value_type type, void *data);

int *allocate_integer(int n);

/* typ pro vsechny funkce*/
typedef Value* (*BuiltinFn)(List*);

/* strukltura na zabaleni pointeru na fci - kvuli ANSI*/
typedef struct {
    BuiltinFn func;
} Function_wrapper;

/* kopirovac stringu do nove alokovane pameti*/
char *my_strdup(const char *s);

/* pokud dostanu symbol nebo (quote symbol) tak vratim vnitrek */
Value *unwrap_quote_any(Value *v);

/* konstruktor pro break */
/*Value *make_break() {
    return alloc_value(TYPE_BRK, NULL);
}*/

void free_tokens(char **tokens, int count);
void free_value(Value *v);
void free_list_deep(List *lst);
void free_list_shallow(List *lst);
#endif


