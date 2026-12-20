#include "enrollment.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "codeset.h"
#include "course.h"
#include "offering.h"
#include "selection.h"
#include "student.h"
#include "waitlist.h"

static int belongs_to_app(const AppState *app, const Student *student, const Offering *offering)
{
    if (app == NULL || student == NULL || offering == NULL || offering->course == NULL) {
        return 0;
    }
    if (app->students.buckets == NULL || app->courses.buckets == NULL) {
        return 0;
    }
    if (student_table_find(&app->students, student->id) != student) {
        return 0;
    }
    if (offering_list_find(app->offerings, offering->id) != offering) {
        return 0;
    }
    if ((int)offering->weekday < 0 || (int)offering->weekday >= WEEK_DAYS ||
        offering->start_period < 1 || offering->end_period < offering->start_period ||
        offering->end_period > CLASS_PERIODS) {
        return 0;
    }
    return 1;
}

static int student_has_current_course(const Student *student,
                                      const char *current_term,
                                      const char *course_code,
                                      const Selection *ignore)
{
    const Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection == ignore) {
            continue;
        }
        if (selection->offering == NULL || selection->offering->course == NULL) {
            continue;
        }
        if (strcmp(selection->offering->term, current_term) == 0 &&
            strcmp(selection->offering->course->code, course_code) == 0) {
            return 1;
        }
    }
    return 0;
}

static int prerequisites_satisfied(const Student *student, const Course *course)
{
    int i;

    for (i = 0; i < course->prerequisites.count; ++i) {
        if (!codeset_contains(&student->completed_courses,
                              course->prerequisites.codes[i])) {
            return 0;
        }
    }
    return 1;
}

static int has_time_conflict(const Student *student, const Offering *offering)
{
    int period;

    for (period = offering->start_period; period <= offering->end_period; ++period) {
        if (student->timetable[offering->weekday][period - 1] != NULL) {
            return 1;
        }
    }
    return 0;
}

static void add_to_timetable(Student *student, Offering *offering)
{
    int period;

    for (period = offering->start_period; period <= offering->end_period; ++period) {
        student->timetable[offering->weekday][period - 1] = offering;
    }
}

static void remove_from_timetable(Student *student, Offering *offering)
{
    int period;

    for (period = offering->start_period; period <= offering->end_period; ++period) {
        if (student->timetable[offering->weekday][period - 1] == offering) {
            student->timetable[offering->weekday][period - 1] = NULL;
        }
    }
}

static int format_selection_id(const AppState *app, char *buffer, size_t buffer_size)
{
    int written;

    if (app == NULL || buffer == NULL || buffer_size == 0 || app->next_selection_no < 0) {
        return -1;
    }

    written = snprintf(buffer, buffer_size, "X%04d", app->next_selection_no);
    if (written < 0 || (size_t)written >= buffer_size) {
        return -1;
    }
    return 0;
}

static int format_waitlist_id(const AppState *app, char *buffer, size_t buffer_size)
{
    int written;

    if (app == NULL || buffer == NULL || buffer_size == 0 || app->next_waitlist_no < 0) {
        return -1;
    }

    written = snprintf(buffer, buffer_size, "H%03d", app->next_waitlist_no);
    if (written < 0 || (size_t)written >= buffer_size) {
        return -1;
    }
    return 0;
}

static int format_current_time(char *buffer, size_t buffer_size)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    int written;

    if (local == NULL || buffer == NULL || buffer_size == 0) {
        return -1;
    }

    written = snprintf(buffer, buffer_size, "%d/%d/%d %d:%02d",
                       local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
                       local->tm_hour, local->tm_min);
    if (written < 0 || (size_t)written >= buffer_size) {
        return -1;
    }
    return 0;
}

static int candidate_can_be_promoted(const AppState *app,
                                     const Offering *offering,
                                     const Selection *candidate)
{
    Student *student;

    if (candidate == NULL || candidate->offering != offering ||
        candidate->status != SEL_WAITLISTED || candidate->student == NULL) {
        return 0;
    }

    student = candidate->student;
    if (!belongs_to_app(app, student, offering)) {
        return 0;
    }

    if (student_has_current_course(student, app->current_term,
                                   offering->course->code, candidate)) {
        return 0;
    }
    if (!prerequisites_satisfied(student, offering->course)) {
        return 0;
    }
    if (has_time_conflict(student, offering)) {
        return 0;
    }
    if (student->current_credits + offering->course->credits > student->max_credits) {
        return 0;
    }
    return 1;
}

static void promote_waitlisted(AppState *app,
                               Offering *offering,
                               WaitlistPromotionReport *report)
{
    WaitQueue *queue = offering->wait_queue;

    if (queue == NULL) {
        return;
    }

    while (queue->head != NULL && offering->enrolled_count < offering->capacity) {
        WaitNode *head = queue->head;
        Selection *candidate = head->selection;

        if (!candidate_can_be_promoted(app, offering, candidate)) {
            report->head_blocked = 1;
            break;
        }

        head = waitlist_dequeue(queue);
        if (head == NULL) {
            break;
        }
        free(head);

        candidate->status = SEL_SELECTED;
        candidate->student->current_credits += offering->course->credits;
        add_to_timetable(candidate->student, offering);
        ++offering->enrolled_count;
        ++report->promoted_count;
    }
}

EnrollmentResult enrollment_select(AppState *app,
                                   Student *student,
                                   Offering *offering,
                                   Selection **out_selection)
{
    Selection *selection;
    char record_id[RECORD_ID_LEN];
    char select_time[TIME_STR_LEN];
    char waitlist_id[QUEUE_ID_LEN];
    WaitQueue *queue;
    Course *course;

    if (out_selection != NULL) {
        *out_selection = NULL;
    }

    if (!belongs_to_app(app, student, offering)) {
        return ENROLL_INVALID;
    }

    if (strcmp(offering->term, app->current_term) != 0) {
        return ENROLL_NOT_CURRENT_TERM;
    }

    course = offering->course;

    if (student_has_current_course(student, app->current_term, course->code, NULL)) {
        return ENROLL_SAME_COURSE;
    }

    if (!prerequisites_satisfied(student, course)) {
        return ENROLL_MISSING_PREREQUISITE;
    }

    if (has_time_conflict(student, offering)) {
        return ENROLL_TIME_CONFLICT;
    }

    if (student->current_credits + course->credits > student->max_credits) {
        return ENROLL_CREDIT_LIMIT;
    }

    if (format_selection_id(app, record_id, sizeof(record_id)) != 0 ||
        format_current_time(select_time, sizeof(select_time)) != 0) {
        return ENROLL_INVALID;
    }

    if (offering->enrolled_count >= offering->capacity) {
        queue = offering->wait_queue;
        if (queue == NULL ||
            format_waitlist_id(app, waitlist_id, sizeof(waitlist_id)) != 0) {
            return ENROLL_INVALID;
        }

        selection = calloc(1, sizeof(*selection));
        if (selection == NULL) {
            return ENROLL_NO_MEMORY;
        }

        strcpy(selection->record_id, record_id);
        selection->student = student;
        selection->offering = offering;
        strcpy(selection->select_time, select_time);
        selection->status = SEL_WAITLISTED;
        selection->grade = -1;
        selection->earned_credits = 0;

        if (selection_list_append(student, selection) != 0) {
            free(selection);
            return ENROLL_INVALID;
        }

        if (waitlist_enqueue(queue, waitlist_id, select_time, selection) == NULL) {
            selection_list_remove(student, selection);
            free(selection);
            return ENROLL_NO_MEMORY;
        }

        ++app->next_selection_no;
        ++app->next_waitlist_no;

        if (out_selection != NULL) {
            *out_selection = selection;
        }
        return ENROLL_WAITLISTED;
    }

    selection = calloc(1, sizeof(*selection));
    if (selection == NULL) {
        return ENROLL_NO_MEMORY;
    }

    strcpy(selection->record_id, record_id);
    selection->student = student;
    selection->offering = offering;
    strcpy(selection->select_time, select_time);
    selection->status = SEL_SELECTED;
    selection->grade = -1;
    selection->earned_credits = 0;

    if (selection_list_append(student, selection) != 0) {
        free(selection);
        return ENROLL_INVALID;
    }

    student->current_credits += course->credits;
    add_to_timetable(student, offering);
    ++offering->enrolled_count;
    ++app->next_selection_no;

    if (out_selection != NULL) {
        *out_selection = selection;
    }
    return ENROLL_SELECTED;
}

EnrollmentResult enrollment_drop(AppState *app,
                                 Student *student,
                                 Offering *offering,
                                 WaitlistPromotionReport *out_promotion)
{
    Selection *selection;
    Course *course;
    WaitlistPromotionReport promotion;

    promotion.promoted_count = 0;
    promotion.head_blocked = 0;

    if (out_promotion != NULL) {
        *out_promotion = promotion;
    }

    if (!belongs_to_app(app, student, offering)) {
        return ENROLL_INVALID;
    }

    if (strcmp(offering->term, app->current_term) != 0) {
        return ENROLL_NOT_CURRENT_TERM;
    }

    selection = selection_find_by_offering_status(student, offering, SEL_SELECTED);
    if (selection == NULL) {
        return ENROLL_NOT_ENROLLED;
    }

    course = offering->course;
    if (offering->enrolled_count <= 0 || student->current_credits < course->credits) {
        return ENROLL_INVALID;
    }

    if (selection_list_remove(student, selection) != 0) {
        return ENROLL_INVALID;
    }

    student->current_credits -= course->credits;
    remove_from_timetable(student, offering);
    --offering->enrolled_count;
    free(selection);

    promote_waitlisted(app, offering, &promotion);
    if (out_promotion != NULL) {
        *out_promotion = promotion;
    }

    return ENROLL_DROPPED;
}

const char *enrollment_result_message(EnrollmentResult result)
{
    switch (result) {
    case ENROLL_SELECTED:
        return "选课成功";
    case ENROLL_WAITLISTED:
        return "课程已满，已加入候补队列";
    case ENROLL_DROPPED:
        return "退课成功";
    case ENROLL_INVALID:
        return "参数无效或数据状态异常";
    case ENROLL_NOT_CURRENT_TERM:
        return "只能选择或退选当前学期的开课记录";
    case ENROLL_SAME_COURSE:
        return "本学期已经选过同一门课程的教学班";
    case ENROLL_MISSING_PREREQUISITE:
        return "先修课程尚未修完";
    case ENROLL_TIME_CONFLICT:
        return "与已选课程上课时间冲突";
    case ENROLL_CREDIT_LIMIT:
        return "超过最大可选学分";
    case ENROLL_NOT_ENROLLED:
        return "没有找到已选上的记录";
    case ENROLL_NO_MEMORY:
        return "内存不足";
    default:
        return "未知错误";
    }
}
