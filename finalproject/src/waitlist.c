#include "waitlist.h"

#include <stdlib.h>
#include <string.h>

WaitQueue *wait_queue_create(void)
{
    return calloc(1, sizeof(WaitQueue));
}

void waitlist_clear(WaitQueue *queue)
{
    WaitNode *current;

    if (queue == NULL) {
        return;
    }

    current = queue->head;
    while (current != NULL) {
        WaitNode *next = current->next;
        free(current);
        current = next;
    }

    queue->head = NULL;
    queue->tail = NULL;
    queue->count = 0;
}

void wait_queue_destroy(WaitQueue *queue)
{
    if (queue == NULL) {
        return;
    }
    waitlist_clear(queue);
    free(queue);
}

WaitNode *waitlist_enqueue(WaitQueue *queue,
                           const char *queue_id,
                           const char *enqueue_time,
                           Selection *selection)
{
    WaitNode *node;

    if (queue == NULL || queue_id == NULL || queue_id[0] == '\0' ||
        enqueue_time == NULL || enqueue_time[0] == '\0' || selection == NULL) {
        return NULL;
    }

    if (strlen(queue_id) >= QUEUE_ID_LEN || strlen(enqueue_time) >= TIME_STR_LEN) {
        return NULL;
    }

    node = calloc(1, sizeof(*node));
    if (node == NULL) {
        return NULL;
    }

    memcpy(node->queue_id, queue_id, strlen(queue_id) + 1);
    memcpy(node->enqueue_time, enqueue_time, strlen(enqueue_time) + 1);
    node->selection = selection;
    node->next = NULL;

    if (queue->tail != NULL) {
        queue->tail->next = node;
    } else {
        queue->head = node;
    }
    queue->tail = node;
    ++queue->count;
    return node;
}

WaitNode *waitlist_dequeue(WaitQueue *queue)
{
    WaitNode *node;

    if (queue == NULL || queue->head == NULL) {
        return NULL;
    }

    node = queue->head;
    queue->head = node->next;
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    node->next = NULL;
    --queue->count;
    return node;
}

WaitNode *waitlist_peek(const WaitQueue *queue)
{
    if (queue == NULL) {
        return NULL;
    }
    return queue->head;
}

int waitlist_contains(const WaitQueue *queue, const Selection *selection)
{
    WaitNode *current;

    if (queue == NULL || selection == NULL) {
        return 0;
    }

    for (current = queue->head; current != NULL; current = current->next) {
        if (current->selection == selection) {
            return 1;
        }
    }
    return 0;
}
