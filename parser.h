#ifndef PARSER_H
#define PARSER_H

#include "lisp.h"
#include "list.h"

Value *parse_tokens(char **tokens, int *pos, int count);



#endif
