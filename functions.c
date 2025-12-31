#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "functions.h"
#include "lisp.h"
#include "list.h"
#include "environment.h"
#include "evaluation.h"

/*
 * Globalni prepinac verbose modu (-v).
 *
 * Pokud je zapnut, interpreter vypisuje
 * mezivysledky evaluace (napr. ve WHILE).
 */
int v_mode_on = 0;


/*
 * Rekurzivni vypis hodnoty interpretu.
 *
 * Pouziva se predevsim ve verbose (-v) modu
 * pro prehledne zobrazeni struktury hodnot.
 *
 */
void print_value(Value *v) {
    Node *n;
    int first;

    /*test neprazdnosti*/
    if (!v) {
        return;
    }
    /* print podle typu */
    switch (v->type) {
        case TYPE_INTEGER:
            printf("%d", *(int*)v->data);
            break;
        case TYPE_SYMBOL:
            printf("%s", (char*)v->data);
            break;
        case TYPE_LIST: {
            List *lst = (List*)v->data;
            printf("(");
            n = lst->first_node;
            first = 1;
            while (n) {
                if (!first) printf(" ");
                print_value(n->value);
                first = 0;
                n = n->next_node;
            }
            printf(")");
            break;
        }
        case TYPE_ERROR:
            fprintf(stderr, "ERR_SYNTAX_ERROR: %s",v->data ? (char*)v->data : "<no message>");
            break;
        /* nakonec jsem se rozhodl jen pro vypis hodnot a chyb - pouzival jsem je pro lepsi orientaci ve vypisu */
        /*case TYPE_FUNCTION:
            printf("<function>");
            break;

        case TYPE_BINDING:
            printf("<binding>");
            break;

        case TYPE_BRK:
            printf("<break>");
            break;*/

        /*pro jistotu */
        default:
            break;
    }
}

/*
 * Kostra pro scitani a nasobeni
 *
 * -spolecna implementace pro + a *
 * -provadi sekvencni soucet nebo soucin vsech argumentu
 * -pri chybe vraci TYPE_ERROR
 */
static Value* sum_mul_base(List *args, int sum_choice) {
    Node *n;
    Value *v;
    const char *operator;
    char msg[64];
    int sum;

    /* rozhodnuti mezi sum a mul*/
    if (sum_choice) {
        operator = "+";
        sum = 0;
        /*printf("+ \n");*/
    } else {
        operator = "*";
        sum = 1;
        /*printf("*");*/
    }

    n = args->first_node;

    /* overeni ze pracujeme s integerem*/
    /* kontrola argumentu */
    if (args->len < 2) {
        sprintf(msg, "Error (%s): needs at least 2 arguments", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* prvni musi byt integer */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    while (n) {
        v = n->value;

        /* overeni ze pracujeme s integerem*/
        /* prvni musi byt integer */
        if (n->value->type != TYPE_INTEGER) {
            sprintf(msg, "Error (%s): non-integer", operator);
            return alloc_value(TYPE_ERROR, my_strdup(msg));
        }
        /* kdyz scitani */
        if (sum_choice) {
            sum += *(int*)v->data;
        }
        /* jinak nasobeni */
        else {
            sum *= *(int*)v->data;
        }
        /*posun */
        n = n->next_node;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(sum));
}

/*
 * Kostra pro odecitani a deleni
 *
 * -spolecna implementace pro - a /
 * -provadi sekvencni odcitani nebo podil vsech argumentu
 * -osetruje deleni 0
 * -pri chybe vraci TYPE_ERROR
 */
static Value* sub_dev_base(List *args, int sub_choice) {
    Node *n;
    Value *v;
    const char *operator;
    char msg[64];
    int result;

    /* rozhodnuti mezi sub a dev*/
    if (sub_choice) {
        operator = "-";
    } else {
        operator = "/";
    }

    n = args->first_node;

    /* kontrola argumentu */
    if (args->len < 2) {
        sprintf(msg, "Error (%s): needs at least 2 arguments", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* prvni musi byt integer */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    result = *(int*)n->value->data;
    n = n->next_node;

    /* odecitaci cyklus */
    while (n) {
        v = n->value;

        if (v->type != TYPE_INTEGER) {
            sprintf(msg, "Error (%s): non-integer", operator);
            return alloc_value(TYPE_ERROR, my_strdup(msg));
        }

        /* kdyz odecitani */
        if (sub_choice) {
            result -= *(int*)v->data;
        }
        /* jinak deleni */
        else {
            /* osetreni deleni 0 */
            if (*(int*)v->data == 0) {
                return alloc_value(TYPE_ERROR, "Error (/): division by zero");
            }
            result /= *(int*)v->data;
        }

        n = n->next_node;
    }
    return alloc_value(TYPE_INTEGER, allocate_integer(result));
}

/* scitani + */
Value* builtin_sum(List *args) {
    return sum_mul_base(args,1);
}

/* odecitani - */
Value* builtin_sub(List *args) {
    return sub_dev_base(args,1);
}

/* nasobeni * */
Value* builtin_mul(List *args) {
    return sum_mul_base(args,0);
}

/* deleni / */
Value* builtin_dev(List *args) {
    return sub_dev_base(args,0);
}

/* Inkrementace
 *
 * - zvysije hodnotu promenne
 * - vraci novou hodnotu promenne nebo TYPE_ERROR
 */
Value* builtin_inc(List *args) {
    Node *n;
    Value *name, *val, *pv;
    int current, inc_value, new_value;

    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "(INC): missing variable name");

    /* vice nez 2 argumenty -> syntakticka chyba */
    if (args->len > 2) {
        return alloc_value(TYPE_ERROR, "(INC): too many arguments");
    }
    /* to same kdyz jen jeden*/
    if (args->len < 2) {
        return alloc_value(TYPE_ERROR, "(INC): not enough arguments");
    }

    n = args->first_node;
    name = n->value;

    /* prvni argument musi byt symbol */
    if (name->type != TYPE_SYMBOL)
        return alloc_value(TYPE_ERROR, "(INC): first argument must be symbol");

    /* nalezeni v environmentu */
    val = env_seeker(name->data);
    /* overeni ze jde skutecne o int*/
    if (val->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "(INC): variable is not integer");

    current = *(int*)val->data;

    /* bez zadani prictu 1 - nakonec tato moznost zakazana */
    inc_value = 1;

    /* pricteni cisla */
    n = n->next_node;
    if (n) {
        if (n->value->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "(INC): second argument must be integer");

        inc_value = *(int*)n->value->data;
    }

    new_value = current + inc_value;

    /* ulozi zpet do env */
    pv = alloc_value_persistent(TYPE_INTEGER, allocate_integer(new_value));
    env_set((char*)name->data, pv);
    return pv;
}

/* Dekrementace
 *
 * - snizuje hodnotu promenne
 * - vraci novou hodnotu promenne nebo TYPE_ERROR
 */
Value* builtin_dec(List *args) {
    Node *n;
    Value *name, *val, *pv;
    int current, dec_value, new_value;

    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "(DEC): missing variable name");

    /* vice nez 2 argumenty -> syntakticka chyba */
    if (args->len > 2) {
        return alloc_value(TYPE_ERROR, "(DEC): too many arguments");
    }

    if (args->len < 2) {
        return alloc_value(TYPE_ERROR, "(DEC): not enough arguments");
    }

    n = args->first_node;
    name = n->value;

    /* prvni argument musi byt symbol */
    if (name->type != TYPE_SYMBOL)
        return alloc_value(TYPE_ERROR, "(DEC): first argument must be symbol");

    val = env_seeker(name->data);
    /* overeni ze jde skutecne o int*/
    if (val->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "(DEC): variable is not integer");

    current = *(int*)val->data;

    /* bez zadani odectuu 1 - nakonec zakazano */
    dec_value = 1;

    n = n->next_node;
    if (n) {
        if (n->value->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "(DEC): second argument must be integer");

        dec_value = *(int*)n->value->data;
    }

    new_value = current - dec_value;

    /*env_set((char*)name->data,alloc_value(TYPE_INTEGER, allocate_integer(new_value))); */
    pv = alloc_value_persistent(TYPE_INTEGER, allocate_integer(new_value));
    env_set((char*)name->data, pv);
    return pv;
    return alloc_value(TYPE_INTEGER, allocate_integer(new_value));
}

/* Hledani hodnoty na pozici
 *
 * - najde misto (Value*) pro (nth index list)
 */
static Value* find_nth_place(Value *expr) {
    List *call;
    Node *n;
    Value *fn_sym, *idx_val, *list_val;
    int idx;
    List *lst;
    Node *cur;

    if (!expr || expr->type != TYPE_LIST)
        return NULL;

    call = (List*)expr->data;
    if (!call || !call->first_node)
        return NULL;

    n = call->first_node;
    fn_sym = n->value;

    /* ocekavano (nth ...) */
    if (!fn_sym || fn_sym->type != TYPE_SYMBOL) {
        return NULL;
    }
    if (strcmp((char*)fn_sym->data, "NTH") != 0) {
        return NULL;
    }

    /* druhy prvek - musi byt index */
    n = n->next_node;
    if (!n) return NULL;
    idx_val = evaluate(n->value);


    /* odhaleni chyby */
    if (idx_val && idx_val->type == TYPE_ERROR) {
        return idx_val;
    }

    idx_val = unwrap_quote_any(idx_val);
    /*i integer musi byt v listu */
    if (!idx_val || idx_val->type != TYPE_INTEGER) {
        return NULL;
    }

    idx = *(int*)idx_val->data;
    if (idx < 0) return NULL;

    /* treti prvek - musi byt list */
    n = n->next_node;
    if (!n) return NULL;
    list_val = evaluate(n->value);

    /* odhaleni chyby */
    if (list_val && list_val->type == TYPE_ERROR) {
        return list_val;
    }

    list_val = unwrap_quote_any(list_val);
    if (!list_val || list_val->type != TYPE_LIST)
        return NULL;

    lst = (List*)list_val->data;
    cur = lst->first_node;

    while (cur && idx > 0) {
        cur = cur->next_node;
        idx--;
    }

    if (!cur) return NULL;

    /* vraceni hodnoty uvnitr seznamu */
    return cur->value;
}


/* pomocna funkce pro odstraneni quote vrstev */
Value* unwrap_symbol_or_quoted(Value *v) {
    Value *u = unwrap_quote_any(v);
    if (u && u->type == TYPE_SYMBOL)
        return u;
    return NULL;
}

/*
 * Ulozeni do promenne
 * -podporuje prirazeni do promenne nebo seznamu
 * -vraci pridanou hodnotu nebo TYPE_ERROR pri chybe
 */
Value* builtin_set(List *args) {
    Node *n;
    Value *lhs_expr, *rhs_expr, *rhs, *rhs_persistent;
    Value *name_sym;
    Value *place;   /* cil prirazeni pro (nth ...) */

    /* kontrola poctu argumentu */
    if (args->len != 2)
        return alloc_value(TYPE_ERROR, "set: needs 2 args");

    /* rozbaleni argumentu */
    n = args->first_node;
    lhs_expr = n->value; /*leva strana */
    n = n->next_node;
    rhs_expr = n->value; /*prava strana */

    /* prirazeni do promenne */
    name_sym = unwrap_symbol_or_quoted(lhs_expr);
    if (name_sym) {
        char *name = (char*)name_sym->data;

        /* vyhodnoceni prave strany */
        rhs = evaluate(rhs_expr);

        /* odhaleni chyby */
        if (rhs && rhs->type == TYPE_ERROR) {
            return rhs;
        }

        /* ulozeni perzistentni kopie hodnoty do prostredi aby ji neznicil GC */
        rhs_persistent = clone_value_persistent(rhs);
        env_set(name, rhs_persistent);

        /* set vrati prirazenou hodnotu */
        return rhs_persistent;
    }

    /* prirazeni do seznamu pomoci (nth ...) */
    place = find_nth_place(lhs_expr);
    if (place) {

        /* vyhodnoceni prave strany */
        rhs = evaluate(rhs_expr);

        /* odhaleni chyby */
        if (rhs && rhs->type == TYPE_ERROR) {
            return rhs;
        }

        /* ulozeni perzistentni kopie hodnoty do prostredi aby ji neznicil GC */
        rhs_persistent = clone_value_persistent(rhs);

        /* prepsani cilove hodnoty - typu i dat*/
        place->type = rhs_persistent->type;
        place->data = rhs_persistent->data;

        return rhs_persistent;

    }

    /* nic z toho => chyba: neplatna leva strana  */
    return alloc_value(TYPE_ERROR, "(SET): unsupported left side");
}


/*
 * Kostra pro shodu a neshodu (== a !=)
 *  - equal = 1  pro operator =
 *  - equal = 0  pro operator /=
 *
 * -porovnava vse s prvim argumentem
 * -vraci  symbol "T" nebo "NIL" nebo TYPE_ERROR pri chybe
 */
static Value* eq_non_eq_base(List *args, int equal) {
    int first;
    Node *n;
    Value *v;
    const char *value_true, *value_false, *operator;
    char msg[64];

    /* overeni rovnosti ci nerovnosti */
    if (equal) {
        value_true = "T";
        value_false = "NIL";
        operator = "=";
    }
    else {
        value_true = "NIL";
        value_false = "T";
        operator = "/=";
    }

    /* kontrola arguimentu */
    if (args->len < 2) {
        sprintf(msg, "Error (%s): needs at least 2 arguments", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* inicializace prvniho argumentu */
    n = args->first_node;

    /* prvni argument musi byt int */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* ulozeni hodnoty prvniho argumentu */
    first = *(int*)n->value->data;
    n = n->next_node;

    /* porovnani vsech dalsich argumentu */
    while (n) {
        v = n->value;

        if (v->type != TYPE_INTEGER) {
            sprintf(msg, "Error (%s): non-integer", operator);
            return alloc_value(TYPE_ERROR, my_strdup(msg));
        }

        /* kdyz najdeme neshodu muzeme rovnou koncit */
        if (*(int*)v->data != first)
            return alloc_value(TYPE_SYMBOL, my_strdup(value_false));

        /* posun */
        n = n->next_node;
    }
    /* vsechny argumenty vyhovely*/
    return alloc_value(TYPE_SYMBOL, my_strdup(value_true));
}
/* porovnani na shodu (==) */
Value* builtin_eq(List *args) {
    return eq_non_eq_base(args, 1);
}

/* porovnani na neshodu (!=) */
Value* builtin_not_eq(List *args) {
    return eq_non_eq_base(args, 0);
}

/*
 * Kostra pro vetsi, mensi a vetsi / mensi rovno
 * Moznosti:
 *  0  ->  <
 *  1  ->  >
 *  2  ->  <=
 *  3  ->  >=
 *
 * Vraci:
 *   T: pokud podminka plati pro celou sekvenci
 *   NIL: pokud je porusena
 *   TYPE_ERROR: pri chybe argumentu
 */
static Value* compare_sequence(List *args, int option) {
    int former;
    Node *n;
    Value *v;
    const char *operator;
    char msg[64];

    /* vyber operatoru podle option */
    switch (option) {
        case 0:
            operator = "<";
            break;
        case 1:
            operator = ">";
            break;
        case 2:
            operator = "<=";
            break;
        case 3:
            operator = ">=";
            break;
        default:
            return alloc_value(TYPE_ERROR, "unknown option");
    }

    /* kontrola argumentu */
    if (args->len < 2) {
        sprintf(msg, "Error (%s): needs at least 2 arguments", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* inicializace prvniho argumentu */
    n = args->first_node;

    /* prvni musi byt integer */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* pro porovnani s predchozim*/
    former = *(int*)n->value->data;
    n = n->next_node;

    /* porovnani cele sekvence  */
    while (n) {
        v = n->value;

        if (v->type != TYPE_INTEGER) {
            sprintf(msg, "Error (%s): non-integer", operator);
            return alloc_value(TYPE_ERROR, my_strdup(msg));
        }

        switch (option) {
            /* < */
            case 0:
                /* kdyz je predchozi vetsi ci roven aktualnimu, muze rovnou skoncit*/
                if (*(int*)v->data <= former) {
                    return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
                }
                break;
            /* > */
            case 1:
                /*kdyz je predchozi mensi ci roven aktualnimu, muze rovnou skoncit*/
                if (*(int*)v->data >= former) {
                    return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
                }
                break;
            /* <= */
            case 2:
                /*kdyz je predchozi vertsi nez aktualni, muze rovnou skoncit*/
                if (*(int*)v->data < former) {
                    return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
                }
                break;
            /* >= */
            case 3:
                /*kdyz je predchozi mensi nez aktualnimi, muze rovnou skoncit*/
                if (*(int*)v->data > former) {
                    return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
                }
                break;
        }

        /* nastavi predchozi na dalsi*/
        former = *(int*)v->data;
        /* posune se dal*/
        n = n->next_node;
    }
    /* vratceni TRUE*/
    return alloc_value(TYPE_SYMBOL, my_strdup("T"));
}

/* porovnani na kazdy dalsi vetsi nez predchozi */
Value* builtin_next_greater(List *args) {
    return compare_sequence(args, 0);
}

/* porovnani na kazdy dalsi mensi nez predchozi */
Value* builtin_next_smaller(List *args) {
    return compare_sequence(args, 1);
}

/* porovnani na kazdy dalsi vetsi ci roven predchozimu */
Value* builtin_next_equal_or_greater(List *args) {
    return compare_sequence(args, 2);
}

/* porovnani na kazdy dalsi mensi ci roven predchozimu */
Value* builtin_next_equal_or_smaller(List *args) {
    return compare_sequence(args, 3);
}


/* Kostra pro maximum a minimum
 * Moznosti:
 *  0  ->  MIN
 *  1  ->  MAX
 * -projde set a vrati bud maximalni nebo minimalni hodnotu, pripadne TYPE_ERROR kdyz nevyhovuji argumenty
 */
static Value* min_max_base(List *args, int max) {
    /* min max podle booleanu */
    int demandedValue;
    Node *n;
    Value *v;
    const char *operator;
    char msg[64];


    /* overeni rovnosti ci nerovnosti */
    if (max) {
        operator = "MAX";
    } else {
        operator = "MIN";
    }

    if (args->len < 1) {
        sprintf(msg, "Error (%s): needs at least 1 argument", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }
    n = args->first_node;

    /* prvni argument musi byt int */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }
    demandedValue = *(int*)n->value->data;
    n = n->next_node;

    /* jeden argument? -> logicky nejmensi i nejvetsi ->  vrati ho */
    if (!n)
        return alloc_value(TYPE_INTEGER, allocate_integer(demandedValue));

    while (n) {
        v = n->value;

        if (v->type != TYPE_INTEGER) {
            sprintf(msg, "Error (%s): non-integer", operator);
            return alloc_value(TYPE_ERROR, my_strdup(msg));
        }
        /* rozhodnuti zda chceme max ci min*/
        if (max) {
            if (*(int*)v->data > demandedValue) {
                demandedValue = *((int*)v->data);
            }
        }
        /* checeme min*/
        else {
            if (*(int*)v->data < demandedValue) {
                demandedValue = *((int*)v->data);
            }
        }
        n = n->next_node;
    }
    return alloc_value(TYPE_INTEGER, allocate_integer(demandedValue));
}

/* vraceni maximalni hodnoty */
Value* builtin_max_val(List *args) {
    return min_max_base(args, 1);
}
/* vraceni minimalni hodnoty */
Value* builtin_min_val(List *args) {
    return min_max_base(args, 0);
}

/* pomocna fce na prevod vsech pismen na velka */
static char *to_uppercase(const char *s) {
    int len;
    char *out;
    int i;

    len = strlen(s);
    out = malloc(len + 1);

    for (i = 0; i < len; i++)
        out[i] = toupper((unsigned char)s[i]);

    out[len] = '\0';
    return out;
}

/*
 * Rekurzivni kopie hodnoty pro QUOTE
 *
 * - symboly prevede na UPPERCASE
 * - seznamy kopiruje prvek po prvku (hluboka kopie)
 */
Value *builtin_quote_copy(Value *v) {
    /* deklarace */
    char *up;
    int *node_val;
    Node *n;
    List *old_list, *new_list;

    /* symbol -> uppercase */
    if (v->type == TYPE_SYMBOL) {
        up = to_uppercase((char*)v->data);
        return alloc_value(TYPE_SYMBOL, up);
    }

    /* integer -> ponecha */
    if (v->type == TYPE_INTEGER) {
        node_val = allocate_integer(*(int*)v->data);
        return alloc_value(TYPE_INTEGER, node_val);
    }

    /* list -> zkopiruje kazdy prvek */
    if (v->type == TYPE_LIST) {
        old_list = (List*)v->data;
        new_list = alloc_list();

        n = old_list->first_node;
        while (n) {
            list_append(new_list, builtin_quote_copy(n->value));
            n = n->next_node;
        }

        return alloc_value(TYPE_LIST, new_list);
    }

    return alloc_value(TYPE_ERROR, "(QUOTE): unsupported type");
}

/* List
 *
 * -vytvari list z argumentu
 * -vrati bud list nebo TYPE_ERROR
 */
Value* builtin_list(List *args) {
    /* vytvoreni noveho seznamu z argumentu*/
    List *new_list;
    Node *n;

    new_list = alloc_list();
    if (!new_list) {
        return alloc_value(TYPE_ERROR, "(LIST): out of memory");
    }

    n = args->first_node;
    while (n) {
        /* do noveho seznamu pridam jen odkaz */
        list_append(new_list, n->value);
        n = n->next_node;
    }

    return alloc_value(TYPE_LIST, new_list);
}


/* Atomicita
 *
 * -kdyz je argument cokoliv jineho nez seznam vrati T, jinak NIL
 * -pri chybe vrati TYPE_ERROR
 */
Value* builtin_atom(List *args) {
    Value *v;

    if (args->len != 1) {
        return alloc_value(TYPE_ERROR, "(ATOM): needs 1 argument");
    }

    v = args->first_node->value;

    /* zbavi se quote */
    v = unwrap_quote_any(v);

    /* kdyz list -> vrati false (NIL) */
    if (v->type == TYPE_LIST)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

    /* jinak true (T)*/
    return alloc_value(TYPE_SYMBOL, my_strdup("T"));
}

/* Kostra pro funkce car a nth
 *
 * -vyhleda prvek na zadanem indexu v seznamu
 * Parametry:
 *  - n: uzel s vyrazem, z ktereho se stane seznam
 *  - index: pozadovana pozie
 *  - nth_choice:
 *        0 -> pro CAR
 *        1 -> pro NTH

 */
static Value* builtin_index_finder_base(Node *n, int index, int nth_choice) {
    Value *v;
    List *list;
    Node *current;
    const char *function;
    char msg[64];

    v = unwrap_quote_any(n->value);

    /* rozhodnuti mezi nth a car */
    if (nth_choice) {
        function = "(NTH)";
    } else {
        function = "(CAR)";
    }

    if (v->type != TYPE_LIST) {
        sprintf(msg, "Error (%s): needs at least 1 argument", function);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    list = (List*)v->data;
    current = list->first_node;

    /* posun na spravnou pozici */
    while (current && index > 0) {
        current = current->next_node;
        index--;
    }

    /* mimo rozsah vrati NIL */
    if (!current)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

    /* vrati kopii hodnoty */
    return builtin_quote_copy(current->value);
}

/* Vraceni prvku seznamu
 *
 * -vraci prvni prvek seznamu nebo TYPE_ERROR
 */
Value* builtin_car(List *args) {
    Node *n;

    /* musi mit jen 1 argument */
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(CAR): needs 1 argument");

    n = args->first_node;
    return builtin_index_finder_base(n,0,0);
}

/* Vraceni n-teho prvku seznamu
 *
 * -vraci n-ty prvek seznamu nebo TYPE_ERROR
 */
Value* builtin_nth(List *args) {
    Node *n;
    Value *v;
    int index;

    /* kontrola poctu argumentu */
    if (args->len != 2)
        return alloc_value(TYPE_ERROR, "(NTH): needs 2 arguments");

    /* prvni argument - index */
    n = args->first_node;
    v = unwrap_quote_any(n->value);
    if (v->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "(NTH): first arg must be integer");

    index = *(int*)v->data;

    /* zaporny index -> error */
    if (index < 0) {
        return alloc_value(TYPE_ERROR, my_strdup("(NTH): index must be >= 0"));
    }
    /* kdyz to splnilo podminky - vyhledame index_finder */
    /* druhy argument = list */
    n = n->next_node;
    return builtin_index_finder_base(n, index,1);
}

/* *Vraceni seznamu bez prvniho prvku
 *
 * -vraci seznam bez prvniho prvku nebo TYPE_ERROR
 */
Value* builtin_cdr(List *args) {
    Node *n;
    Value *v;
    List *lst, *new_list;
    Node *current;

    /* argument musi mit delku 1 */
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(CDR): needs 1 argument");

    /* prvni argument – quoted list */
    n = args->first_node;
    v = unwrap_quote_any(n->value);

    if (v->type != TYPE_LIST)
        return alloc_value(TYPE_ERROR, "(CDR): argument must be list");

    lst = (List*)v->data;

    /* prazdny seznam -> vrati NIL */
    if (lst->first_node == NULL)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));


    current = lst->first_node->next_node;

    /* pokud byl seznam jen 1-prvkovo -> vrati NIL */
    if (!current)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

    /* vytvoreni noveho seznamu  */
    new_list = alloc_list();

    /* prekopirovani */
    while (current) {
        list_append(new_list, builtin_quote_copy(current->value));
        current = current->next_node;
    }

    return alloc_value(TYPE_LIST, new_list);
}


/* Vraceni delky seznamu
 *
 * -vraci delku seznamu nebo TYPE_ERROR
 */
Value* builtin_length(List *args) {
    Node *n;
    Value *v;
    List *list;
    int length;
    Node *current;

    /* argument musi mit delku 1 */
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(LENGTH): needs 1 argument");

    /* prvni argument – quoted list */
    n = args->first_node;
    v = unwrap_quote_any(n->value);

    if (v->type != TYPE_LIST)
        return alloc_value(TYPE_ERROR, "(LENGTH): argument must be list");

    list = (List*)v->data;
    length = 0;
    current = list->first_node;

    /* posun na spravnou pozici */
    while (current ) {
        current = current->next_node;
        length++;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(length));
}

/*
 * BREAK.
 *
 * -Pouziva se uvnitr WHILE k okamzitemu ukonceni cyklu.
 */

Value* builtin_brk(List *args) {
    if (args->len != 0) {
        return alloc_value(TYPE_ERROR, "(BRK): needs no arguments");
    }

    return alloc_value(TYPE_BRK, NULL);
}

/* Cyklus WHILE
 *
 * Chovani:
 *  - vyhodnocuje podminku pred kazdou iteraci
 *  - vykonava telo cyklu dokud je podminka T
 *  - okamzite ukoncen BREAK
 *
 * Vraci:
 *  - hodnotu posledniho vykonaneho vyrazu
 *  - NIL bez alespon jednoho pruchodu
 *  - TYPE_ERROR pri chybe
 */
Value* builtin_while(List *args) {
    Node *n, *body;
    Value *cond_expr, *last;

    n = args->first_node;
    if (!n)
        return alloc_value(TYPE_ERROR, "(WHILE): missing condition");

    cond_expr = n->value;
    n = n->next_node;

    if (!n) {
        /*printf("kontrola");*/
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
    }

    last = alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

    /* nekonecny cyklus dokud ho nezastavi chyba nebo BREAK*/
    while (1) {
        /* vyhodnoceni podminky*/
        Value *cond = evaluate(cond_expr);

        /* chyba v podmince */
        if (cond && cond->type == TYPE_ERROR) {
            return cond;
        }

        /* vnitrni vypis podminky - jen integer, symbol ci list */
        if (cond->type == TYPE_SYMBOL || cond->type == TYPE_INTEGER || cond->type == TYPE_LIST) {
            /* pouze pokud je zaply -v mod */
            if (v_mode_on) {
                print_value(cond);
                printf("\n");
            }
        }

        /* podminak neni true -> ukonceni cyklu  */
        if (!cond || cond->type != TYPE_SYMBOL || strcmp(cond->data, "T") != 0)
            return last;

        /* podminka je true -> vyhodnoceni vnitrku cyklu */
        body = n;
        while (body) {
            Value *res = evaluate(body->value);

            /* chyba v tele while */
            if (res && res->type == TYPE_ERROR)
                return res;

            /* vnitrni vypis - jen integer, symbol ci list */
            if (res->type == TYPE_SYMBOL || res->type == TYPE_INTEGER || res->type == TYPE_LIST) {
                /* pouze pokud je zaply -v mod */
                if (v_mode_on) {
                    print_value(res);
                    printf("\n");
                }
            }

            /* break -> ukonceni cyklu */
            if (res && res->type == TYPE_BRK)
                return last;

            last = res;
            body = body->next_node;
        }
    }
}

/* Rekurzivni vypis volany builtin_print */
static void print_value_rec(Value *v) {
    if (!v) {
        printf("NIL");
        return;
    }

    switch (v->type) {
        case TYPE_INTEGER:
            printf("%d", *(int*)v->data);
            break;

        case TYPE_SYMBOL:
            printf("%s", (char*)v->data);
            break;

        case TYPE_LIST: {
            List *lst = (List*)v->data;
            Node *n = lst->first_node;
            printf("(");
            while (n) {
                print_value_rec(n->value);
                if (n->next_node)
                    printf(" ");
                n = n->next_node;
            }
            printf(")");
            break;
        }

        default:
            printf("<unknown>");
            break;
    }
}
/*
 * Vypis hodnot
 *
 * -vytiskne hodnotu a vrati NIL
 */
Value* builtin_print(List *args) {
    Value *v;
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(PRINT): needs exactly 1 arg");

    v = args->first_node->value;

    /* vytiskne */
    print_value_rec(v);
    /*printf("\n"); */

    /* jinak vrati NIL */
    return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
}
