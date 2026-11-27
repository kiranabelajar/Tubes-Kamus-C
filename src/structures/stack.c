#include "stack.h"

#include <stdio.h>
#include <stdlib.h>

void stack_init(HistoryStack *stack) {
    if (!stack) return;
    stack->top = NULL;
    stack->size = 0;
}

int stack_is_empty(const HistoryStack *stack) {
    return (!stack || stack->top == NULL);
}

int stack_push(HistoryStack *stack, const char *word, int mode) {
    StackNode *node;
    if (!stack || !word || word[0] == '\0') return 0;

    node = (StackNode *)malloc(sizeof(StackNode));
    if (!node) return 0;

    snprintf(node->word, STACK_WORD_MAX, "%s", word);
    node->mode = mode;
    node->next = stack->top;
    stack->top = node;
    stack->size++;
    return 1;
}

int stack_pop(HistoryStack *stack, char *out_word, int out_size, int *out_mode) {
    StackNode *top;
    if (stack_is_empty(stack)) return 0;

    top = stack->top;
    if (out_word && out_size > 0) {
        snprintf(out_word, (size_t)out_size, "%s", top->word);
    }
    if (out_mode) {
        *out_mode = top->mode;
    }

    stack->top = top->next;
    stack->size--;
    free(top);
    return 1;
}

int stack_peek(const HistoryStack *stack, char *out_word, int out_size, int *out_mode) {
    if (stack_is_empty(stack)) return 0;
    if (out_word && out_size > 0) {
        snprintf(out_word, (size_t)out_size, "%s", stack->top->word);
    }
    if (out_mode) {
        *out_mode = stack->top->mode;
    }
    return 1;
}

void stack_clear(HistoryStack *stack) {
    StackNode *curr;
    if (!stack) return;
    curr = stack->top;
    while (curr != NULL) {
        StackNode *next = curr->next;
        free(curr);
        curr = next;
    }
    stack->top = NULL;
    stack->size = 0;
}
