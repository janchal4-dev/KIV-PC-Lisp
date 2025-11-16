#ifndef LISP_H
#define LISP_H

typedef enum {
    TYPE_INTEGER,
    TYPE_SYMBOL,
    TYPE_LIST,
    TYPE_BINDING,
    TYPE_FUNCTION,
    TYPE_ERROR
} Value_type;



typedef struct {
    Value_type type;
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

#endif