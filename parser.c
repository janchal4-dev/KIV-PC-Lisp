#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include <stdio.h>
#include <ctype.h>

Node *newNode(NodeType type) {
    Node *n = malloc(sizeof(Node));
    n->type = type;
    return n;
}

NodeList *prepend(Node *node, NodeList *list) {
    NodeList *nl = malloc(sizeof(NodeList));
    nl->node = node;
    nl->next = list;
    return nl;
}

Node *parse(char **tokens, int *pos, int count) {
    if (*pos >= count) return NULL;

    char *tok = tokens[*pos];

    // atom číslo
    if (isdigit(tok[0]) || (tok[0] == '-' && isdigit(tok[1]))) {
        Node *n = newNode(NODE_INT);
        n->number = strtol(tok, NULL, 10);
        (*pos)++;
        return n;
    }

    // atom symbol
    if (tok[0] != '(') {
        Node *n = newNode(NODE_SYMBOL);
        n->symbol = tok;
        (*pos)++;
        return n;
    }

    // seznam
    (*pos)++; // přeskoč "("
    Node *n = newNode(NODE_LIST);
    n->list = NULL;

    while (*pos < count && strcmp(tokens[*pos], ")") != 0) {
        n->list = prepend(parse(tokens, pos, count), n->list);
    }

    (*pos)++; // přeskoč ")"
    return n;
}
