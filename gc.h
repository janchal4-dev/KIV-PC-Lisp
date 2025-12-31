#ifndef GC_H
#define GC_H

/*
 * Typ objektu registrovaneho v garbage collectoru.
 *
 * Hodnota urcuje, jakym zpusobem bude objekt uvolnen
 * pri uklidu pameti. Garbage collector podle tohoto
 * typu vi, jakou strukturu ma objekt a jake vnitrni
 * polozky je nutne korektne uvolnit.
 *
 * GC_KIND_NODE:
 *   Uzel seznamu (Node).
 *
 * GC_KIND_LIST:
 *   Struktura seznamu (List) bez vlastnich prvku.
 *
 * GC_KIND_VALUE:
 *   Hodnota interpretu (Value). V zavislosti na typu
 *   muze obsahovat dalsi alokovana data (napr. symbol).
 *
 * GC_KIND_BINDING:
 *   Vazba jmena na hodnotu v prostredi (Binding).
 *
 * GC_KIND_FUNCWRAP:
 *   Obal builtin funkce (Function_wrapper).
 *
 * GC_KIND_INT:
 *   Samostatne alokovane cele cislo.
 *
 */
typedef enum {
    GC_KIND_VALUE = 0,
    GC_KIND_LIST  = 1,
    GC_KIND_NODE  = 2,
    GC_KIND_BINDING = 3,
    GC_KIND_FUNCWRAP = 4,
    GC_KIND_INT = 5
} GCKind;


/*
 * Zivotnost objektu spravovaneho garbage collectorem.
 *
 * GC_LIFETIME_TEMP:
 *   -Docasne objekty vytvarene behem jedne evaluace.
 *   -Tyto objekty jsou uvolneny po dokonceni vyhodnoceni
 *   jednoho vyrazu (gc_free_temporaries).
 *
 * GC_LIFETIME_PERSISTENT:
 *   -Trvale objekty, ktere musi prezit cely beh programu
 *   globalni prostredi, builtin funkce a taky promenne (mohou se vypiovat v interaktivnim modu na dalsim radku)
 */
typedef enum {
    GC_LIFETIME_TEMP,
    GC_LIFETIME_PERSISTENT
} GCLifetime;


/*
 * Zaznam jednoho objektu registrovaneho v garbage collectoru.
 *
 * ptr      - ukazatel na skutecne alokovany objekt
 * kind     - typ objektu (Node, Value, List, Binding, ...)
 * lifetime - zivotnost objektu (docasna / persistentni)
 * next     - dalsi zaznam ve spojovem seznamu
 *
 * Garbage collector je implementovan jako jednoduchy
 * registr objektu, nikoliv plnohodnotny mark-and-sweep GC.
 */

typedef struct GCObject {
    void *ptr;
    int kind;
    /*int marked;*/
    GCLifetime lifetime;
    struct GCObject *next;
} GCObject;


/*
 * Registrace docasneho objektu.
 *
 * - k uvolneni dojde po dokonceni jedne evaluace vyrazu.
 */
void gc_register(void *ptr, GCKind kind);


/*
 * Registrace trvaleho objektu.
 *
 * - k uvolneni dojde po dokonceni behu celeho porgramu
 */
void gc_register_persistent(void *ptr, GCKind kind);


/*
 * Uvolneni vsech objektu spravovanych garbage collectorem.
 *
 * - Funkce je volana tesne pred ukoncenim programu a slouzi k uplnemu uklidu pameti.
 */
void gc_free_everything(void);


/*
 * Uvolneni vsech docasnych objektu.
 *
 * - Funkce prochazi seznam registrovanych objektua odstrani ty, ktere byly oznaceny jako docasne.
 * - Persistentni objekty zustavaji zachovany.
 * - Tento mechanizmus simuluje chovani jednoduchy generacni pameti.
 */
void gc_free_temporaries(void);

#endif
