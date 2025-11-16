#ifndef LIST_H
#define LIST_H

#include "lisp.h"

List *alloc_list();
void list_append(List *lst, Value *v);
Value *list_nth(List *lst, int index);  // pro (nth n lst)
List *list_copy(List *lst);
int list_find(List *lst, Value *v);

#endif
