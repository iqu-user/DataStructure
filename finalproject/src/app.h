#ifndef COURSE_SYSTEM_APP_H
#define COURSE_SYSTEM_APP_H

#include "types.h"

/*
 * 整个程序共享的状态。
 * 当前学期从配置文件读取后放在这里，业务函数通过 AppState 获得学期，
 * 不硬编码学期字符串。
 */
typedef struct {
    StudentTable students;
    CourseTable courses;
    Offering *offerings;
    char current_term[TERM_LEN];

    int next_selection_no;   /* 下一条选课记录的流水号，不含前缀 X */
    int next_waitlist_no;    /* 下一个候补队列编号的流水号，不含前缀 H */
} AppState;

/* 初始化哈希表，之后才能调用 fileio_load_all。成功返回 0，失败返回 -1。 */
int app_init(AppState *app);

/* 释放所有学生、课程、开课记录、候补队列和选课记录。可以重复调用。 */
void app_destroy(AppState *app);

#endif /* COURSE_SYSTEM_APP_H */
