#ifndef PARSER_H
#define PARSER_H

#include "lisp.h"

/*
 * Rekurzivni syntakticky analyzator (parser).
 *
 * Funkce prevadi sekvenci tokenu na AST (abstraktni
 * syntakticky strom) reprezentovany strukturami Value.
 *
 * Parser pracuje rekurzivne:
 *  - seznamy vytvari pri narazeni na '('
 *  - atomy prevadi na integer nebo symbol
 *  - podporuje syntakticky cukr apostrofu (')
 *
 * Parametry:
 *  - tokens : pole tokenu z tokenizeru
 *  - pos    : aktualni pozice v poli tokenu
 *  - count  : celkovy pocet tokenu
 *
 * Funkce posunuje *pos podle toho,
 * kolik tokenu spotrebuje.
 */
Value *parse_tokens(char **tokens, int *pos, int count);



#endif
