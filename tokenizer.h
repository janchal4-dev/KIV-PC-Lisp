#ifndef TOKENIZER_H
#define TOKENIZER_H

/* funkce tokenizace */
char **tokenize(const char *input, int *count, int *error);
/* uvolneni alokovanych tokenu kdyz uz nejsou potreba */
void free_tokens(char **tokens, int count);

#endif
