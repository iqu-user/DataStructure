#include "ui.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "catalog.h"
#include "codeset.h"
#include "course.h"
#include "enrollment.h"
#include "fileio.h"
#include "offering.h"
#include "query.h"
#include "selection.h"
#include "student.h"
#include "waitlist.h"

typedef struct {
    AppState *app;
    const char *data_dir;
    int dirty;
    int eof;
} UiState;

static int read_line(UiState *ui, char *buffer, size_t size)
{
    if (ui->eof || fgets(buffer, (int)size, stdin) == NULL) {
        ui->eof = 1;
        return 0;
    }
    if (strchr(buffer, '\n') == NULL && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 1;
}

static int ask_text(UiState *ui, const char *prompt, char *out, size_t out_size, int allow_empty)
{
    char line[512];

    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(ui, line, sizeof(line))) {
        return 0;
    }
    if (line[0] == '\0') {
        if (allow_empty) {
            out[0] = '\0';
            return 1;
        }
        puts("输入为空，操作已取消。");
        return 0;
    }
    if (strlen(line) >= out_size) {
        puts("输入过长，操作已取消。");
        return 0;
    }
    strcpy(out, line);
    return 1;
}

static int ask_text_keep(UiState *ui, const char *label, const char *current,
                         char *out, size_t out_size)
{
    char line[512];

    printf("%s（当前：%s；直接回车保持）：", label, current);
    fflush(stdout);
    if (!read_line(ui, line, sizeof(line))) {
        return 0;
    }
    if (line[0] == '\0') {
        if (strlen(current) >= out_size) {
            puts("当前值过长，操作已取消。");
            return 0;
        }
        strcpy(out, current);
        return 1;
    }
    if (strlen(line) >= out_size) {
        puts("输入过长，操作已取消。");
        return 0;
    }
    strcpy(out, line);
    return 1;
}

static int ask_int_common(UiState *ui, const char *prompt, int min_value, int max_value,
                          int has_default, int default_value, int *out)
{
    char line[128];

    for (;;) {
        char *end;
        long value;
        int ok;

        printf("%s", prompt);
        fflush(stdout);
        if (!read_line(ui, line, sizeof(line))) {
            return 0;
        }
        if (line[0] == '\0') {
            if (has_default) {
                *out = default_value;
                return 1;
            }
            puts("输入为空，操作已取消。");
            return 0;
        }

        errno = 0;
        end = line;
        value = strtol(line, &end, 10);
        while (*end != '\0' && isspace((unsigned char)*end)) {
            ++end;
        }
        ok = (end != line && *end == '\0' && errno == 0 &&
              value >= min_value && value <= max_value);
        if (!ok) {
            printf("请输入 %d 到 %d 之间的整数。\n", min_value, max_value);
            continue;
        }
        *out = (int)value;
        return 1;
    }
}

static int ask_weekday(UiState *ui, int has_default, Weekday default_weekday, Weekday *out)
{
    char prompt[192];
    int value;

    if (has_default) {
        snprintf(prompt, sizeof(prompt),
                 "星期（1=周一，...，7=周日；当前 %s，回车保持）：",
                 query_weekday_name(default_weekday));
    } else {
        snprintf(prompt, sizeof(prompt), "星期（1=周一，...，7=周日）：");
    }
    if (!ask_int_common(ui, prompt, 1, 7, has_default,
                        has_default ? (int)default_weekday + 1 : 1, &value)) {
        return 0;
    }
    *out = (Weekday)(value - 1);
    return 1;
}

static int ask_confirm(UiState *ui, const char *prompt)
{
    char line[32];

    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(ui, line, sizeof(line))) {
        return 0;
    }
    return (line[0] == 'y' || line[0] == 'Y');
}

static int prompt_choice(UiState *ui)
{
    char line[64];

    for (;;) {
        char *end;
        long value;

        printf("\n请选择序号：");
        fflush(stdout);
        if (!read_line(ui, line, sizeof(line))) {
            return -1;
        }
        errno = 0;
        end = line;
        value = strtol(line, &end, 10);
        while (*end != '\0' && isspace((unsigned char)*end)) {
            ++end;
        }
        if (end != line && *end == '\0' && errno == 0 &&
            value >= 0 && value <= 99) {
            return (int)value;
        }
        puts("输入无效，请输入菜单序号。");
    }
}

static int parse_prerequisites(const char *text, CodeSet *out)
{
    char copy[512];
    char *token;

    if (text == NULL || out == NULL || strlen(text) >= sizeof(copy)) {
        return 0;
    }
    strcpy(copy, text);
    memset(out, 0, sizeof(*out));

    for (token = strtok(copy, ",;"); token != NULL; token = strtok(NULL, ",;")) {
        char *start = token;
        char *end;

        while (*start != '\0' && isspace((unsigned char)*start)) {
            ++start;
        }
        end = start + strlen(start);
        while (end > start && isspace((unsigned char)end[-1])) {
            --end;
        }
        *end = '\0';
        if (*start == '\0' || codeset_add(out, start) != 0) {
            return 0;
        }
    }
    return 1;
}

static void format_prerequisites(const CodeSet *set, char *buffer, size_t buffer_size)
{
    if (set->count == 0) {
        snprintf(buffer, buffer_size, "%s", "无");
    } else if (codeset_to_string(set, buffer, buffer_size) != 0) {
        snprintf(buffer, buffer_size, "%s", "（先修列表过长）");
    }
}

static int choose_student(UiState *ui, Student **out)
{
    char id[64];

    if (!ask_text(ui, "学号：", id, sizeof(id), 0)) {
        return 0;
    }
    *out = student_table_find(&ui->app->students, id);
    if (*out == NULL) {
        puts("未找到该学生。");
        return 0;
    }
    return 1;
}

static int choose_course(UiState *ui, Course **out)
{
    char code[64];

    if (!ask_text(ui, "课程号：", code, sizeof(code), 0)) {
        return 0;
    }
    *out = course_table_find(&ui->app->courses, code);
    if (*out == NULL) {
        puts("未找到该课程。");
        return 0;
    }
    return 1;
}

static int choose_offering(UiState *ui, Offering **out)
{
    char id[64];

    if (!ask_text(ui, "开课记录编号：", id, sizeof(id), 0)) {
        return 0;
    }
    *out = offering_list_find(ui->app->offerings, id);
    if (*out == NULL) {
        puts("未找到该开课记录。");
        return 0;
    }
    return 1;
}

static int save_data(UiState *ui)
{
    if (fileio_save_all(ui->app, ui->data_dir) != 0) {
        puts("保存失败：请检查数据目录是否存在或是否可写。");
        return 0;
    }
    ui->dirty = 0;
    printf("数据已保存到：%s\n", ui->data_dir);
    return 1;
}

/* ---------------- 学生管理 ---------------- */

static void student_add(UiState *ui)
{
    Student input;
    CatalogResult result;

    memset(&input, 0, sizeof(input));
    if (!ask_text(ui, "学号：", input.id, sizeof(input.id), 0) ||
        !ask_text(ui, "姓名：", input.name, sizeof(input.name), 0) ||
        !ask_text(ui, "性别：", input.gender, sizeof(input.gender), 0) ||
        !ask_text(ui, "专业：", input.major, sizeof(input.major), 0) ||
        !ask_text(ui, "班级：", input.class_name, sizeof(input.class_name), 0) ||
        !ask_int_common(ui, "年级（如 2026）：", 1900, 2100, 0, 0, &input.grade) ||
        !ask_int_common(ui, "最大可选学分：", 1, 200, 0, 0, &input.max_credits)) {
        return;
    }

    result = catalog_student_add(ui->app, &input);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("学生新增成功。");
    } else {
        printf("学生新增失败：%s\n", catalog_result_message(result));
    }
}

static void student_update(UiState *ui)
{
    Student *student;
    Student input;
    CatalogResult result;
    char name[NAME_LEN];
    char gender[GENDER_LEN];
    char major[MAJOR_LEN];
    char class_name[CLASS_NAME_LEN];
    char prompt[160];
    int grade;
    int max_credits;
    int minimum_credits;

    if (!choose_student(ui, &student)) {
        return;
    }
    if (!ask_text_keep(ui, "姓名", student->name, name, sizeof(name)) ||
        !ask_text_keep(ui, "性别", student->gender, gender, sizeof(gender)) ||
        !ask_text_keep(ui, "专业", student->major, major, sizeof(major)) ||
        !ask_text_keep(ui, "班级", student->class_name, class_name, sizeof(class_name))) {
        return;
    }

    snprintf(prompt, sizeof(prompt), "年级（当前 %d，回车保持）：", student->grade);
    if (!ask_int_common(ui, prompt, 1900, 2100, 1, student->grade, &grade)) {
        return;
    }

    minimum_credits = student->current_credits > 1 ? student->current_credits : 1;
    snprintf(prompt, sizeof(prompt),
             "最大可选学分（当前 %d，不能小于本学期已选 %d，回车保持）：",
             student->max_credits, student->current_credits);
    if (!ask_int_common(ui, prompt, minimum_credits, 200, 1,
                        student->max_credits, &max_credits)) {
        return;
    }

    memset(&input, 0, sizeof(input));
    snprintf(input.id, sizeof(input.id), "%s", student->id);
    snprintf(input.name, sizeof(input.name), "%s", name);
    snprintf(input.gender, sizeof(input.gender), "%s", gender);
    snprintf(input.major, sizeof(input.major), "%s", major);
    snprintf(input.class_name, sizeof(input.class_name), "%s", class_name);
    input.grade = grade;
    input.max_credits = max_credits;

    result = catalog_student_update(ui->app, student->id, &input);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("学生信息修改成功。");
    } else {
        printf("学生信息修改失败：%s\n", catalog_result_message(result));
    }
}

static void student_delete(UiState *ui)
{
    Student *student;
    CatalogResult result;
    char prompt[160];

    if (!choose_student(ui, &student)) {
        return;
    }
    snprintf(prompt, sizeof(prompt), "确认删除学生 %s %s 吗？(y/N): ",
             student->id, student->name);
    if (!ask_confirm(ui, prompt)) {
        puts("已取消。");
        return;
    }
    result = catalog_student_delete(ui->app, student->id);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("学生删除成功。");
    } else {
        printf("学生删除失败：%s\n", catalog_result_message(result));
    }
}

static void student_menu(UiState *ui)
{
    while (!ui->eof) {
        int choice;

        puts("\n---------- 学生管理 ----------");
        puts("1. 新增学生");
        puts("2. 修改学生");
        puts("3. 删除学生");
        puts("4. 查看全部学生");
        puts("0. 返回主菜单");
        choice = prompt_choice(ui);
        if (choice < 0) {
            return;
        }
        switch (choice) {
        case 1:
            student_add(ui);
            break;
        case 2:
            student_update(ui);
            break;
        case 3:
            student_delete(ui);
            break;
        case 4:
            query_print_students(ui->app);
            break;
        case 0:
            return;
        default:
            puts("无效序号。");
            break;
        }
    }
}

/* ---------------- 课程管理 ---------------- */

static void course_add(UiState *ui)
{
    Course input;
    CatalogResult result;
    char prerequisite_text[512];

    memset(&input, 0, sizeof(input));
    if (!ask_text(ui, "课程号：", input.code, sizeof(input.code), 0) ||
        !ask_text(ui, "课程名称：", input.name, sizeof(input.name), 0) ||
        !ask_text(ui, "课程类型：", input.type, sizeof(input.type), 0) ||
        !ask_int_common(ui, "学分：", 1, 20, 0, 0, &input.credits) ||
        !ask_text_keep(ui, "开课学期", ui->app->current_term,
                       input.term, sizeof(input.term))) {
        return;
    }
    if (!ask_text(ui, "先修课程（课程号用逗号分隔；没有则直接回车）：",
                  prerequisite_text, sizeof(prerequisite_text), 1)) {
        return;
    }
    if (prerequisite_text[0] != '\0' &&
        !parse_prerequisites(prerequisite_text, &input.prerequisites)) {
        puts("先修课程格式无效：请检查空项、重复项或课程号长度。");
        return;
    }

    result = catalog_course_add(ui->app, &input);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("课程新增成功。");
    } else {
        printf("课程新增失败：%s（先修课程必须是已存在的课程号）\n",
               catalog_result_message(result));
    }
}

static void course_update(UiState *ui)
{
    Course *course;
    Course input;
    CatalogResult result;
    char name[COURSE_NAME_LEN];
    char type[COURSE_TYPE_LEN];
    char term[TERM_LEN];
    char prerequisite_text[512];
    char prerequisite_show[256];
    char prompt[192];
    int credits;

    if (!choose_course(ui, &course)) {
        return;
    }
    if (!ask_text_keep(ui, "课程名称", course->name, name, sizeof(name)) ||
        !ask_text_keep(ui, "课程类型", course->type, type, sizeof(type))) {
        return;
    }

    snprintf(prompt, sizeof(prompt), "学分（当前 %d，回车保持）：", course->credits);
    if (!ask_int_common(ui, prompt, 1, 20, 1, course->credits, &credits) ||
        !ask_text_keep(ui, "开课学期", course->term, term, sizeof(term))) {
        return;
    }

    format_prerequisites(&course->prerequisites, prerequisite_show, sizeof(prerequisite_show));
    printf("当前先修课程：%s\n", prerequisite_show);
    if (!ask_text(ui, "新的先修课程（逗号分隔；回车保持；输入 - 清空）：",
                  prerequisite_text, sizeof(prerequisite_text), 1)) {
        return;
    }

    input = *course;
    snprintf(input.name, sizeof(input.name), "%s", name);
    snprintf(input.type, sizeof(input.type), "%s", type);
    snprintf(input.term, sizeof(input.term), "%s", term);
    input.credits = credits;

    if (strcmp(prerequisite_text, "-") == 0) {
        codeset_clear(&input.prerequisites);
    } else if (prerequisite_text[0] != '\0' &&
               !parse_prerequisites(prerequisite_text, &input.prerequisites)) {
        puts("先修课程格式无效：请检查空项、重复项或课程号长度。");
        return;
    }

    result = catalog_course_update(ui->app, course->code, &input);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("课程信息修改成功。");
    } else {
        printf("课程信息修改失败：%s（先修课程必须是已存在的课程号）\n",
               catalog_result_message(result));
    }
}

static void course_delete(UiState *ui)
{
    Course *course;
    CatalogResult result;
    char prompt[160];

    if (!choose_course(ui, &course)) {
        return;
    }
    snprintf(prompt, sizeof(prompt), "确认删除课程 %s %s 吗？(y/N): ",
             course->code, course->name);
    if (!ask_confirm(ui, prompt)) {
        puts("已取消。");
        return;
    }
    result = catalog_course_delete(ui->app, course->code);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("课程删除成功。");
    } else {
        printf("课程删除失败：%s\n", catalog_result_message(result));
    }
}

static void course_menu(UiState *ui)
{
    while (!ui->eof) {
        int choice;

        puts("\n---------- 课程管理 ----------");
        puts("1. 新增课程");
        puts("2. 修改课程");
        puts("3. 删除课程");
        puts("4. 查看课程目录");
        puts("0. 返回主菜单");
        choice = prompt_choice(ui);
        if (choice < 0) {
            return;
        }
        switch (choice) {
        case 1:
            course_add(ui);
            break;
        case 2:
            course_update(ui);
            break;
        case 3:
            course_delete(ui);
            break;
        case 4:
            query_print_courses(ui->app);
            break;
        case 0:
            return;
        default:
            puts("无效序号。");
            break;
        }
    }
}

/* ---------------- 开课记录管理 ---------------- */

static void offering_add(UiState *ui)
{
    Offering input;
    Course *course;
    CatalogResult result;
    char course_code[32];
    int capacity;
    int start_period;
    int end_period;
    Weekday weekday;

    memset(&input, 0, sizeof(input));
    if (!ask_text(ui, "开课记录编号（如 K030）：", input.id, sizeof(input.id), 0) ||
        !ask_text(ui, "课程号：", course_code, sizeof(course_code), 0)) {
        return;
    }
    course = course_table_find(&ui->app->courses, course_code);
    if (course == NULL) {
        puts("未找到该课程，无法新增开课记录。");
        return;
    }
    if (!ask_int_common(ui, "容量：", 1, 10000, 0, 0, &capacity) ||
        !ask_weekday(ui, 0, WEEKDAY_MON, &weekday) ||
        !ask_int_common(ui, "开始节次（1-12）：", 1, 12, 0, 0, &start_period) ||
        !ask_int_common(ui, "结束节次（不能早于开始节次）：", start_period, 12,
                        0, 0, &end_period) ||
        !ask_text(ui, "授课教师：", input.teacher, sizeof(input.teacher), 0) ||
        !ask_text_keep(ui, "开课学期", ui->app->current_term,
                       input.term, sizeof(input.term))) {
        return;
    }

    input.course = course;
    input.capacity = capacity;
    input.weekday = weekday;
    input.start_period = start_period;
    input.end_period = end_period;

    result = catalog_offering_add(ui->app, &input);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("开课记录新增成功。");
    } else {
        printf("开课记录新增失败：%s\n", catalog_result_message(result));
    }
}

static void offering_update(UiState *ui)
{
    Offering *offering;
    Offering input;
    CatalogResult result;
    char teacher[TEACHER_NAME_LEN];
    char prompt[192];
    int capacity;
    int start_period;
    int end_period;
    int minimum_capacity;
    Weekday weekday;

    if (!choose_offering(ui, &offering)) {
        return;
    }

    minimum_capacity = offering->enrolled_count > 1 ? offering->enrolled_count : 1;
    snprintf(prompt, sizeof(prompt), "开始节次（当前 %d，回车保持）：",
             offering->start_period);
    if (!ask_int_common(ui, prompt, 1, 12, 1,
                        offering->start_period, &start_period)) {
        return;
    }
    snprintf(prompt, sizeof(prompt), "结束节次（当前 %d，回车保持）：",
             offering->end_period);
    if (!ask_int_common(ui, prompt, 1, 12, 1,
                        offering->end_period, &end_period)) {
        return;
    }
    if (end_period < start_period) {
        puts("结束节次不能早于开始节次，修改已取消。");
        return;
    }
    snprintf(prompt, sizeof(prompt),
             "容量（当前 %d，不能小于已选 %d，回车保持）：",
             offering->capacity, offering->enrolled_count);
    if (!ask_int_common(ui, prompt, minimum_capacity, 10000, 1,
                        offering->capacity, &capacity) ||
        !ask_weekday(ui, 1, offering->weekday, &weekday)) {
        return;
    }
    if (!ask_text_keep(ui, "授课教师", offering->teacher, teacher, sizeof(teacher))) {
        return;
    }

    input = *offering;
    input.capacity = capacity;
    input.weekday = weekday;
    input.start_period = start_period;
    input.end_period = end_period;
    snprintf(input.teacher, sizeof(input.teacher), "%s", teacher);

    result = catalog_offering_update(ui->app, offering->id, &input);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("开课记录修改成功。");
    } else {
        printf("开课记录修改失败：%s\n", catalog_result_message(result));
    }
}

static void offering_delete(UiState *ui)
{
    Offering *offering;
    CatalogResult result;
    char prompt[160];

    if (!choose_offering(ui, &offering)) {
        return;
    }
    snprintf(prompt, sizeof(prompt), "确认删除开课记录 %s（%s %s）吗？(y/N): ",
             offering->id, offering->course->code, offering->course->name);
    if (!ask_confirm(ui, prompt)) {
        puts("已取消。");
        return;
    }
    result = catalog_offering_delete(ui->app, offering->id);
    if (result == CATALOG_OK) {
        ui->dirty = 1;
        puts("开课记录删除成功。");
    } else {
        printf("开课记录删除失败：%s\n", catalog_result_message(result));
    }
}

static void offering_menu(UiState *ui)
{
    while (!ui->eof) {
        int choice;

        puts("\n---------- 开课记录管理 ----------");
        puts("1. 新增开课记录");
        puts("2. 修改开课记录（容量/时间/教师）");
        puts("3. 删除开课记录");
        puts("4. 查看开课记录");
        puts("0. 返回主菜单");
        choice = prompt_choice(ui);
        if (choice < 0) {
            return;
        }
        switch (choice) {
        case 1:
            offering_add(ui);
            break;
        case 2:
            offering_update(ui);
            break;
        case 3:
            offering_delete(ui);
            break;
        case 4:
            query_print_offerings(ui->app);
            break;
        case 0:
            return;
        default:
            puts("无效序号。");
            break;
        }
    }
}

/* ---------------- 选课与退课 ---------------- */

static void enrollment_select_action(UiState *ui)
{
    Student *student;
    Offering *offering;
    Selection *created = NULL;
    EnrollmentResult result;

    if (!choose_student(ui, &student) || !choose_offering(ui, &offering)) {
        return;
    }
    result = enrollment_select(ui->app, student, offering, &created);
    if (result == ENROLL_SELECTED || result == ENROLL_WAITLISTED) {
        ui->dirty = 1;
        printf("%s：%s\n", enrollment_result_message(result), created != NULL ?
               created->record_id : "");
        if (result == ENROLL_WAITLISTED) {
            puts("候补期间不会占用学分和课表时间；退课时若候补递补成功，可自动转班。");
        }
    } else {
        printf("选课失败：%s\n", enrollment_result_message(result));
        if (result == ENROLL_SAME_COURSE) {
            puts("同一课程的直接选课不能同时占两个教学班；满员时允许候补转班。");
        }
    }
}

static void enrollment_drop_action(UiState *ui)
{
    Student *student;
    Offering *offering;
    WaitlistPromotionReport promotion;
    EnrollmentResult result;

    if (!choose_student(ui, &student) || !choose_offering(ui, &offering)) {
        return;
    }
    result = enrollment_drop(ui->app, student, offering, &promotion);
    if (result == ENROLL_DROPPED) {
        ui->dirty = 1;
        puts("退课成功。");
        if (promotion.promoted_count > 0) {
            printf("本次候补递补：%d 人。\n", promotion.promoted_count);
            puts("如果递补者已选同课程另一教学班，系统已自动退出原教学班并转入新教学班。");
        } else if (!promotion.head_blocked) {
            puts("该教学班当前没有可递补的候补学生。");
        }
        if (promotion.head_blocked) {
            puts("候补队首不满足递补条件，本轮未递补，队列保持不变。");
        }
    } else {
        printf("退课失败：%s\n", enrollment_result_message(result));
    }
}

static void enrollment_menu(UiState *ui)
{
    while (!ui->eof) {
        int choice;

        puts("\n---------- 选课与退课 ----------");
        puts("1. 选课（满员时自动加入候补）");
        puts("2. 退课（自动尝试候补递补）");
        puts("3. 查看某学生的选课记录");
        puts("4. 查看某教学班的候补队列");
        puts("0. 返回主菜单");
        choice = prompt_choice(ui);
        if (choice < 0) {
            return;
        }
        switch (choice) {
        case 1:
            enrollment_select_action(ui);
            break;
        case 2:
            enrollment_drop_action(ui);
            break;
        case 3: {
            Student *student;
            if (choose_student(ui, &student)) {
                query_print_student_selections(ui->app, student);
            }
            break;
        }
        case 4: {
            Offering *offering;
            if (choose_offering(ui, &offering)) {
                query_print_waitlist(offering);
            }
            break;
        }
        case 0:
            return;
        default:
            puts("无效序号。");
            break;
        }
    }
}

/* ---------------- 查询与推荐 ---------------- */

static void query_menu(UiState *ui)
{
    while (!ui->eof) {
        int choice;

        puts("\n---------- 查询与推荐 ----------");
        puts("1. 打印课表");
        puts("2. 学分统计");
        puts("3. 推荐可选课程（只看有空位的教学班）");
        puts("4. 查看某学生的选课记录");
        puts("5. 查看学生列表");
        puts("6. 查看课程目录");
        puts("7. 查看开课记录列表");
        puts("8. 查看某教学班的候补队列");
        puts("0. 返回主菜单");
        choice = prompt_choice(ui);
        if (choice < 0) {
            return;
        }
        switch (choice) {
        case 1: {
            Student *student;
            if (choose_student(ui, &student)) {
                query_print_timetable(ui->app, student);
            }
            break;
        }
        case 2: {
            Student *student;
            if (choose_student(ui, &student)) {
                query_print_credit_summary(ui->app, student);
            }
            break;
        }
        case 3: {
            Student *student;
            if (choose_student(ui, &student)) {
                (void)query_print_recommendations(ui->app, student);
            }
            break;
        }
        case 4: {
            Student *student;
            if (choose_student(ui, &student)) {
                query_print_student_selections(ui->app, student);
            }
            break;
        }
        case 5:
            query_print_students(ui->app);
            break;
        case 6:
            query_print_courses(ui->app);
            break;
        case 7:
            (void)query_print_offerings(ui->app);
            break;
        case 8: {
            Offering *offering;
            if (choose_offering(ui, &offering)) {
                query_print_waitlist(offering);
            }
            break;
        }
        case 0:
            return;
        default:
            puts("无效序号。");
            break;
        }
    }
}

/* ---------------- 主菜单 ---------------- */

static int count_waiting(const AppState *app)
{
    const Offering *offering;
    int total = 0;

    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        if (offering->wait_queue != NULL) {
            total += offering->wait_queue->count;
        }
    }
    return total;
}

static void print_main_menu(const UiState *ui)
{
    const AppState *app = ui->app;

    puts("\n==================== 高校选课管理系统 ====================");
    printf("当前学期：%s    数据目录：%s\n", app->current_term, ui->data_dir);
    printf("学生 %d 人 | 课程 %d 门 | 开课记录 %d 个 | 候补 %d 人\n",
           app->students.size, app->courses.size, offering_list_count(app->offerings),
           count_waiting(app));
    if (ui->dirty) {
        puts("【有未保存的修改】");
    }
    puts("1. 学生管理");
    puts("2. 课程管理");
    puts("3. 开课记录管理");
    puts("4. 选课与退课（含候补）");
    puts("5. 查询与推荐（课表/学分/推荐）");
    puts("6. 保存数据");
    puts("0. 退出");
}

int ui_run(AppState *app, const char *data_dir)
{
    UiState ui;

    if (app == NULL || data_dir == NULL) {
        return -1;
    }

    ui.app = app;
    ui.data_dir = data_dir;
    ui.dirty = 0;
    ui.eof = 0;

    puts("\n提示：直接回车可以取消当前输入；修改时直接回车表示保持原值。");

    while (!ui.eof) {
        int choice;

        print_main_menu(&ui);
        choice = prompt_choice(&ui);
        if (choice < 0 || choice == 0) {
            break;
        }
        switch (choice) {
        case 1:
            student_menu(&ui);
            break;
        case 2:
            course_menu(&ui);
            break;
        case 3:
            offering_menu(&ui);
            break;
        case 4:
            enrollment_menu(&ui);
            break;
        case 5:
            query_menu(&ui);
            break;
        case 6:
            (void)save_data(&ui);
            break;
        default:
            puts("无效序号。");
            break;
        }
    }

    if (ui.dirty && !ui.eof) {
        if (ask_confirm(&ui, "有未保存的修改，退出前保存吗？(y/N): ")) {
            if (!save_data(&ui)) {
                return -1;
            }
        } else {
            puts("已放弃未保存的修改。");
        }
    } else if (ui.dirty && ui.eof) {
        puts("输入结束，未保存的修改已放弃。");
    }

    puts("感谢使用，程序结束。");
    return 0;
}
