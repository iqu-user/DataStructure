#ifndef COURSE_SYSTEM_WAITLIST_H
#define COURSE_SYSTEM_WAITLIST_H

#include "types.h"

WaitQueue *wait_queue_create(void);
void wait_queue_destroy(WaitQueue *queue);
void waitlist_clear(WaitQueue *queue);

/*
 * 入队到队尾。成功返回新结点；失败返回 NULL。
 * 调用者负责保证同一个候补请求没有被重复入队。
 */
WaitNode *waitlist_enqueue(WaitQueue *queue,
                           const char *queue_id,
                           const char *enqueue_time,
                           Selection *selection);

/* 从队首出队；返回的结点由调用者释放。空队列返回 NULL。 */
WaitNode *waitlist_dequeue(WaitQueue *queue);
WaitNode *waitlist_peek(const WaitQueue *queue);
int waitlist_contains(const WaitQueue *queue, const Selection *selection);

#endif /* COURSE_SYSTEM_WAITLIST_H */
