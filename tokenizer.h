#ifndef TOKENIZER_H
#define TOKENIZER_H


/*
 * Funkce tokenize:
 *
 * - Vraci bud
 *   - platne pole tokenu (char **),
 *   - nebo NULL v pripade chyby
 *
 * - Parametr *error slouzi k predani chyboveho kodu pro main v pripade vraceni NULL
 */
char **tokenize(const char *input, int *count, int *error);


/* uvolneni alokovanych tokenu kdyz uz nejsou potreba */
void free_tokens(char **tokens, int count);

#endif
