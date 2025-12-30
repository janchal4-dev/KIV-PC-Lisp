#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "functions.h"
#include "lisp.h"
#include "list.h"
#include "environment.h"
#include "evaluation.h"


int v_mode_on = 0;

/* rerseni problemu s vypisem ve whilu */
void print_value(Value *v) {
    Node *n;
    int first;
    /*if (!v) { printf("NULL"); return; }*/
    if (!v) {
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
            /*printf("Error: %s", v->data ? (char*)v->data : "<no message>"); */
            /*return_value = ERR_SYNTAX_ERROR;*/
            fprintf(stderr, "ERR_SYNTAX_ERROR: %s",v->data ? (char*)v->data : "<no message>");
            break;
        /*case TYPE_ERROR:
            /*printf("Error: %s", v->data ? (char*)v->data : "<no message>");
            fprintf(stderr, "Error: %s",v->data ? (char*)v->data : "<no message>");
            break;*/

        /*case TYPE_FUNCTION:
            printf("<function>");
            break;

        case TYPE_BINDING:
            printf("<binding>");
            break;

        case TYPE_BRK:
            printf("<break>");
            break;*/

        default:
            /*printf("<unknown type=%d data=%p>", v->type, v->data); */
            break;
    }
}

/*
 Kostra pro scitani a nasobeni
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

        n = n->next_node;
    }

    return alloc_value(TYPE_INTEGER, allocate_integer(sum));
}

 /*
  scitani +
  */
Value* builtin_sum(List *args) {
    return sum_mul_base(args,1);
}


/*
 Kostra pro scitani a nasobeni
 */
static Value* sub_dev_base(List *args, int sub_choice) {
    Node *n;
    Value *v;
    const char *operator;
    char msg[64];
    int result;

    /* rozhodnuti mezi sum a mul*/
    if (sub_choice) {
        operator = "-";
    } else {
        operator = "/";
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

    result = *(int*)n->value->data;
    n = n->next_node;

    /* kdyz ma jen jeden argument */
    if (!n) {
        /* u minusu to nevadi  ==> jeho negace*/
        if (sub_choice) {
            return alloc_value(TYPE_INTEGER, allocate_integer(-result));
        }

        /* u deleni ==> deli nulu argumentem ==> vysledek 0 */
        return alloc_value(TYPE_INTEGER, allocate_integer(0));

    }

    /* odecitaci cyklus */
    while (n) {
        Value *v = n->value;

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

/*
  odecitani -
  */
Value* builtin_sub(List *args) {
    return sub_dev_base(args,1);
}

/*
  nasobeni *
  */
Value* builtin_mul(List *args) {
    return sum_mul_base(args,0);
}


/*
  deleni /
  */
Value* builtin_dev(List *args) {
    return sub_dev_base(args,0);
}

/*
 Inkrementace
 */
Value* builtin_inc(List *args) {
    Node *n;
    Value *name, *val;
    int current, inc_value, new_value;

    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "Inc: missing variable name");

    /* vice nez 2 argumenty -> syntakticka chyba */
    if (args->len > 2) {
        return alloc_value(TYPE_ERROR, "Inc: too many arguments");
    }

    if (args->len < 2) {
        return alloc_value(TYPE_ERROR, "Inc: not enough arguments");
    }

    n = args->first_node;
    name = n->value;

    /* prvni argument musi byt symbol */
    if (name->type != TYPE_SYMBOL)
        return alloc_value(TYPE_ERROR, "Inc: first argument must be symbol");

    /* nalezeni v environmentu */
    val = env_seeker(name->data);
    /* overeni ze jde skutecne o int*/
    if (val->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "Inc: variable is not integer");

    current = *(int*)val->data;

    /* bez zadani prictu 1 !!!!!!! zjistiti si zda to nema padnout !!!!!!!*/
    inc_value = 1;

    /* pricteni cisla */
    n = n->next_node;
    if (n) {
        if (n->value->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "Inc: second argument must be integer");

        inc_value = *(int*)n->value->data;
    }

    new_value = current + inc_value;

    /* uloz zpet do env */
    /*env_set((char*)name->data,alloc_value(TYPE_INTEGER, allocate_integer(new_value)));*/
    Value *pv = alloc_value_persistent(TYPE_INTEGER, allocate_integer(new_value));
    env_set((char*)name->data, pv);
    return pv;
    return alloc_value(TYPE_INTEGER, allocate_integer(new_value));
}




/*
 Dekrementace
 */
Value* builtin_dec(List *args) {
    Node *n;
    Value *name, *val;
    int current, dec_value, new_value;

    if (args->len == 0)
        return alloc_value(TYPE_ERROR, "Dec: missing variable name");

    /* vice nez 2 argumenty -> syntakticka chyba */
    if (args->len > 2) {
        return alloc_value(TYPE_ERROR, "Dec: too many arguments");
    }

    if (args->len < 2) {
        return alloc_value(TYPE_ERROR, "Inc: not enough arguments");
    }

    n = args->first_node;
    name = n->value;

    /* prvni argument musi byt symbol */
    if (name->type != TYPE_SYMBOL)
        return alloc_value(TYPE_ERROR, "Dec: first argument must be symbol");

    val = env_seeker(name->data);
    /* overeni ze jde skutecne o int*/
    if (val->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "Dec: variable is not integer");

    current = *(int*)val->data;

    /* bez zadani odectuu 1 !!!!!!! zjistiti si zda to nema padnout !!!!!!!*/
    dec_value = 1;

    n = n->next_node;
    if (n) {
        if (n->value->type != TYPE_INTEGER)
            return alloc_value(TYPE_ERROR, "dec: second argument must be integer");

        dec_value = *(int*)n->value->data;
    }

    new_value = current - dec_value;

    /*env_set((char*)name->data,alloc_value(TYPE_INTEGER, allocate_integer(new_value))); */
    Value *pv = alloc_value_persistent(TYPE_INTEGER, allocate_integer(new_value));
    env_set((char*)name->data, pv);
    return pv;
    return alloc_value(TYPE_INTEGER, allocate_integer(new_value));
}




/* !!!!!!!!!!!!!!!!!!!!!! potom hodit někam líp !!!!!!!!!!!!!!!!!!!!!!*/
Value* unwrap_symbol_or_quoted(Value *v) {
    Value *u = unwrap_quote_any(v);
    if (u && u->type == TYPE_SYMBOL)
        return u;
    return NULL;
}

/* najde „místo“ (Value*) pro (nth index list) – pro levou stranu SETu */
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

    /* očekáváme (nth ... ...) */
    if (!fn_sym || fn_sym->type != TYPE_SYMBOL) {
        return NULL;
    }
    if (strcmp((char*)fn_sym->data, "nth") != 0) {
        return NULL;
    }

    /* druhý prvek = index */
    n = n->next_node;
    if (!n) return NULL;
    idx_val = evaluate(n->value);


    /* odhaleni chyby */
    if (idx_val && idx_val->type == TYPE_ERROR) {
        return idx_val;
    }

    /* stale nevim zda printit uvnitr */
    /*print_value(idx_val);
    printf("\n");*/

    idx_val = unwrap_quote_any(idx_val);
    if (!idx_val || idx_val->type != TYPE_INTEGER) {
        return NULL;
    }

    idx = *(int*)idx_val->data;
    if (idx < 0) return NULL;

    /* třetí prvek = list */
    n = n->next_node;
    if (!n) return NULL;
    list_val = evaluate(n->value);

    /* odhaleni chyby */
    if (list_val && list_val->type == TYPE_ERROR) {
        return list_val;
    }

    /* stale nevim zda printit uvnitr */
    /*print_value(list_val);
    printf("\n");*/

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

    /* tohle je skutečný Value* uvnitř seznamu */
    return cur->value;
}

/*
  ulozeni do promenne
  */


Value* builtin_set(List *args) {
    Node *n;
    Value *lhs_expr, *rhs_expr;
    Value *name_sym;
    Value *place;   /* pro (nth ...) */

    if (args->len != 2)
        return alloc_value(TYPE_ERROR, "set: needs 2 args");

    n = args->first_node;
    lhs_expr = n->value;
    n = n->next_node;
    rhs_expr = n->value;

    /* ---------- 1) pokus o proměnnou (a nebo 'a) ---------- */
    name_sym = unwrap_symbol_or_quoted(lhs_expr);
    if (name_sym) {
        char *name = (char*)name_sym->data;
        Value *rhs = evaluate(rhs_expr);

        /* odhaleni chyby */
        if (rhs && rhs->type == TYPE_ERROR) {
            return rhs;
        }

        /* stale nevim zda printit uvnitr */
        /*print_value(rhs);
        printf("\n");*/

        /*env_set(name, rhs);*/
        Value *rhs_persistent = clone_value_persistent(rhs);
        env_set(name, rhs_persistent);
        /*return rhs;*/
        return rhs_persistent;

    }

    /* ---------- 2) pokus o (nth index list) – přiřazení do LISTU ---------- */
    place = find_nth_place(lhs_expr);
    if (place) {
        /*Value *rhs = evaluate(rhs_expr);

        /* mutujeme EXISTUJÍCÍ Value uvnitř listu */
        /*place->type = rhs->type;
        place->data = rhs->data;
        return rhs;*/

        Value *rhs = evaluate(rhs_expr);

        /* odhaleni chyby */
        if (rhs && rhs->type == TYPE_ERROR) {
            return rhs;
        }

        /* stale nevim zda printit uvnitr */
        /*print_value(rhs);
        printf("\n");*/

        Value *rhs_persistent = clone_value_persistent(rhs);

        place->type = rhs_persistent->type;
        place->data = rhs_persistent->data;

        return rhs_persistent;

    }

    /* ---------- 3) nic z toho – chyba ---------- */
    return alloc_value(TYPE_ERROR, "set: unsupported left side");
}



/*
 kostra pro shodu a neshodu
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
    } else {
        value_true = "NIL";
        value_false = "T";
        operator = "/=";
    }

    if (args->len < 2) {
        sprintf(msg, "Error (%s): needs at least 2 arguments", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }
    n = args->first_node;

    /* prvni argument musi byt int */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }
    first = *(int*)n->value->data;
    n = n->next_node;

    /* jeden argument? -> TRUE */ /*!!!!!!!!!!!!!!!!!!!! zjistit si zda ma jeden vratit T nebo vyhodit chybu*/
    /*if (!n)
        return alloc_value(TYPE_SYMBOL, my_strdup(value_true)); */

    while (n) {
        v = n->value;

        if (v->type != TYPE_INTEGER) {
            sprintf(msg, "Error (%s): non-integer", operator);
            return alloc_value(TYPE_ERROR, my_strdup(msg));
        }

        if (*(int*)v->data != first)
            return alloc_value(TYPE_SYMBOL, my_strdup(value_false));

        n = n->next_node;
    }

    return alloc_value(TYPE_SYMBOL, my_strdup(value_true));
}
/*
 porovnani na shodu
 */
Value* builtin_eq(List *args) {
    return eq_non_eq_base(args, 1);
}

/*
 porovnani na neshodu
 */
Value* builtin_not_eq(List *args) {
    return eq_non_eq_base(args, 0);
}

/*
 kostra pro vetsi, mensi a vetsi/mensi rovno
 */
static Value* compare_sequence(List *args, int option) {
    int former;
    Node *n;
    Value *v;
    const char *operator;
    char msg[64];

    /* overeni rovnosti ci nerovnosti */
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

    n = args->first_node;

    /* prvni musi byt integer */
    if (n->value->type != TYPE_INTEGER) {
        sprintf(msg, "Error (%s): non-integer", operator);
        return alloc_value(TYPE_ERROR, my_strdup(msg));
    }

    /* pro porovnani s predchozim*/
    former = *(int*)n->value->data;
    n = n->next_node;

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

    return alloc_value(TYPE_SYMBOL, my_strdup("T"));
}

/*
porovnani na kazdy dalsi vetsi nez predchozi
 */
Value* builtin_next_greater(List *args) {
    return compare_sequence(args, 0);
}

/*
porovnani na kazdy dalsi mensi nez predchozi
 */
Value* builtin_next_smaller(List *args) {
    return compare_sequence(args, 1);
}

/*
porovnani na kazdy dalsi vetsi ci roven predchozimu
 */
Value* builtin_next_equal_or_greater(List *args) {
    return compare_sequence(args, 2);
}

/*
porovnani na kazdy dalsi mensi ci roven predchozimu
 */
Value* builtin_next_equal_or_smaller(List *args) {
    return compare_sequence(args, 3);
}

/*
 kostra pro maximum a minimum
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
        operator = "max";
    } else {
        operator = "min";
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

/*
 vrati maximalni hodnotu
 */
Value* builtin_max_val(List *args) {
    return min_max_base(args, 1);
}
/*
 vrati minimalni hodnotu
 */
Value* builtin_min_val(List *args) {
    return min_max_base(args, 0);
}

/* pomocna fce na vsechna pismena velka */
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
 vrati nevyhodnoceny argument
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

    return alloc_value(TYPE_ERROR, "quote: unsupported type");
}


/*
 list
 */



Value* builtin_list(List *args) {
    /* vytvoreni noveho seznamu z argumentu*/
    List *new_list;
    Node *n;

    new_list = alloc_list();
    if (!new_list) {
        return alloc_value(TYPE_ERROR, "list: out of memory");
    }

    n = args->first_node;
    while (n) {
        /* do noveho seznamu pridam jen odkaz */
        list_append(new_list, n->value);
        n = n->next_node;
    }

    return alloc_value(TYPE_LIST, new_list);
}


/*
 atomicita - kdyz je argument cokoliv jineho nez seznam vrati T
 */
Value* builtin_atom(List *args) {

    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "atom needs 1 argument");

    Value *v = args->first_node->value;

    /* zbavi se quote */
    v = unwrap_quote_any(v);

    /* kdyz list -> vrati false (NIL) */
    if (v->type == TYPE_LIST)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

    /* jinak true (T)*/
    return alloc_value(TYPE_SYMBOL, my_strdup("T"));
}
/*
 hlededani na indexu - kostra pro funkce car a nth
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
        function = "(nth)";
    } else {
        function = "(car)";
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

Value* builtin_car(List *args) {
    Node *n;

    /* musi mit jen 1 argument */
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "Error (car): needs 1 argument");

    n = args->first_node;
    return builtin_index_finder_base(n,0,0);
}

/*
 vraceni n-teho prvku
 */
Value* builtin_nth(List *args) {
    Node *n;
    Value *v;
    int index;

    /* kontrola poctu argumentu */
    if (args->len != 2)
        return alloc_value(TYPE_ERROR, "Error (nth): needs 2 arguments");

    /* prvni argument - index */
    n = args->first_node;
    v = unwrap_quote_any(n->value);
    if (v->type != TYPE_INTEGER)
        return alloc_value(TYPE_ERROR, "Error (nth): first arg must be integer");

    index = *(int*)v->data;

    /*!!!!!!!NEVÍM ZDA MÁ MÍNUS UDĚLAT ERROR NEBO NIL - dle internetu asi error !!!!!!*/
    if (index < 0) {
        /* return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));*/
        return alloc_value(TYPE_ERROR, my_strdup("Error (nth): index must be >= 0"));
    }
    /* kdyz to splnilo podminky - vyhledame index_finder*/
    /* druhy argument = list */
    n = n->next_node;
    return builtin_index_finder_base(n, index,1);
}

/*
 vraceni seznamu bez prvniho prvku
 */
Value* builtin_cdr(List *args) {
    Node *n;
    Value *v;
    List *lst;
    Node *current;

    /* argument musi mit delku 1 */
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(cdr): needs 1 argument");

    /* prvni argument – quoted list */
    n = args->first_node;
    v = unwrap_quote_any(n->value);

    if (v->type != TYPE_LIST)
        return alloc_value(TYPE_ERROR, "(cdr): argument must be list");

    lst = (List*)v->data;

    /* prazdny seznam -> vrati NIL */
    if (lst->first_node == NULL)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));


    current = lst->first_node->next_node;

    /* pokud byl seznam jen 1-prvkovo -> vrati NIL */
    if (!current)
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

    /* vytvoreni noveho seznamu  */
    List *new_list = alloc_list();

    /* prekopirovani */
    while (current) {
        list_append(new_list, builtin_quote_copy(current->value));
        current = current->next_node;
    }

    return alloc_value(TYPE_LIST, new_list);
}


/*
 vraceni delky seznamu
 */
Value* builtin_length(List *args) {
    Node *n;
    Value *v;
    List *list;
    int length;
    Node *current;

    /* argument musi mit delku 1 */
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(length): needs 1 argument");

    /* prvni argument – quoted list */
    n = args->first_node;
    v = unwrap_quote_any(n->value);

    if (v->type != TYPE_LIST)
        return alloc_value(TYPE_ERROR, "(length): argument must be list");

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
 break - preruseni cyklu
 * */
Value* builtin_brk(List *args) {
    return alloc_value(TYPE_BRK, NULL);
}

/*
 cyklus while
 */
Value* builtin_while(List *args) {
    Node *n = args->first_node;

    if (!n)
        return alloc_value(TYPE_ERROR, "(while): missing condition");

    Value *cond_expr = n->value;
    n = n->next_node;

    if (!n) {
        /*printf("kontrola");*/
        return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
    }

    Value *last = alloc_value(TYPE_SYMBOL, my_strdup("NIL"));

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
        Node *body = n;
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

/*
 rekurzivni print
 */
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
 vypis hodnot
 */
Value* builtin_print(List *args) {
    Value *v;
    if (args->len != 1)
        return alloc_value(TYPE_ERROR, "(print): needs exactly 1 arg");

    v = args->first_node->value;

    /* vytiskne */
    print_value_rec(v);
    /*printf("\n"); */

    /* jinak vrati NIL */
    return alloc_value(TYPE_SYMBOL, my_strdup("NIL"));
}
