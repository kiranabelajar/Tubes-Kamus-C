#ifndef QUEUE_H
#define QUEUE_H

#define QUEUE_WORD_MAX 128
#define QUEUE_ARTI_MAX 256
#define QUEUE_DEFAULT_CAP 8

typedef struct QueueNode {
    char word[QUEUE_WORD_MAX];
    char arti[QUEUE_ARTI_MAX];
    int mode; /* 0 = EN->ID, 1 = ID->EN */
    struct QueueNode *prev;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
    int size;
    int capacity;
} RecentQueue;

void queue_init(RecentQueue *queue, int capacity);
int queue_is_empty(const RecentQueue *queue);
int queue_enqueue(RecentQueue *queue, const char *word, const char *arti, int mode);
int queue_dequeue(RecentQueue *queue, char *out_word, int word_size);
void queue_clear(RecentQueue *queue);

/* Mengambil daftar node dari terbaru (rear) ke terlama (front) untuk ditampilkan di GUI */
int queue_to_array_recent_first(const RecentQueue *queue, const QueueNode **out_nodes, int max_nodes);

#endif
