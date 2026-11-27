#ifndef SORTING_H
#define SORTING_H

#include "rb_hashmap.h"

typedef enum {
    SORT_AZ_INORDER = 0,
    SORT_ZA_MERGESORT = 1,
    SORT_LEN_ASC_MERGESORT = 2,
    SORT_LEN_DESC_MERGESORT = 3
} SortMode;

/* Mengurutkan array pointer RBNode menggunakan algoritma Merge Sort */
void merge_sort_nodes(const RBNode **nodes, int count, SortMode mode);

const char *sort_mode_label(SortMode mode);

#endif
