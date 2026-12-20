#ifndef COURSE_SYSTEM_QUERY_H
#define COURSE_SYSTEM_QUERY_H

#include <stddef.h>

#include "app.h"
#include "types.h"

const char *query_weekday_name(Weekday weekday);
const char *query_status_name(SelectionStatus status);

/* 把开课记录的教学班时间格式化为“星期X 第a-b节”。 */
void query_format_schedule(const Offering *offering, char *buffer, size_t buffer_size);

/*
 * 判断某个教学班是否可以出现在“推荐可选课程”中：
 * 当前学期、有空位、未修过该课程、本学期没有同课程的选课/候补记录、
 * 先修课程满足、不与本学期已选课程冲突、学分不超过上限。
 */
int query_offering_is_recommendable(const AppState *app,
                                    const Student *student,
                                    const Offering *offering);

void query_print_students(const AppState *app);
void query_print_courses(const AppState *app);
int query_print_offerings(const AppState *app);
void query_print_student_selections(const AppState *app, const Student *student);
void query_print_waitlist(const Offering *offering);

void query_print_timetable(const AppState *app, const Student *student);
void query_print_credit_summary(const AppState *app, const Student *student);
int query_print_recommendations(const AppState *app, const Student *student);

#endif /* COURSE_SYSTEM_QUERY_H */
