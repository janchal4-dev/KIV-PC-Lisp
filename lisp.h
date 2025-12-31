#ifndef LISP_H
#define LISP_H

#define ERR_NO_ERROR              0
#define ERR_INVALID_INPUT_FILE    1
#define ERR_SYNTAX_ERROR          2
#define ERR_FILE_ACCESS_FAILURE   3
#define ERR_OUT_OF_MEMORY         4


/*---------- struktury ----------*/

/*
 * Typ zakladni datove struktury interpretu.
 */
typedef enum {
    TYPE_INTEGER,   /* 0 */
    TYPE_SYMBOL,    /* 1 */
    TYPE_LIST,      /* 2 */
    TYPE_FUNCTION,  /* 3 */
    TYPE_BINDING,   /* 4 */
    TYPE_ERROR,     /* 5 */
    TYPE_BRK        /* 6 */
} Value_type;


/*
 * Zakladni datova struktura interpretu.
 */
typedef struct {
    int type;
    void *data;
} Value;


/*
 * Uzel spojoveho seznamu.
 *
 * Node je zakladni stavebni prvek seznamu (List).
 * Kazdy uzel obsahuje jednu hodnotu typu Value
 * a ukazatel na dalsi uzel v seznamu.
 */
typedef struct Node{
    Value *value;
    struct Node *next_node;
} Node;


/*
 * Reprezentace seznamu
 *
 * List je implementovan jako jednosmerne
 * spojovy seznam uzlu (Node).
 *
 * Uchovava:
 *  - ukazatel na prvni uzel
 *  - delku seznamu pro rychle dotazy (napr. LENGTH)
 */
typedef struct {
    int len;
    Node *first_node;
    Node *last_node;
    int persistent;
} List;

/* typ pro vsechny funkce*/
typedef Value* (*BuiltinFn)(List*);

/* strukltura na zabaleni pointeru na fci - kvuli ANSI
 * Wrapper umoznuje jednotne zachazeni
 * s builtin funkcemi jako s hodnotami jazyka.
 *
 * Pole `func` ukazuje na C funkci,
 * ktera implementuje chovani operatoru.
 */
typedef struct {
    BuiltinFn func;
} Function_wrapper;


/*---------- funkce pro alokaci ----------*/
/*
 * Alokace docasne hodnoty interpretu.
 *
 * Funkce vytvori strukturu Value, ktera je:
 *  - platna pouze po dobu jednoho evaluacniho kroku
 *  - automaticky uvolnena volanim gc_free_temporaries()
 *
 * Pouziva se pro mezivysledky vyhodnoceni vyrazu,
 * ktere nemusi prezit konec aktualni evaluace.
 */
Value *alloc_value(Value_type type, void *data);


/*
 * Alokace persistentni hodnoty interpretu.
 *
 * Tato funkce se pouziva pro hodnoty, ktere musi
 * prezit cely beh programu, napriklad:
 *  - hodnoty ulozene v prostredi
 *  - builtin funkce
 *
 * Pri selhani alokace je program okamzite ukoncen,
 * protoze dalsi beh by vedl k nekonzistentnimu stavu.
 */
Value *alloc_value_persistent(Value_type type, void *data);


/*
 * Alokace celeho cisla spravovaneho GC.
 *
 * Hodnota je alokovana samostatne a zaregistrovana
 * v garbage collectoru.
 *
 * Varianta allocate_integer vytvari docasnou hodnotu,
 * ktera je uvolnena po dokonceni evaluace.
 */
int *allocate_integer(int n);


/*
 * Alokace persistentniho celeho cisla.
 *
 * Pouziva se pri ukladani hodnot do prostredi,
 * aby nebyly odstraneny pri cisteni docasne pameti.
 */
int *allocate_integer_persistent(int n);


/*
 * Vlastni implementace strdup.
 *
 * Alokuje novy retezec a zkopiruje obsah vstupu.
 * Pouziva se pro vytvareni symbolu a chybovych
 * hlasek bez sdileni pameti.
 */
char *my_strdup(const char *s);


/*
 * Odstraneni QUOTE obalu z vyrazu.
 *
 * Pokud je hodnota ve tvaru: (QUOTE x)
 *      funkce vrati primo hodnotu x.
 *
 * Pokud hodnota QUOTE neobsahuje,
 *      vrati se puvodni hodnota beze zmeny.
 *
 * Funkce je pouzivana pro jednotne zpracovani
 * symbolu a citovanych vyrazu.
 */
Value *unwrap_quote_any(Value *v);


#endif


