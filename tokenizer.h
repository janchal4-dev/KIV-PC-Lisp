#ifndef TOKENIZER_H
#define TOKENIZER_H

char **tokenize(const char *input, int *count, int *error);
void free_tokens(char **tokens, int count);

#endif
