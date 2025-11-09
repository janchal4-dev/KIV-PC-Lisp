#ifndef ENV_H
#define ENV_H

#include "node.h"

void env_set(char *name, Node *value);
Node *env_get(char *name);

#endif
