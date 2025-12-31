#ifndef FILEREADER_H
#define FILEREADER_H

/*
 * Nacte vstupni soubor do jednoho pametoveho bufferu.
 *
 * - Odstranuje komentare zacinajici znakem ';'
 * - Normalizuje bile znaky na jednu mezeru
 * - Prevede vsechny znaky na uppercase
 *
 * - Buffer se alokuje dynamicky a podle potreby
 * se zvetsuje pomoci realokace.
 *
 * - Pri chybe funkce vraci chybovy kod a neuvolneny buffer neni predan.
 */
int file_reader(const char *filename, char **out_buffer);

/* Uvolni buffer alokovany funkci file_reader */
void free_buffer(char *buffer);

#endif
