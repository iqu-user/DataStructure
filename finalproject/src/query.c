#include "query.h"

#include <stdio.h>
#include <string.h>

#include "codeset.h"
#include "course.h"
#include "offering.h"
#include "student.h"
#include "waitlist.h"

static const char *const WEEKDAY_NAMES[WEEK_DAYS] = {
    "星期一", "星期二", "星期三", "星期四", "星期五", "星期六", "星期日"
};

const char *query_weekday_name(Weekday weekday)
{
    if ((int)weekday < 0 || (int)weekday >= WEEK_DAYS) {
        return "未知";
    }
    return WEEKDAY_NAMES[weekday];
}

const char *query_status_name(SelectionStatus status)
{
    switch (status) {
    case SEL_COMPLETED:
        return "已完成";
    case SEL_SELECTED:
        return "已选上";
    case SEL_WAITLISTED:
        return "候补中";
    default:
        return "未知";
    }
}

void query_format_schedule(const Offering *offering, char *buffer, size_t buffer_size)
{
    if (buffer == NULL || buffer_size == 0) {
        return;
    }
    buffer[0] = '\0';
    if (offering == NULL) {
        return;
    }
    if (offering->start_period == offering->end_period) {
        snprintf(buffer, buffer_size, "%s 第%d节",
                 query_weekday_name(offering->weekday), offering->start_period);
    } else {
        snprintf(buffer, buffer_size, "%s 第%d-%d节",
                 query_weekday_name(offering->weekday),
                 offering->start_period, offering->end_period);
    }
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

int query_offering_is_recommendable(const AppState *app,
                                    const Student *student,
                                    const Offering *offering)
{
    const Selection *selection;
    int period;

    if (app == NULL || student == NULL || offering == NULL || offering->course == NULL) {
        return 0;
    }
    if (strcmp(offering->term, app->current_term) != 0) {
        return 0;
    }
    if (offering->enrolled_count >= offering->capacity) {
        return 0;
    }
    if (codeset_contains(&student->completed_courses, offering->course->code)) {
        return 0;
    }

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->offering == NULL || selection->offering->course == NULL) {
            continue;
        }
        if (strcmp(selection->offering->term, app->current_term) == 0 &&
            strcmp(selection->offering->course->code, offering->course->code) == 0) {
            return 0;
        }
    }

    if (!prerequisites_satisfied(student, offering->course)) {
        return 0;
    }

    for (period = offering->start_period; period <= offering->end_period; ++period) {
        if (student->timetable[offering->weekday][period - 1] != NULL) {
            return 0;
        }
    }

    if (student->current_credits + offering->course->credits > student->max_credits) {
        return 0;
    }

    return 1;
}

static void print_student(Student *student, void *context)
{
    (void)context;
    printf("%s | %s | %s | %s | %s | %d级 | 已修 %d 学分 | 本学期 %d/%d 学分 | 已修课程 %d 门\n",
           student->id, student->name, student->gender, student->major,
           student->class_name, student->grade, student->earned_credits,
           student->current_credits, student->max_credits,
           student->completed_courses.count);
}

void query_print_students(const AppState *app)
{
    if (app == NULL) {
        return;
    }
    printf("\n===== 学生列表（共 %d 人）=====\n", app->students.size);
    student_table_for_each(&app->students, print_student, NULL);
}

static void print_course(Course *course, void *context)
{
    char prerequisites[256];

    (void)context;
    if (codeset_to_string(&course->prerequisites, prerequisites,
                          sizeof(prerequisites)) != 0) {
        snprintf(prerequisites, sizeof(prerequisites), "（先修列表过长）");
    }
    printf("%s | %s | %s | %d 学分 | 开课学期 %s | 先修：%s\n",
           course->code, course->name, course->type, course->credits,
           course->term, prerequisites[0] == '\0' ? "无" : prerequisites);
}

void query_print_courses(const AppState *app)
{
    if (app == NULL) {
        return;
    }
    printf("\n===== 课程目录（共 %d 门）=====\n", app->courses.size);
    course_table_for_each(&app->courses, print_course, NULL);
}

int query_print_offerings(const AppState *app)
{
    const Offering *offering;
    int count = 0;

    if (app == NULL) {
        return 0;
    }

    printf("\n===== 开课记录（当前学期 %s）=====\n", app->current_term);
    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        char schedule[96];
        int waiting = offering->wait_queue != NULL ? offering->wait_queue->count : 0;

        query_format_schedule(offering, schedule, sizeof(schedule));
        printf("%s | %s %s | %s | %s | 已选 %d/%d | 候补 %d | %s%s\n",
               offering->id, offering->course->code, offering->course->name,
               offering->teacher, schedule, offering->enrolled_count, offering->capacity,
               waiting, offering->term,
               offering->enrolled_count >= offering->capacity ? " [已满]" : "");
        ++count;
    }
    if (count == 0) {
        printf("暂无开课记录。\n");
    }
    return count;
}

void query_print_student_selections(const AppState *app, const Student *student)
{
    const Selection *selection;

    (void)app;
    if (student == NULL) {
        return;
    }

    printf("\n===== 选课记录：%s %s =====\n", student->id, student->name);
    if (student->selections == NULL) {
        printf("暂无选课记录。\n");
        return;
    }

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->offering == NULL || selection->offering->course == NULL) {
            continue;
        }
        printf("[%s] %s | %s | %s %s | %s | 成绩 %d | 获得学分 %d | 选课时间 %s\n",
               query_status_name(selection->status), selection->record_id,
               selection->offering->id, selection->offering->course->code,
               selection->offering->course->name, selection->offering->term,
               selection->grade, selection->earned_credits, selection->select_time);
    }
}

void query_print_waitlist(const Offering *offering)
{
    const WaitNode *node;
    int position = 0;

    if (offering == NULL) {
        return;
    }

    printf("\n===== %s（%s）候补队列 =====\n", offering->id, offering->course->name);
    node = offering->wait_queue != NULL ? offering->wait_queue->head : NULL;
    if (node == NULL) {
        printf("候补队列为空。\n");
        return;
    }

    while (node != NULL) {
        ++position;
        if (node->selection != NULL && node->selection->student != NULL) {
            printf("第 %d 位 | %s | %s %s | 入队时间 %s | 状态 %s\n",
                   position, node->queue_id, node->selection->student->id,
                   node->selection->student->name, node->enqueue_time,
                   query_status_name(node->selection->status));
        } else {
            printf("第 %d 位 | %s | 记录缺失\n", position, node->queue_id);
        }
        node = node->next;
    }
}

void query_print_timetable(const AppState *app, const Student *student)
{
    int day;

    if (app == NULL || student == NULL) {
        return;
    }

    printf("\n===== 课表：%s %s（%s）=====\n",
           student->id, student->name, app->current_term);
    for (day = 0; day < WEEK_DAYS; ++day) {
        int period = 0;
        int printed = 0;

        printf("%s：", query_weekday_name((Weekday)day));
        while (period < CLASS_PERIODS) {
            Offering *offering = student->timetable[day][period];
            int start = period;
            int end;

            if (offering == NULL) {
                ++period;
                continue;
            }
            while (period + 1 < CLASS_PERIODS &&
                   student->timetable[day][period + 1] == offering) {
                ++period;
            }
            end = period;
            if (printed) {
                printf("；");
            }
            printf("第%d-%d节 %s %s %s（%s）",
                   start + 1, end + 1, offering->id, offering->course->code,
                   offering->course->name, offering->teacher);
            printed = 1;
            ++period;
        }
        if (!printed) {
            printf("无课");
        }
        printf("\n");
    }
}

void query_print_credit_summary(const AppState *app, const Student *student)
{
    const Selection *selection;
    int completed_count = 0;
    int selected_count = 0;
    int waitlisted_count = 0;

    if (app == NULL || student == NULL) {
        return;
    }

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->status == SEL_COMPLETED) {
            ++completed_count;
        } else if (selection->status == SEL_SELECTED) {
            ++selected_count;
        } else if (selection->status == SEL_WAITLISTED) {
            ++waitlisted_count;
        }
    }

    printf("\n===== 学分统计：%s %s（%s）=====\n",
           student->id, student->name, app->current_term);
    printf("本学期已选学分：%d / %d\n", student->current_credits, student->max_credits);
    printf("已获得学分：%d\n", student->earned_credits);
    printf("已修课程数：%d 门\n", student->completed_courses.count);
    printf("选课记录：已完成 %d 条，已选上 %d 条，候补中 %d 条\n",
           completed_count, selected_count, waitlisted_count);
}

int query_print_recommendations(const AppState *app, const Student *student)
{
    const Offering *offering;
    int count = 0;

    if (app == NULL || student == NULL) {
        return 0;
    }

    printf("\n===== 推荐可选课程：%s %s（只看有空位的教学班）=====\n",
           student->id, student->name);
    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        char schedule[96];

        if (!query_offering_is_recommendable(app, student, offering)) {
            continue;
        }
        query_format_schedule(offering, schedule, sizeof(schedule));
        printf("%s | %s %s | %d 学分 | %s | %s | 余量 %d\n",
               offering->id, offering->course->code, offering->course->name,
               offering->course->credits, offering->teacher, schedule,
               offering->capacity - offering->enrolled_count);
        ++count;
    }

    if (count == 0) {
        printf("当前没有满足直接选课条件的教学班。\n");
    } else {
        printf("共推荐 %d 个教学班。\n", count);
    }
    return count;
}
