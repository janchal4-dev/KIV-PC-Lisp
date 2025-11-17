#ifndef LISP_H
#define LISP_H

typedef enum {
    TYPE_INTEGER,   /* 0 */
    TYPE_SYMBOL,    /* 1 */
    TYPE_LIST,      /* 2 */
    TYPE_FUNCTION,  /* 3 */
    TYPE_BINDING,   /* 4 */
    TYPE_ERROR      /* 5 */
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
} List;

/* funkce pro alokaci */
Value *alloc_value(Value_type type, void *data);
int *allocate_integer(int n);

/* typ pro vsechny funkce*/
typedef Value* (*BuiltinFn)(List*);


#endif


