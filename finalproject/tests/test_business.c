#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"
#include "catalog.h"
#include "codeset.h"
#include "course.h"
#include "enrollment.h"
#include "fileio.h"
#include "offering.h"
#include "selection.h"
#include "student.h"
#include "waitlist.h"

static void load_app(AppState *app, ValidationReport *report)
{
    assert(app_init(app) == 0);
    assert(fileio_load_all(app, "data", report) == 0);
}

static void fill_student_input(Student *input, const char *id, const char *name, int max_credits)
{
    memset(input, 0, sizeof(*input));
    snprintf(input->id, sizeof(input->id), "%s", id);
    snprintf(input->name, sizeof(input->name), "%s", name);
    snprintf(input->gender, sizeof(input->gender), "%s", "男");
    snprintf(input->major, sizeof(input->major), "%s", "测试专业");
    snprintf(input->class_name, sizeof(input->class_name), "%s", "测试2401");
    input->grade = 2024;
    input->max_credits = max_credits;
}

static Student *add_test_student(AppState *app, const char *id, int max_credits)
{
    Student input;
    Student *student;

    fill_student_input(&input, id, "测试学生", max_credits);
    assert(catalog_student_add(app, &input) == CATALOG_OK);

    student = student_table_find(&app->students, id);
    assert(student != NULL);
    return student;
}

static void fill_course_input(Course *input, const char *code, const char *name,
                              int credits, const char *term)
{
    memset(input, 0, sizeof(*input));
    snprintf(input->code, sizeof(input->code), "%s", code);
    snprintf(input->name, sizeof(input->name), "%s", name);
    snprintf(input->type, sizeof(input->type), "%s", "测试课程");
    input->credits = credits;
    snprintf(input->term, sizeof(input->term), "%s", term);
}

static Offering *add_test_offering(AppState *app, const char *id, const char *course_code,
                                  Weekday weekday, int start_period, int end_period,
                                  int capacity)
{
    Offering *offering = calloc(1, sizeof(*offering));
    Offering *result;

    assert(offering != NULL);
    snprintf(offering->id, sizeof(offering->id), "%s", id);
    offering->course = course_table_find(&app->courses, course_code);
    assert(offering->course != NULL);
    offering->capacity = capacity;
    offering->weekday = weekday;
    offering->start_period = start_period;
    offering->end_period = end_period;
    offering->enrolled_count = 0;
    snprintf(offering->teacher, sizeof(offering->teacher), "%s", "测试教师");
    snprintf(offering->term, sizeof(offering->term), "%s", app->current_term);
    offering->wait_queue = wait_queue_create();
    assert(offering->wait_queue != NULL);

    assert(offering_list_append(&app->offerings, offering) == 0);
    result = offering_list_find(app->offerings, id);
    assert(result == offering);
    return offering;
}

static Selection *find_selection_by_course_status(const Student *student,
                                                  const char *course_code,
                                                  SelectionStatus status)
{
    Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->status == status &&
            selection->offering != NULL &&
            selection->offering->course != NULL &&
            strcmp(selection->offering->course->code, course_code) == 0) {
            return selection;
        }
    }
    return NULL;
}

static int count_current_selected_course(const Student *student,
                                         const char *current_term,
                                         const char *course_code)
{
    Selection *selection;
    int count = 0;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->status == SEL_SELECTED &&
            selection->offering != NULL &&
            selection->offering->course != NULL &&
            strcmp(selection->offering->term, current_term) == 0 &&
            strcmp(selection->offering->course->code, course_code) == 0) {
            ++count;
        }
    }
    return count;
}

static void test_catalog_management(void)
{
    AppState app;
    ValidationReport report;
    Student input;
    Student *student;
    Course course_input;
    Course *course;

    load_app(&app, &report);

    fill_student_input(&input, "T100000001", "新学生", 30);
    assert(catalog_student_add(&app, &input) == CATALOG_OK);
    assert(app.students.size == 51);
    assert(catalog_student_add(&app, &input) == CATALOG_ERR_DUPLICATE);

    student = student_table_find(&app.students, "T100000001");
    assert(student != NULL);
    assert(student->earned_credits == 0);
    assert(student->current_credits == 0);
    assert(student->completed_courses.count == 0);
    assert(student->selections == NULL);

    fill_student_input(&input, "IGNORED", "改名学生", 25);
    assert(catalog_student_update(&app, "T100000001", &input) == CATALOG_OK);
    assert(strcmp(student->name, "改名学生") == 0);
    assert(student->max_credits == 25);
    assert(student->earned_credits == 0);
    assert(student->current_credits == 0);

    assert(catalog_student_update(&app, "NO_SUCH_ID", &input) == CATALOG_ERR_NOT_FOUND);

    fill_student_input(&input, "x", "降低上限", 5);
    assert(catalog_student_update(&app, "2024210001", &input) == CATALOG_ERR_INVALID);

    assert(catalog_student_delete(&app, "2024210001") == CATALOG_ERR_IN_USE);
    assert(catalog_student_delete(&app, "T100000001") == CATALOG_OK);
    assert(student_table_find(&app.students, "T100000001") == NULL);
    assert(catalog_student_delete(&app, "T100000001") == CATALOG_ERR_NOT_FOUND);

    fill_course_input(&course_input, "C900", "测试课程", 3, app.current_term);
    assert(codeset_add(&course_input.prerequisites, "C003") == 0);
    assert(catalog_course_add(&app, &course_input) == CATALOG_OK);
    assert(catalog_course_add(&app, &course_input) == CATALOG_ERR_DUPLICATE);

    fill_course_input(&course_input, "IGNORED", "测试课程改", 4, app.current_term);
    assert(codeset_add(&course_input.prerequisites, "C002") == 0);
    assert(catalog_course_update(&app, "C900", &course_input) == CATALOG_OK);
    course = course_table_find(&app.courses, "C900");
    assert(course != NULL);
    assert(strcmp(course->name, "测试课程改") == 0);
    assert(course->credits == 4);
    assert(course->prerequisites.count == 1);
    assert(strcmp(course->prerequisites.codes[0], "C002") == 0);

    fill_course_input(&course_input, "C901", "测试课程B", 2, app.current_term);
    assert(codeset_add(&course_input.prerequisites, "C900") == 0);
    assert(catalog_course_add(&app, &course_input) == CATALOG_OK);
    assert(catalog_course_delete(&app, "C900") == CATALOG_ERR_IN_USE);
    assert(catalog_course_delete(&app, "C901") == CATALOG_OK);

    student = add_test_student(&app, "T100000002", 30);
    assert(codeset_add(&student->completed_courses, "C900") == 0);
    assert(catalog_course_delete(&app, "C900") == CATALOG_ERR_IN_USE);
    assert(catalog_student_delete(&app, "T100000002") == CATALOG_OK);

    assert(catalog_course_delete(&app, "C900") == CATALOG_OK);
    assert(catalog_course_delete(&app, "C900") == CATALOG_ERR_NOT_FOUND);

    assert(catalog_course_delete(&app, "C014") == CATALOG_ERR_IN_USE);
    assert(catalog_course_delete(&app, "C004") == CATALOG_ERR_IN_USE);

    fill_course_input(&course_input, "C902", "自先修", 2, app.current_term);
    assert(codeset_add(&course_input.prerequisites, "C902") == 0);
    assert(catalog_course_add(&app, &course_input) == CATALOG_ERR_INVALID);

    fill_course_input(&course_input, "C903", "未知先修", 2, app.current_term);
    assert(codeset_add(&course_input.prerequisites, "C999") == 0);
    assert(catalog_course_add(&app, &course_input) == CATALOG_ERR_INVALID);

    app_destroy(&app);
    puts("PASS catalog_management");
}

static void test_course_modification_rules(void)
{
    AppState app;
    ValidationReport report;
    Student *history_student;
    Student *current_student;
    Selection *history_selection;
    Selection *current_selection;
    Course *c004;
    Course course_input;
    Offering *k005;
    Student *student;
    int history_earned_before;
    int history_grade_before;
    int history_earned_record_before;
    int current_credits_before;
    int selected_c004_count;
    EnrollmentResult result;

    load_app(&app, &report);

    history_student = student_table_find(&app.students, "2024210001");
    current_student = student_table_find(&app.students, "2025210002");
    c004 = course_table_find(&app.courses, "C004");
    k005 = offering_list_find(app.offerings, "K005");
    assert(history_student != NULL);
    assert(current_student != NULL);
    assert(c004 != NULL);
    assert(k005 != NULL);

    history_selection = find_selection_by_course_status(history_student, "C004", SEL_COMPLETED);
    current_selection = selection_find_by_offering_status(current_student, k005, SEL_SELECTED);
    assert(history_selection != NULL);
    assert(current_selection != NULL);
    assert(c004->credits == 4);

    history_earned_before = history_student->earned_credits;
    history_grade_before = history_selection->grade;
    history_earned_record_before = history_selection->earned_credits;
    current_credits_before = current_student->current_credits;
    selected_c004_count = count_current_selected_course(current_student, app.current_term, "C004");
    assert(selected_c004_count >= 1);

    course_input = *c004;
    course_input.credits = 5;
    assert(catalog_course_update(&app, "C004", &course_input) == CATALOG_OK);
    assert(c004->credits == 5);

    assert(history_student->earned_credits == history_earned_before);
    assert(history_selection->grade == history_grade_before);
    assert(history_selection->earned_credits == history_earned_record_before);
    assert(codeset_contains(&history_student->completed_courses, "C004"));

    assert(current_student->current_credits ==
           current_credits_before + selected_c004_count * (5 - 4));

    course_input = *c004;
    codeset_clear(&course_input.prerequisites);
    assert(codeset_add(&course_input.prerequisites, "C002") == 0);
    assert(catalog_course_update(&app, "C004", &course_input) == CATALOG_OK);
    assert(c004->prerequisites.count == 1);
    assert(strcmp(c004->prerequisites.codes[0], "C002") == 0);
    assert(selection_find_by_offering_status(current_student, k005, SEL_SELECTED) != NULL);

    student = add_test_student(&app, "T300000001", 30);
    assert(codeset_add(&student->completed_courses, "C003") == 0);
    result = enrollment_select(&app, student, k005, NULL);
    assert(result == ENROLL_MISSING_PREREQUISITE);
    assert(student->selections == NULL);

    student = add_test_student(&app, "T300000002", 30);
    assert(codeset_add(&student->completed_courses, "C002") == 0);
    assert(codeset_add(&student->completed_courses, "C003") == 0);
    result = enrollment_select(&app, student, k005, NULL);
    assert(result == ENROLL_SELECTED);
    assert(student->current_credits == 5);

    app_destroy(&app);
    puts("PASS course_modification_rules");
}

static void test_enrollment_rules(void)
{
    AppState app;
    ValidationReport report;
    Student *student;
    Student *student_two;
    Student *student_three;
    Student *student_four;
    Student *student_five;
    Student *student_six;
    Student *student_seven;
    Offering *k001;
    Offering *k005;
    Offering *k006;
    Offering *k101;
    Offering *test_offering;
    Selection *created;
    Selection sentinel;
    EnrollmentResult result;

    load_app(&app, &report);

    k001 = offering_list_find(app.offerings, "K001");
    k005 = offering_list_find(app.offerings, "K005");
    k006 = offering_list_find(app.offerings, "K006");
    k101 = offering_list_find(app.offerings, "K101");
    assert(k001 != NULL);
    assert(k005 != NULL);
    assert(k006 != NULL);
    assert(k101 != NULL);

    student = add_test_student(&app, "T200000001", 30);
    created = NULL;
    result = enrollment_select(&app, student, k001, &created);
    assert(result == ENROLL_SELECTED);
    assert(created != NULL);
    assert(strcmp(created->record_id, "X0406") == 0);
    assert(created->status == SEL_SELECTED);
    assert(created->grade == -1);
    assert(created->earned_credits == 0);
    assert(created->select_time[0] != '\0');
    assert(strcmp(app.current_term, "2026-2027-1") == 0);
    assert(app.next_selection_no == 407);
    assert(student->current_credits == 3);
    assert(student->timetable[WEEKDAY_MON][0] == k001);
    assert(student->timetable[WEEKDAY_MON][1] == k001);
    assert(k001->enrolled_count == 7);

    assert(enrollment_drop(&app, student, k001) == ENROLL_DROPPED);
    assert(student->current_credits == 0);
    assert(student->timetable[WEEKDAY_MON][0] == NULL);
    assert(student->timetable[WEEKDAY_MON][1] == NULL);
    assert(k001->enrolled_count == 6);
    assert(selection_find_by_offering_status(student, k001, SEL_SELECTED) == NULL);
    assert(app.next_selection_no == 407);
    assert(enrollment_drop(&app, student, k001) == ENROLL_NOT_ENROLLED);

    student_two = add_test_student(&app, "T200000002", 30);
    assert(enrollment_select(&app, student_two, k005, NULL) == ENROLL_MISSING_PREREQUISITE);

    student_three = add_test_student(&app, "T200000003", 30);
    assert(codeset_add(&student_three->completed_courses, "C003") == 0);
    assert(enrollment_select(&app, student_three, k005, NULL) == ENROLL_SELECTED);
    assert(enrollment_select(&app, student_three, k006, NULL) == ENROLL_SAME_COURSE);
    assert(student_three->current_credits == 4);
    assert(k006->wait_queue->count == 6);
    assert(enrollment_drop(&app, student_three, k005) == ENROLL_DROPPED);

    student_four = add_test_student(&app, "T200000004", 30);
    assert(codeset_add(&student_four->completed_courses, "C003") == 0);
    {
        int before = app.next_selection_no;
        memset(&sentinel, 0, sizeof(sentinel));
        created = &sentinel;
        assert(enrollment_select(&app, student_four, k006, &created) == ENROLL_FULL);
        assert(created == NULL);
        assert(app.next_selection_no == before);
        assert(student_four->selections == NULL);
        assert(k006->wait_queue->count == 6);
    }

    student_five = add_test_student(&app, "T200000005", 2);
    assert(enrollment_select(&app, student_five, k001, NULL) == ENROLL_CREDIT_LIMIT);
    assert(student_five->current_credits == 0);

    student_six = add_test_student(&app, "T200000006", 30);
    assert(enrollment_select(&app, student_six, k001, NULL) == ENROLL_SELECTED);
    test_offering = add_test_offering(&app, "K900", "C002", WEEKDAY_MON, 1, 2, 30);
    assert(enrollment_select(&app, student_six, test_offering, NULL) == ENROLL_TIME_CONFLICT);
    assert(student_six->current_credits == 3);
    assert(test_offering->enrolled_count == 0);

    student_seven = add_test_student(&app, "T200000007", 30);
    assert(enrollment_select(&app, student_seven, k101, NULL) == ENROLL_NOT_CURRENT_TERM);

    app_destroy(&app);
    puts("PASS enrollment_rules");
}

int main(void)
{
    test_catalog_management();
    test_course_modification_rules();
    test_enrollment_rules();
    puts("ALL BUSINESS TESTS PASSED");
    return 0;
}
