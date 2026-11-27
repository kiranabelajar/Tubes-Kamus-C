#ifndef STACK_H
#define STACK_H

#define STACK_WORD_MAX 128

typedef struct StackNode {
    char word[STACK_WORD_MAX];
    int mode; /* 0 = EN->ID, 1 = ID->EN */
    struct StackNode *next;
} StackNode;

typedef struct {
    StackNode *top;
    int size;
} HistoryStack;

void stack_init(HistoryStack *stack);
int stack_is_empty(const HistoryStack *stack);
int stack_push(HistoryStack *stack, const char *word, int mode);
int stack_pop(HistoryStack *stack, char *out_word, int out_size, int *out_mode);
int stack_peek(const HistoryStack *stack, char *out_word, int out_size, int *out_mode);
void stack_clear(HistoryStack *stack);

#endif
