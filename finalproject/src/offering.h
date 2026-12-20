#ifndef COURSE_SYSTEM_OFFERING_H
#define COURSE_SYSTEM_OFFERING_H

#include "types.h"

Offering *offering_list_find(const Offering *head, const char *id);
Offering *offering_list_remove(Offering **head, const char *id);
int offering_list_append(Offering **head, Offering *offering);
int offering_list_count(const Offering *head);

/*
 * 释放整条开课记录链表。
 * 每个 Offering 的 wait_queue 也在这里释放；wait_node 中的 Selection *
 * 只被引用、不被释放，选课记录由 AppState 的销毁流程负责。
 */
void offering_list_destroy(Offering *head);

#endif /* COURSE_SYSTEM_OFFERING_H */
