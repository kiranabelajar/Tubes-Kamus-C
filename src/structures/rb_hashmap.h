#ifndef RB_HASHMAP_H
#define RB_HASHMAP_H

#define RB_KEY_MAX 128
#define RB_ARTI_MAX 256

typedef enum {
    WORD_NORMAL = 0,
    WORD_EASTER_EGG_KWITANG = 1
} WordType;

typedef struct RBNode {
    char key[RB_KEY_MAX];
    char arti[RB_ARTI_MAX];
    WordType tipe;
    int isRed; /* 1 = Red, 0 = Black */
    struct RBNode *left;
    struct RBNode *right;
    struct RBNode *parent;
} RBNode;

typedef struct {
    RBNode *root;
    int size;
} RBHashMap;

/* Portable case-insensitive ASCII string comparison */
int rb_strcasecmp(const char *a, const char *b);

/* Inisialisasi dan penghapusan Red-Black Tree Hashmap */
void rb_init(RBHashMap *map);
void rb_destroy(RBHashMap *map);

/* Operasi utama: Insert, Search, dan In-Order Traversal */
int rb_insert(RBHashMap *map, const char *key, const char *arti, WordType tipe);
RBNode *rb_search(const RBHashMap *map, const char *key);

/* Mengumpulkan seluruh node terurut A-Z menggunakan BST In-Order Traversal */
int rb_inorder_collect(const RBHashMap *map, const RBNode **out_nodes, int max_nodes);

/* Mengumpulkan node yang key-nya mengandung query (case-insensitive) via In-Order Traversal */
int rb_inorder_filter(const RBHashMap *map, const char *query, const RBNode **out_nodes, int max_nodes);

#endif
