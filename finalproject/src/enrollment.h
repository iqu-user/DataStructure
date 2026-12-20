#ifndef COURSE_SYSTEM_ENROLLMENT_H
#define COURSE_SYSTEM_ENROLLMENT_H

#include "app.h"
#include "types.h"

typedef enum {
    ENROLL_SELECTED = 0,
    ENROLL_WAITLISTED,
    ENROLL_DROPPED,
    ENROLL_INVALID,
    ENROLL_NOT_CURRENT_TERM,
    ENROLL_SAME_COURSE,
    ENROLL_MISSING_PREREQUISITE,
    ENROLL_TIME_CONFLICT,
    ENROLL_CREDIT_LIMIT,
    ENROLL_NOT_ENROLLED,
    ENROLL_NO_MEMORY
} EnrollmentResult;

/* 一次退课触发的候补递补结果，供后续菜单层展示。 */
typedef struct {
    int promoted_count;  /* 本次递补成功的人数 */
    int head_blocked;    /* 1 表示队首存在，但重新校验不合格，队列保持不变 */
} WaitlistPromotionReport;

/*
 * 选课入口。
 *
 * 资格校验全部通过后：
 *   - 有空位 -> 状态为已选上，返回 ENROLL_SELECTED；
 *   - 已满员 -> 建立候补中记录并加入 FIFO 队列，返回 ENROLL_WAITLISTED。
 */
EnrollmentResult enrollment_select(AppState *app,
                                   Student *student,
                                   Offering *offering,
                                   Selection **out_selection);

/*
 * 退课入口。只允许退当前学期状态为“已选上”的记录。
 * 退课后会尝试从该教学班的 FIFO 队列递补；递补前重新校验资格。
 * 递补结果（成功人数、队首是否被阻塞）通过 out_promotion 返回。
 */
EnrollmentResult enrollment_drop(AppState *app,
                                 Student *student,
                                 Offering *offering,
                                 WaitlistPromotionReport *out_promotion);

const char *enrollment_result_message(EnrollmentResult result);

#endif /* COURSE_SYSTEM_ENROLLMENT_H */
