#include "queue.h"
#include "rb_hashmap.h"

#include <stdio.h>
#include <stdlib.h>

static void unlink_node(RecentQueue *queue, QueueNode *node) {
    if (!queue || !node) return;

    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        queue->front = node->next;
    }

    if (node->next != NULL) {
        node->next->prev = node->prev;
    } else {
        queue->rear = node->prev;
    }

    queue->size--;
    free(node);
}

void queue_init(RecentQueue *queue, int capacity) {
    if (!queue) return;
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
    queue->capacity = (capacity > 0) ? capacity : QUEUE_DEFAULT_CAP;
}

int queue_is_empty(const RecentQueue *queue) {
    return (!queue || queue->front == NULL);
}

int queue_enqueue(RecentQueue *queue, const char *word, const char *arti, int mode) {
    QueueNode *curr;
    QueueNode *node;

    if (!queue || !word || word[0] == '\0' || !arti) return 0;

    /* Jika kata yang sama pada mode yang sama sudah ada, pindahkan ke rear */
    curr = queue->front;
    while (curr != NULL) {
        QueueNode *next = curr->next;
        if (curr->mode == mode && rb_strcasecmp(curr->word, word) == 0) {
            unlink_node(queue, curr);
            break;
        }
        curr = next;
    }

    /* Jika penuh, dequeue elemen paling lama (front) */
    while (queue->size >= queue->capacity && queue->front != NULL) {
        queue_dequeue(queue, NULL, 0);
    }

    node = (QueueNode *)malloc(sizeof(QueueNode));
    if (!node) return 0;

    snprintf(node->word, QUEUE_WORD_MAX, "%s", word);
    snprintf(node->arti, QUEUE_ARTI_MAX, "%s", arti);
    node->mode = mode;
    node->prev = queue->rear;
    node->next = NULL;

    if (queue->rear != NULL) {
        queue->rear->next = node;
    } else {
        queue->front = node;
    }
    queue->rear = node;
    queue->size++;
    return 1;
}

int queue_dequeue(RecentQueue *queue, char *out_word, int word_size) {
    QueueNode *front;
    if (queue_is_empty(queue)) return 0;

    front = queue->front;
    if (out_word && word_size > 0) {
        snprintf(out_word, (size_t)word_size, "%s", front->word);
    }

    unlink_node(queue, front);
    return 1;
}

void queue_clear(RecentQueue *queue) {
    QueueNode *curr;
    if (!queue) return;

    curr = queue->front;
    while (curr != NULL) {
        QueueNode *next = curr->next;
        free(curr);
        curr = next;
    }
    queue->front = NULL;
    queue->rear = NULL;
    queue->size = 0;
}

int queue_to_array_recent_first(const RecentQueue *queue, const QueueNode **out_nodes, int max_nodes) {
    const QueueNode *curr;
    int count = 0;
    if (!queue || !out_nodes || max_nodes <= 0) return 0;

    curr = queue->rear;
    while (curr != NULL && count < max_nodes) {
        out_nodes[count++] = curr;
        curr = curr->prev;
    }
    return count;
}
