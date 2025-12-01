#ifndef TOKENIZER_H
#define TOKENIZER_H

char **tokenize(const char *input, int *count);
void freeTokens(char **tokens, int count);

#endif
