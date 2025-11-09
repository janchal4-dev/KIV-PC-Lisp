#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eval.h"
#include "env.h"

Node *eval(Node *expr) {

    if (expr->type == NODE_INT)
        return expr;

    if (expr->type == NODE_SYMBOL)
        return env_get(expr->symbol);

    NodeList *lst = expr->list;
    Node *op = eval(lst->node);     // první prvek seznamu

    // (+ ...)
    if (strcmp(op->symbol, "+") == 0) {
        long sum = 0;
        NodeList *args = lst->next;
        while (args) {
            Node *v = eval(args->node);
            sum += v->number;
            args = args->next;
        }

        Node *res = malloc(sizeof(Node));
        res->type = NODE_INT;
        res->number = sum;
        return res;
    }

    // (set x ...)
    if (strcmp(op->symbol, "set") == 0) {
        Node *name = lst->next->node;
        Node *value = eval(lst->next->next->node);
        env_set(name->symbol, value);
        return value;
    }

    return NULL;
}
