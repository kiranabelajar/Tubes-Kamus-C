#include "sorting.h"

#include <stdlib.h>
#include <string.h>

static int compare_nodes(const RBNode *a, const RBNode *b, SortMode mode) {
    size_t len_a;
    size_t len_b;

    switch (mode) {
        case SORT_ZA_MERGESORT:
            return rb_strcasecmp(b->key, a->key);
        case SORT_LEN_ASC_MERGESORT:
            len_a = strlen(a->key);
            len_b = strlen(b->key);
            if (len_a != len_b) {
                return (len_a < len_b) ? -1 : 1;
            }
            return rb_strcasecmp(a->key, b->key);
        case SORT_LEN_DESC_MERGESORT:
            len_a = strlen(a->key);
            len_b = strlen(b->key);
            if (len_a != len_b) {
                return (len_a > len_b) ? -1 : 1;
            }
            return rb_strcasecmp(a->key, b->key);
        case SORT_AZ_INORDER:
        default:
            return rb_strcasecmp(a->key, b->key);
    }
}

static void merge(const RBNode **arr, const RBNode **temp, int left, int mid,
                  int right, SortMode mode) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (compare_nodes(arr[i], arr[j], mode) <= 0) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }
    while (i <= mid) {
        temp[k++] = arr[i++];
    }
    while (j <= right) {
        temp[k++] = arr[j++];
    }
    for (i = left; i <= right; i++) {
        arr[i] = temp[i];
    }
}

static void merge_sort_rec(const RBNode **arr, const RBNode **temp, int left,
                           int right, SortMode mode) {
    int mid;
    if (left >= right) return;

    mid = left + (right - left) / 2;
    merge_sort_rec(arr, temp, left, mid, mode);
    merge_sort_rec(arr, temp, mid + 1, right, mode);
    merge(arr, temp, left, mid, right, mode);
}

void merge_sort_nodes(const RBNode **nodes, int count, SortMode mode) {
    const RBNode **temp;
    if (!nodes || count <= 1) return;

    temp = (const RBNode **)malloc((size_t)count * sizeof(const RBNode *));
    if (!temp) return;

    merge_sort_rec(nodes, temp, 0, count - 1, mode);
    free(temp);
}

const char *sort_mode_label(SortMode mode) {
    switch (mode) {
        case SORT_AZ_INORDER:
            return "A-Z (BST In-Order)";
        case SORT_ZA_MERGESORT:
            return "Z-A (Merge Sort)";
        case SORT_LEN_ASC_MERGESORT:
            return "Terpendek (Merge Sort)";
        case SORT_LEN_DESC_MERGESORT:
            return "Terpanjang (Merge Sort)";
        default:
            return "A-Z (BST In-Order)";
    }
}
