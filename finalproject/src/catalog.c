#include "catalog.h"

#include <stdlib.h>
#include <string.h>

#include "codeset.h"
#include "course.h"
#include "offering.h"
#include "student.h"
#include "waitlist.h"

static int copy_checked(char *destination, size_t destination_size, const char *source)
{
    size_t i;

    if (destination == NULL || source == NULL || destination_size == 0) {
        return 0;
    }

    for (i = 0; i < destination_size; ++i) {
        if (source[i] == '\0') {
            if (i == 0) {
                return 0;
            }
            memcpy(destination, source, i + 1);
            return 1;
        }
    }
    return 0;
}

static int build_student_fields(Student *target, const Student *input, int include_id)
{
    if (target == NULL || input == NULL) {
        return 0;
    }

    memset(target, 0, sizeof(*target));

    if (include_id && !copy_checked(target->id, sizeof(target->id), input->id)) {
        return 0;
    }
    if (!copy_checked(target->name, sizeof(target->name), input->name) ||
        !copy_checked(target->gender, sizeof(target->gender), input->gender) ||
        !copy_checked(target->major, sizeof(target->major), input->major) ||
        !copy_checked(target->class_name, sizeof(target->class_name), input->class_name) ||
        input->grade <= 0 || input->max_credits <= 0) {
        return 0;
    }

    target->grade = input->grade;
    target->max_credits = input->max_credits;
    return 1;
}

static int validate_prerequisites(const CourseTable *courses,
                                  const char *course_code,
                                  const CodeSet *prerequisites)
{
    int i;
    int j;

    if (prerequisites->count < 0 || prerequisites->count > MAX_CODE_SET) {
        return 0;
    }

    for (i = 0; i < prerequisites->count; ++i) {
        const char *code = prerequisites->codes[i];

        if (code[0] == '\0' || strlen(code) >= COURSE_CODE_LEN ||
            strcmp(code, course_code) == 0) {
            return 0;
        }
        if (course_table_find(courses, code) == NULL) {
            return 0;
        }
        for (j = 0; j < i; ++j) {
            if (strcmp(prerequisites->codes[j], code) == 0) {
                return 0;
            }
        }
    }
    return 1;
}

static int build_course_fields(Course *target, const Course *input, const CourseTable *courses,
                               int include_code)
{
    if (target == NULL || input == NULL || courses == NULL) {
        return 0;
    }

    memset(target, 0, sizeof(*target));

    if (include_code && !copy_checked(target->code, sizeof(target->code), input->code)) {
        return 0;
    }
    if (!copy_checked(target->name, sizeof(target->name), input->name) ||
        !copy_checked(target->type, sizeof(target->type), input->type) ||
        input->credits <= 0 ||
        !copy_checked(target->term, sizeof(target->term), input->term) ||
        !validate_prerequisites(courses, target->code, &input->prerequisites)) {
        return 0;
    }

    target->credits = input->credits;
    target->prerequisites = input->prerequisites;
    return 1;
}

typedef struct {
    AppState *app;
} CreditRecalcContext;

static void recalculate_student_current_credits(Student *student, void *context)
{
    CreditRecalcContext *ctx = (CreditRecalcContext *)context;
    int credits = 0;
    Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->status == SEL_SELECTED &&
            selection->offering != NULL &&
            strcmp(selection->offering->term, ctx->app->current_term) == 0) {
            credits += selection->offering->course->credits;
        }
    }
    student->current_credits = credits;
}

typedef struct {
    const char *code;
    int found;
} CourseReferenceContext;

static void check_course_prerequisite_reference(Course *course, void *context)
{
    CourseReferenceContext *ctx = (CourseReferenceContext *)context;
    if (codeset_contains(&course->prerequisites, ctx->code)) {
        ctx->found = 1;
    }
}

static void check_student_completed_reference(Student *student, void *context)
{
    CourseReferenceContext *ctx = (CourseReferenceContext *)context;
    if (codeset_contains(&student->completed_courses, ctx->code)) {
        ctx->found = 1;
    }
}

CatalogResult catalog_student_add(AppState *app, const Student *input)
{
    Student fields;
    Student *student;
    TableResult result;

    if (app == NULL || input == NULL || !build_student_fields(&fields, input, 1)) {
        return CATALOG_ERR_INVALID;
    }

    if (student_table_find(&app->students, fields.id) != NULL) {
        return CATALOG_ERR_DUPLICATE;
    }

    student = calloc(1, sizeof(*student));
    if (student == NULL) {
        return CATALOG_ERR_NO_MEMORY;
    }

    *student = fields;
    result = student_table_insert(&app->students, student);
    if (result == TABLE_DUPLICATE) {
        free(student);
        return CATALOG_ERR_DUPLICATE;
    }
    if (result != TABLE_OK) {
        free(student);
        return CATALOG_ERR_NO_MEMORY;
    }

    return CATALOG_OK;
}

CatalogResult catalog_student_update(AppState *app, const char *id, const Student *input)
{
    Student fields;
    Student *student;

    if (app == NULL || id == NULL || input == NULL) {
        return CATALOG_ERR_INVALID;
    }

    student = student_table_find(&app->students, id);
    if (student == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    if (!build_student_fields(&fields, input, 0)) {
        return CATALOG_ERR_INVALID;
    }
    if (fields.max_credits < student->current_credits) {
        return CATALOG_ERR_INVALID;
    }

    strcpy(student->name, fields.name);
    strcpy(student->gender, fields.gender);
    strcpy(student->major, fields.major);
    strcpy(student->class_name, fields.class_name);
    student->grade = fields.grade;
    student->max_credits = fields.max_credits;

    return CATALOG_OK;
}

CatalogResult catalog_student_delete(AppState *app, const char *id)
{
    Student *student;

    if (app == NULL || id == NULL) {
        return CATALOG_ERR_INVALID;
    }

    student = student_table_find(&app->students, id);
    if (student == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    if (student->selections != NULL) {
        return CATALOG_ERR_IN_USE;
    }

    student = student_table_remove(&app->students, id);
    if (student == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    free(student);
    return CATALOG_OK;
}

CatalogResult catalog_course_add(AppState *app, const Course *input)
{
    Course fields;
    Course *course;
    TableResult result;

    if (app == NULL || input == NULL ||
        !build_course_fields(&fields, input, &app->courses, 1)) {
        return CATALOG_ERR_INVALID;
    }

    if (course_table_find(&app->courses, fields.code) != NULL) {
        return CATALOG_ERR_DUPLICATE;
    }

    course = calloc(1, sizeof(*course));
    if (course == NULL) {
        return CATALOG_ERR_NO_MEMORY;
    }

    *course = fields;
    result = course_table_insert(&app->courses, course);
    if (result == TABLE_DUPLICATE) {
        free(course);
        return CATALOG_ERR_DUPLICATE;
    }
    if (result != TABLE_OK) {
        free(course);
        return CATALOG_ERR_NO_MEMORY;
    }

    return CATALOG_OK;
}

CatalogResult catalog_course_update(AppState *app, const char *code, const Course *input)
{
    Course fields = {0};
    Course *course;
    int credits_changed;

    if (app == NULL || code == NULL || input == NULL) {
        return CATALOG_ERR_INVALID;
    }

    course = course_table_find(&app->courses, code);
    if (course == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    if (strlen(code) >= COURSE_CODE_LEN || code[0] == '\0') {
        return CATALOG_ERR_INVALID;
    }

    if (input->prerequisites.count < 0 || input->prerequisites.count > MAX_CODE_SET) {
        return CATALOG_ERR_INVALID;
    }
    if (!copy_checked(fields.name, sizeof(fields.name), input->name) ||
        !copy_checked(fields.type, sizeof(fields.type), input->type) ||
        input->credits <= 0 ||
        !copy_checked(fields.term, sizeof(fields.term), input->term) ||
        !validate_prerequisites(&app->courses, code, &input->prerequisites)) {
        return CATALOG_ERR_INVALID;
    }

    credits_changed = (course->credits != input->credits);

    strcpy(course->name, fields.name);
    strcpy(course->type, fields.type);
    strcpy(course->term, fields.term);
    course->credits = input->credits;
    course->prerequisites = input->prerequisites;

    if (credits_changed) {
        CreditRecalcContext ctx;
        ctx.app = app;
        student_table_for_each(&app->students, recalculate_student_current_credits, &ctx);
    }

    return CATALOG_OK;
}

CatalogResult catalog_course_delete(AppState *app, const char *code)
{
    Course *course;
    Offering *offering;
    CourseReferenceContext ctx;

    if (app == NULL || code == NULL) {
        return CATALOG_ERR_INVALID;
    }

    course = course_table_find(&app->courses, code);
    if (course == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        if (offering->course == course) {
            return CATALOG_ERR_IN_USE;
        }
    }

    ctx.code = code;
    ctx.found = 0;
    course_table_for_each(&app->courses, check_course_prerequisite_reference, &ctx);
    if (ctx.found) {
        return CATALOG_ERR_IN_USE;
    }

    ctx.code = code;
    ctx.found = 0;
    student_table_for_each(&app->students, check_student_completed_reference, &ctx);
    if (ctx.found) {
        return CATALOG_ERR_IN_USE;
    }

    course = course_table_remove(&app->courses, code);
    if (course == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    free(course);
    return CATALOG_OK;
}

static int course_belongs_to_app(const AppState *app, const Course *course)
{
    return app != NULL && course != NULL &&
           course_table_find(&app->courses, course->code) == course;
}

static int offering_values_valid(const Offering *input)
{
    if (input == NULL || input->capacity <= 0 ||
        (int)input->weekday < 0 || (int)input->weekday >= WEEK_DAYS ||
        input->start_period < 1 || input->end_period < input->start_period ||
        input->end_period > CLASS_PERIODS) {
        return 0;
    }
    return 1;
}

static int student_has_selected_offering(const Student *student, const Offering *offering)
{
    const Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->status == SEL_SELECTED && selection->offering == offering) {
            return 1;
        }
    }
    return 0;
}

typedef struct {
    const Offering *offering;
    int weekday;
    int start_period;
    int end_period;
    int conflict;
} OfferingTimeCheckContext;

static void check_offering_time_conflict(Student *student, void *context)
{
    OfferingTimeCheckContext *ctx = (OfferingTimeCheckContext *)context;
    int period;

    if (!student_has_selected_offering(student, ctx->offering)) {
        return;
    }

    for (period = ctx->start_period; period <= ctx->end_period; ++period) {
        const Offering *existing = student->timetable[ctx->weekday][period - 1];
        if (existing != NULL && existing != ctx->offering) {
            ctx->conflict = 1;
            return;
        }
    }
}

static void apply_offering_time(Student *student, void *context)
{
    Offering *offering = (Offering *)context;
    int day;
    int period;

    if (!student_has_selected_offering(student, offering)) {
        return;
    }

    for (day = 0; day < WEEK_DAYS; ++day) {
        for (period = 0; period < CLASS_PERIODS; ++period) {
            if (student->timetable[day][period] == offering) {
                student->timetable[day][period] = NULL;
            }
        }
    }

    for (period = offering->start_period; period <= offering->end_period; ++period) {
        student->timetable[offering->weekday][period - 1] = offering;
    }
}

typedef struct {
    const Offering *offering;
    int found;
} OfferingReferenceContext;

static void check_offering_reference(Student *student, void *context)
{
    OfferingReferenceContext *ctx = (OfferingReferenceContext *)context;
    const Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->offering == ctx->offering) {
            ctx->found = 1;
            return;
        }
    }
}

CatalogResult catalog_offering_add(AppState *app, const Offering *input)
{
    char id[OFFERING_ID_LEN];
    char teacher[TEACHER_NAME_LEN];
    char term[TERM_LEN];
    Offering *offering;
    WaitQueue *queue;

    if (app == NULL || input == NULL || !course_belongs_to_app(app, input->course) ||
        !offering_values_valid(input) ||
        !copy_checked(id, sizeof(id), input->id) ||
        !copy_checked(teacher, sizeof(teacher), input->teacher) ||
        !copy_checked(term, sizeof(term), input->term)) {
        return CATALOG_ERR_INVALID;
    }

    if (offering_list_find(app->offerings, id) != NULL) {
        return CATALOG_ERR_DUPLICATE;
    }

    queue = wait_queue_create();
    if (queue == NULL) {
        return CATALOG_ERR_NO_MEMORY;
    }

    offering = calloc(1, sizeof(*offering));
    if (offering == NULL) {
        wait_queue_destroy(queue);
        return CATALOG_ERR_NO_MEMORY;
    }

    strcpy(offering->id, id);
    offering->course = input->course;
    offering->capacity = input->capacity;
    offering->weekday = input->weekday;
    offering->start_period = input->start_period;
    offering->end_period = input->end_period;
    offering->enrolled_count = 0;
    strcpy(offering->teacher, teacher);
    strcpy(offering->term, term);
    offering->wait_queue = queue;

    if (offering_list_append(&app->offerings, offering) != 0) {
        wait_queue_destroy(queue);
        free(offering);
        return CATALOG_ERR_INVALID;
    }

    return CATALOG_OK;
}

CatalogResult catalog_offering_update(AppState *app, const char *id, const Offering *input)
{
    Offering *offering;
    char teacher[TEACHER_NAME_LEN];
    char term[TERM_LEN];
    int time_changed;

    if (app == NULL || id == NULL || input == NULL ||
        !copy_checked(teacher, sizeof(teacher), input->teacher) ||
        !copy_checked(term, sizeof(term), input->term) ||
        !offering_values_valid(input)) {
        return CATALOG_ERR_INVALID;
    }

    offering = offering_list_find(app->offerings, id);
    if (offering == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    if (input->course != offering->course || strcmp(term, offering->term) != 0) {
        return CATALOG_ERR_INVALID;
    }

    if (input->capacity < offering->enrolled_count) {
        return CATALOG_ERR_CONFLICT;
    }

    time_changed = (offering->weekday != input->weekday ||
                    offering->start_period != input->start_period ||
                    offering->end_period != input->end_period);

    if (time_changed && strcmp(offering->term, app->current_term) == 0) {
        OfferingTimeCheckContext ctx;
        ctx.offering = offering;
        ctx.weekday = (int)input->weekday;
        ctx.start_period = input->start_period;
        ctx.end_period = input->end_period;
        ctx.conflict = 0;
        student_table_for_each(&app->students, check_offering_time_conflict, &ctx);
        if (ctx.conflict) {
            return CATALOG_ERR_CONFLICT;
        }
    }

    offering->capacity = input->capacity;
    offering->weekday = input->weekday;
    offering->start_period = input->start_period;
    offering->end_period = input->end_period;
    strcpy(offering->teacher, teacher);

    if (time_changed && strcmp(offering->term, app->current_term) == 0) {
        student_table_for_each(&app->students, apply_offering_time, offering);
    }

    return CATALOG_OK;
}

CatalogResult catalog_offering_delete(AppState *app, const char *id)
{
    Offering *offering;
    OfferingReferenceContext ctx;

    if (app == NULL || id == NULL) {
        return CATALOG_ERR_INVALID;
    }

    offering = offering_list_find(app->offerings, id);
    if (offering == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    if (offering->wait_queue != NULL && offering->wait_queue->count > 0) {
        return CATALOG_ERR_IN_USE;
    }

    ctx.offering = offering;
    ctx.found = 0;
    student_table_for_each(&app->students, check_offering_reference, &ctx);
    if (ctx.found) {
        return CATALOG_ERR_IN_USE;
    }

    offering = offering_list_remove(&app->offerings, id);
    if (offering == NULL) {
        return CATALOG_ERR_NOT_FOUND;
    }

    wait_queue_destroy(offering->wait_queue);
    free(offering);
    return CATALOG_OK;
}

const char *catalog_result_message(CatalogResult result)
{
    switch (result) {
    case CATALOG_OK:
        return "操作成功";
    case CATALOG_ERR_INVALID:
        return "数据无效或字段不完整";
    case CATALOG_ERR_DUPLICATE:
        return "主键已存在";
    case CATALOG_ERR_NOT_FOUND:
        return "记录不存在";
    case CATALOG_ERR_IN_USE:
        return "存在关联记录，不能删除";
    case CATALOG_ERR_CONFLICT:
        return "操作与现有选课记录冲突";
    case CATALOG_ERR_NO_MEMORY:
        return "内存不足";
    default:
        return "未知错误";
    }
}
