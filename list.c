#include <stdlib.h>

#include "list.h"
#include "lisp.h"

List *alloc_list() {
    List *new_list = malloc(sizeof(List));
    new_list->len = 0;
    new_list->first_node = NULL;
    new_list->last_node = NULL;
    return new_list;
}

void list_append(List *lst, Value *v) {
    Node *n = malloc(sizeof(Node));
    n->value = v;
    n->next_node = NULL;

    if (lst->last_node)
        lst->last_node->next_node = n;
    else
        lst->first_node = n;

    lst->last_node = n;
    lst->len++;
}
