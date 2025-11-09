#ifndef NODE_H
#define NODE_H

typedef enum {
    NODE_INT,
    NODE_SYMBOL,
    NODE_LIST
} NodeType;

typedef struct Node {
    NodeType type;
    union {
        long number;
        char *symbol;
        struct NodeList *list;
    };
} Node;

typedef struct NodeList {
    struct Node *node;
    struct NodeList *next;
} NodeList;

#endif
