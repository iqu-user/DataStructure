#ifndef COURSE_SYSTEM_ENROLLMENT_H
#define COURSE_SYSTEM_ENROLLMENT_H

#include "app.h"
#include "types.h"

typedef enum {
    ENROLL_SELECTED = 0,
    ENROLL_DROPPED,
    ENROLL_FULL,
    ENROLL_INVALID,
    ENROLL_NOT_CURRENT_TERM,
    ENROLL_SAME_COURSE,
    ENROLL_MISSING_PREREQUISITE,
    ENROLL_TIME_CONFLICT,
    ENROLL_CREDIT_LIMIT,
    ENROLL_NOT_ENROLLED,
    ENROLL_NO_MEMORY
} EnrollmentResult;

/*
 * 选课入口。
 *
 * 当前步骤只处理已有空位的教学班；容量已满时返回 ENROLL_FULL，
 * 候选队列（Waitlist）的入队和自动递补在下一步接入。
 */
EnrollmentResult enrollment_select(AppState *app,
                                   Student *student,
                                   Offering *offering,
                                   Selection **out_selection);

/*
 * 退课入口。只允许退当前学期状态为“已选上”的记录。
 * 退课后释放容量；下一步会在这里接入候补队列的自动递补。
 */
EnrollmentResult enrollment_drop(AppState *app,
                                 Student *student,
                                 Offering *offering);

const char *enrollment_result_message(EnrollmentResult result);

#endif /* COURSE_SYSTEM_ENROLLMENT_H */
