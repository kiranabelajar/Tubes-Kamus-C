#include "rb_hashmap.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int rb_strcasecmp(const char *a, const char *b) {
    unsigned char ca, cb;
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;

    while (*a && *b) {
        ca = (unsigned char)tolower((unsigned char)*a);
        cb = (unsigned char)tolower((unsigned char)*b);
        if (ca != cb) {
            return (int)ca - (int)cb;
        }
        a++;
        b++;
    }
    ca = (unsigned char)tolower((unsigned char)*a);
    cb = (unsigned char)tolower((unsigned char)*b);
    return (int)ca - (int)cb;
}

static void safe_copy(char *dst, size_t dst_size, const char *src) {
    if (dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    snprintf(dst, dst_size, "%s", src);
}

static int str_contains_ci(const char *haystack, const char *needle) {
    size_t hlen, nlen;
    size_t i, j;
    if (!needle || needle[0] == '\0') return 1;
    if (!haystack) return 0;

    hlen = strlen(haystack);
    nlen = strlen(needle);
    if (nlen > hlen) return 0;

    for (i = 0; i <= hlen - nlen; i++) {
        for (j = 0; j < nlen; j++) {
            if (tolower((unsigned char)haystack[i + j]) !=
                tolower((unsigned char)needle[j])) {
                break;
            }
        }
        if (j == nlen) return 1;
    }
    return 0;
}

static RBNode *create_node(const char *key, const char *arti, WordType tipe) {
    RBNode *node = (RBNode *)malloc(sizeof(RBNode));
    if (!node) return NULL;

    safe_copy(node->key, RB_KEY_MAX, key);
    safe_copy(node->arti, RB_ARTI_MAX, arti);
    node->tipe = tipe;
    node->isRed = 1; /* Node baru selalu dimulai sebagai RED */
    node->left = NULL;
    node->right = NULL;
    node->parent = NULL;
    return node;
}

static void left_rotate(RBHashMap *map, RBNode *x) {
    RBNode *y;
    if (!x || !x->right) return;

    y = x->right;
    x->right = y->left;
    if (y->left != NULL) {
        y->left->parent = x;
    }

    y->parent = x->parent;
    if (x->parent == NULL) {
        map->root = y;
    } else if (x == x->parent->left) {
        x->parent->left = y;
    } else {
        x->parent->right = y;
    }

    y->left = x;
    x->parent = y;
}

static void right_rotate(RBHashMap *map, RBNode *y) {
    RBNode *x;
    if (!y || !y->left) return;

    x = y->left;
    y->left = x->right;
    if (x->right != NULL) {
        x->right->parent = y;
    }

    x->parent = y->parent;
    if (y->parent == NULL) {
        map->root = x;
    } else if (y == y->parent->left) {
        y->parent->left = x;
    } else {
        y->parent->right = x;
    }

    x->right = y;
    y->parent = x;
}

static void insert_fixup(RBHashMap *map, RBNode *z) {
    while (z != map->root && z->parent != NULL && z->parent->isRed == 1) {
        RBNode *gp = z->parent->parent;
        if (!gp) break;

        if (z->parent == gp->left) {
            RBNode *uncle = gp->right;
            if (uncle != NULL && uncle->isRed == 1) {
                /* Case 1: Uncle berwarna RED -> recolor */
                z->parent->isRed = 0;
                uncle->isRed = 0;
                gp->isRed = 1;
                z = gp;
            } else {
                if (z == z->parent->right) {
                    /* Case 2: Triangle -> left rotate */
                    z = z->parent;
                    left_rotate(map, z);
                }
                /* Case 3: Line -> recolor & right rotate */
                z->parent->isRed = 0;
                gp->isRed = 1;
                right_rotate(map, gp);
            }
        } else {
            RBNode *uncle = gp->left;
            if (uncle != NULL && uncle->isRed == 1) {
                /* Case 1 simetris */
                z->parent->isRed = 0;
                uncle->isRed = 0;
                gp->isRed = 1;
                z = gp;
            } else {
                if (z == z->parent->left) {
                    /* Case 2 simetris */
                    z = z->parent;
                    right_rotate(map, z);
                }
                /* Case 3 simetris */
                z->parent->isRed = 0;
                gp->isRed = 1;
                left_rotate(map, gp);
            }
        }
    }

    if (map->root != NULL) {
        map->root->isRed = 0;
    }
}

static void destroy_subtree(RBNode *node) {
    if (!node) return;
    destroy_subtree(node->left);
    destroy_subtree(node->right);
    free(node);
}

static void inorder_collect_rec(const RBNode *node, const char *query,
                                const RBNode **out_nodes, int max_nodes,
                                int *count) {
    if (!node || *count >= max_nodes) return;

    inorder_collect_rec(node->left, query, out_nodes, max_nodes, count);

    if (*count < max_nodes) {
        if (!query || query[0] == '\0' || str_contains_ci(node->key, query)) {
            out_nodes[*count] = node;
            (*count)++;
        }
    }

    inorder_collect_rec(node->right, query, out_nodes, max_nodes, count);
}

void rb_init(RBHashMap *map) {
    if (!map) return;
    map->root = NULL;
    map->size = 0;
}

void rb_destroy(RBHashMap *map) {
    if (!map) return;
    destroy_subtree(map->root);
    map->root = NULL;
    map->size = 0;
}

int rb_insert(RBHashMap *map, const char *key, const char *arti, WordType tipe) {
    RBNode *curr;
    RBNode *parent = NULL;
    RBNode *new_node;
    int cmp = 0;

    if (!map || !key || key[0] == '\0' || !arti) return 0;

    curr = map->root;
    while (curr != NULL) {
        parent = curr;
        cmp = rb_strcasecmp(key, curr->key);
        if (cmp == 0) {
            /* Key duplikat (misal "bulan" -> "month" & "moon"): gabungkan arti */
            if (!str_contains_ci(curr->arti, arti)) {
                size_t cur_len = strlen(curr->arti);
                if (cur_len + 2 + strlen(arti) < RB_ARTI_MAX) {
                    strcat(curr->arti, ", ");
                    strcat(curr->arti, arti);
                }
            }
            if (tipe == WORD_EASTER_EGG_KWITANG) {
                curr->tipe = WORD_EASTER_EGG_KWITANG;
            }
            return 1;
        } else if (cmp < 0) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }

    new_node = create_node(key, arti, tipe);
    if (!new_node) return 0;

    new_node->parent = parent;
    if (parent == NULL) {
        map->root = new_node;
    } else if (rb_strcasecmp(new_node->key, parent->key) < 0) {
        parent->left = new_node;
    } else {
        parent->right = new_node;
    }

    map->size++;
    insert_fixup(map, new_node);
    return 1;
}

RBNode *rb_search(const RBHashMap *map, const char *key) {
    RBNode *curr;
    if (!map || !key) return NULL;

    curr = map->root;
    while (curr != NULL) {
        int cmp = rb_strcasecmp(key, curr->key);
        if (cmp == 0) {
            return curr;
        } else if (cmp < 0) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return NULL;
}

int rb_inorder_collect(const RBHashMap *map, const RBNode **out_nodes, int max_nodes) {
    int count = 0;
    if (!map || !out_nodes || max_nodes <= 0) return 0;
    inorder_collect_rec(map->root, NULL, out_nodes, max_nodes, &count);
    return count;
}

int rb_inorder_filter(const RBHashMap *map, const char *query, const RBNode **out_nodes, int max_nodes) {
    int count = 0;
    if (!map || !out_nodes || max_nodes <= 0) return 0;
    inorder_collect_rec(map->root, query, out_nodes, max_nodes, &count);
    return count;
}
