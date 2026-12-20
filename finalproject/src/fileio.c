#include "fileio.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codeset.h"
#include "course.h"
#include "csv.h"
#include "offering.h"
#include "selection.h"
#include "student.h"
#include "waitlist.h"

#define FILEIO_LINE_MAX 4096
#define FILEIO_PATH_MAX 1024

#define FILEIO_CONFIG_NAME "config.txt"
#define FILEIO_STUDENTS_NAME "students.csv"
#define FILEIO_COURSES_NAME "courses.csv"
#define FILEIO_OFFERINGS_NAME "offerings.csv"
#define FILEIO_SELECTIONS_NAME "selections.csv"
#define FILEIO_WAITLIST_NAME "waitlist.csv"

static const char *const STUDENT_HEADER[] = {
    "学号", "姓名", "性别", "专业", "班级", "年级",
    "已修学分", "本学期已选学分", "已修课程编号集合", "已修课程数量", "最大可选学分"
};

static const char *const COURSE_HEADER[] = {
    "课程号", "课程名称", "课程类型", "学分", "开课学期", "先修课程编号集合", "先修课程数量"
};

static const char *const OFFERING_HEADER[] = {
    "开课记录编号", "课程号", "课程容量", "上课星期", "上课时间", "已选人数", "授课教师姓名", "开课学期"
};

static const char *const SELECTION_HEADER[] = {
    "选课记录编号", "学号", "开课记录编号", "选课时间", "选课状态", "成绩", "获得学分"
};

static const char *const WAITLIST_HEADER[] = {
    "排队编号", "开课记录编号", "学号", "入队时间"
};

#define STUDENT_FIELD_COUNT ((int)(sizeof(STUDENT_HEADER) / sizeof(STUDENT_HEADER[0])))
#define COURSE_FIELD_COUNT  ((int)(sizeof(COURSE_HEADER) / sizeof(COURSE_HEADER[0])))
#define OFFERING_FIELD_COUNT ((int)(sizeof(OFFERING_HEADER) / sizeof(OFFERING_HEADER[0])))
#define SELECTION_FIELD_COUNT ((int)(sizeof(SELECTION_HEADER) / sizeof(SELECTION_HEADER[0])))
#define WAITLIST_FIELD_COUNT ((int)(sizeof(WAITLIST_HEADER) / sizeof(WAITLIST_HEADER[0])))

static const char *const WEEKDAY_NAMES[WEEK_DAYS] = {
    "星期一", "星期二", "星期三", "星期四", "星期五", "星期六", "星期日"
};

static void report_file_error(const char *filename, int line_no, const char *message)
{
    if (line_no > 0) {
        fprintf(stderr, "读取 %s 第 %d 行失败：%s\n", filename, line_no, message);
    } else {
        fprintf(stderr, "读取 %s 失败：%s\n", filename, message);
    }
}

static int fail_loading(FILE *fp, const char *filename, int line_no, const char *message)
{
    report_file_error(filename, line_no, message);
    if (fp != NULL) {
        fclose(fp);
    }
    return -1;
}

static int make_path(char *path, size_t path_size, const char *dir, const char *filename)
{
    int written;
    size_t dir_length;

    if (path == NULL || path_size == 0 || dir == NULL || filename == NULL) {
        return -1;
    }

    dir_length = strlen(dir);
    if (dir_length == 0) {
        written = snprintf(path, path_size, "%s", filename);
    } else if (dir[dir_length - 1] == '/' || dir[dir_length - 1] == '\\') {
        written = snprintf(path, path_size, "%s%s", dir, filename);
    } else {
        written = snprintf(path, path_size, "%s/%s", dir, filename);
    }

    if (written < 0 || (size_t)written >= path_size) {
        return -1;
    }
    return 0;
}

static void strip_line_ending(char *line)
{
    size_t length = strlen(line);

    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
        line[--length] = '\0';
    }
}

static char *skip_utf8_bom(char *text)
{
    if (strlen(text) >= 3 &&
        (unsigned char)text[0] == 0xEF &&
        (unsigned char)text[1] == 0xBB &&
        (unsigned char)text[2] == 0xBF) {
        return text + 3;
    }
    return text;
}

static char *trim_whitespace(char *text)
{
    char *end;

    while (*text != '\0' && isspace((unsigned char)*text)) {
        ++text;
    }

    end = text + strlen(text);
    while (end > text && isspace((unsigned char)end[-1])) {
        --end;
    }
    *end = '\0';
    return text;
}

static int parse_int(const char *text, int *value)
{
    char *end = NULL;
    long parsed;

    if (text == NULL || text[0] == '\0' || value == NULL) {
        return -1;
    }

    errno = 0;
    parsed = strtol(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE ||
        parsed < INT_MIN || parsed > INT_MAX) {
        return -1;
    }

    *value = (int)parsed;
    return 0;
}

static int copy_field(char *destination, size_t destination_size, const char *source)
{
    size_t length;

    if (destination == NULL || source == NULL || destination_size == 0) {
        return -1;
    }

    length = strlen(source);
    if (length >= destination_size) {
        return -1;
    }

    memcpy(destination, source, length + 1);
    return 0;
}

static int copy_required_field(char *destination, size_t destination_size, const char *source)
{
    if (source == NULL || source[0] == '\0') {
        return -1;
    }
    return copy_field(destination, destination_size, source);
}

static int parse_codeset_field(const char *field, int expected_count, CodeSet *set,
                               const char *filename, int line_no, const char *label)
{
    char copy[FILEIO_LINE_MAX];
    char *start;
    int tokens = 0;

    if (field == NULL || set == NULL || expected_count < 0) {
        return -1;
    }

    codeset_clear(set);

    if (strlen(field) >= sizeof(copy)) {
        report_file_error(filename, line_no, "课程编号集合过长");
        return -1;
    }

    if (field[0] == '\0') {
        if (expected_count != 0) {
            report_file_error(filename, line_no, "课程编号集合为空，但数量字段不是 0");
            return -1;
        }
        return 0;
    }

    memcpy(copy, field, strlen(field) + 1);
    start = copy;

    while (1) {
        char *separator = strchr(start, ';');
        if (separator != NULL) {
            *separator = '\0';
        }

        if (start[0] == '\0') {
            char message[256];
            snprintf(message, sizeof(message), "%s中存在空课程编号", label);
            report_file_error(filename, line_no, message);
            return -1;
        }

        if (codeset_add(set, start) != 0) {
            char message[256];
            snprintf(message, sizeof(message), "%s中加入课程编号失败", label);
            report_file_error(filename, line_no, message);
            return -1;
        }

        ++tokens;
        if (separator == NULL) {
            break;
        }
        start = separator + 1;
    }

    if (set->count != tokens) {
        char message[256];
        snprintf(message, sizeof(message), "%s中存在重复的课程编号", label);
        report_file_error(filename, line_no, message);
        return -1;
    }

    if (tokens != expected_count) {
        char message[256];
        snprintf(message, sizeof(message), "%s数量与“%s数量”字段不一致", label, label);
        report_file_error(filename, line_no, message);
        return -1;
    }

    return 0;
}

static int read_header(FILE *fp, const char *filename, const char *const *expected,
                       int expected_count, int *line_no)
{
    char line[FILEIO_LINE_MAX];
    char parsed[FILEIO_LINE_MAX];
    char *fields[CSV_MAX_FIELDS];
    int count;
    int i;

    if (fgets(line, (int)sizeof(line), fp) == NULL) {
        if (ferror(fp)) {
            report_file_error(filename, 0, "读取表头失败");
        } else {
            report_file_error(filename, 0, "文件为空，缺少表头");
        }
        return -1;
    }

    ++(*line_no);

    if (strchr(line, '\n') == NULL && !feof(fp)) {
        report_file_error(filename, *line_no, "表头行过长");
        return -1;
    }

    count = csv_split(line, parsed, sizeof(parsed), fields, CSV_MAX_FIELDS);
    if (count < 0) {
        report_file_error(filename, *line_no, "表头 CSV 格式错误");
        return -1;
    }
    if (count != expected_count) {
        report_file_error(filename, *line_no, "表头列数不正确");
        return -1;
    }

    for (i = 0; i < expected_count; ++i) {
        if (strcmp(fields[i], expected[i]) != 0) {
            fprintf(stderr, "文件 %s 第 %d 列表头不正确：应为 \"%s\"，实际为 \"%s\"\n",
                    filename, i + 1, expected[i], fields[i]);
            return -1;
        }
    }

    return 0;
}

static int read_csv_row(FILE *fp, const char *filename, int *line_no,
                        char *line, size_t line_size,
                        char *parsed, size_t parsed_size,
                        char *fields[], int expected_count)
{
    while (fgets(line, (int)line_size, fp) != NULL) {
        int count;

        ++(*line_no);

        if (strchr(line, '\n') == NULL && !feof(fp)) {
            report_file_error(filename, *line_no, "数据行过长");
            return -1;
        }

        count = csv_split(line, parsed, parsed_size, fields, CSV_MAX_FIELDS);
        if (count < 0) {
            report_file_error(filename, *line_no, "CSV 格式错误");
            return -1;
        }
        if (count == 0) {
            continue;
        }
        if (count != expected_count) {
            report_file_error(filename, *line_no, "列数不正确");
            return -1;
        }
        return 1;
    }

    if (ferror(fp)) {
        report_file_error(filename, 0, "读取文件内容失败");
        return -1;
    }
    return 0;
}

static const char *weekday_to_text(Weekday weekday)
{
    int index = (int)weekday;
    if (index < 0 || index >= WEEK_DAYS) {
        return "";
    }
    return WEEKDAY_NAMES[index];
}

static int weekday_from_text(const char *text, Weekday *weekday)
{
    int i;

    if (text == NULL || weekday == NULL) {
        return -1;
    }

    for (i = 0; i < WEEK_DAYS; ++i) {
        if (strcmp(text, WEEKDAY_NAMES[i]) == 0) {
            *weekday = (Weekday)i;
            return 0;
        }
    }
    return -1;
}

static int parse_period_range(const char *text, int *start_period, int *end_period)
{
    int start;
    int end;
    char extra;

    if (text == NULL || start_period == NULL || end_period == NULL) {
        return -1;
    }

    if (sscanf(text, "%d-%d节%c", &start, &end, &extra) != 2) {
        return -1;
    }

    if (start < 1 || end < start || end > CLASS_PERIODS) {
        return -1;
    }

    *start_period = start;
    *end_period = end;
    return 0;
}

static const char *status_to_text(SelectionStatus status)
{
    switch (status) {
    case SEL_COMPLETED:
        return "已完成";
    case SEL_SELECTED:
        return "已选上";
    case SEL_WAITLISTED:
        return "候补中";
    default:
        return "";
    }
}

static int status_from_text(const char *text, SelectionStatus *status)
{
    if (text == NULL || status == NULL) {
        return -1;
    }
    if (strcmp(text, "已完成") == 0) {
        *status = SEL_COMPLETED;
        return 0;
    }
    if (strcmp(text, "已选上") == 0) {
        *status = SEL_SELECTED;
        return 0;
    }
    if (strcmp(text, "候补中") == 0) {
        *status = SEL_WAITLISTED;
        return 0;
    }
    return -1;
}

static int load_config(AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    char line[FILEIO_LINE_MAX];
    int line_no = 0;
    int found = 0;
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_CONFIG_NAME) != 0) {
        fprintf(stderr, "配置文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "无法打开配置文件 %s\n", path);
        return -1;
    }

    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        char *content;
        char *equals;

        ++line_no;

        if (strchr(line, '\n') == NULL && !feof(fp)) {
            fclose(fp);
            report_file_error(FILEIO_CONFIG_NAME, line_no, "配置行过长");
            return -1;
        }

        strip_line_ending(line);
        content = line;
        if (line_no == 1) {
            content = skip_utf8_bom(content);
        }
        content = trim_whitespace(content);

        if (content[0] == '\0' || content[0] == '#') {
            continue;
        }

        equals = strchr(content, '=');
        if (equals == NULL) {
            fclose(fp);
            report_file_error(FILEIO_CONFIG_NAME, line_no, "配置行缺少 '='");
            return -1;
        }

        *equals = '\0';
        {
            char *key = trim_whitespace(content);
            char *value = trim_whitespace(equals + 1);

            if (strcmp(key, "current_term") == 0) {
                if (value[0] == '\0' || strlen(value) >= sizeof(app->current_term)) {
                    fclose(fp);
                    report_file_error(FILEIO_CONFIG_NAME, line_no, "current_term 为空或过长");
                    return -1;
                }
                if (copy_field(app->current_term, sizeof(app->current_term), value) != 0) {
                    fclose(fp);
                    report_file_error(FILEIO_CONFIG_NAME, line_no, "current_term 保存失败");
                    return -1;
                }
                found = 1;
            }
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        report_file_error(FILEIO_CONFIG_NAME, 0, "读取配置文件失败");
        return -1;
    }

    if (fclose(fp) != 0) {
        report_file_error(FILEIO_CONFIG_NAME, 0, "关闭配置文件失败");
        return -1;
    }

    if (!found) {
        report_file_error(FILEIO_CONFIG_NAME, 0, "缺少 current_term 配置项");
        return -1;
    }

    return 0;
}

typedef struct {
    const CourseTable *courses;
    int errors;
} CoursePrerequisiteContext;

static void validate_course_prerequisites(Course *course, void *context)
{
    CoursePrerequisiteContext *ctx = (CoursePrerequisiteContext *)context;
    int i;

    for (i = 0; i < course->prerequisites.count; ++i) {
        const char *code = course->prerequisites.codes[i];
        if (strcmp(code, course->code) == 0) {
            fprintf(stderr, "课程 %s 的先修课程不能是自身\n", course->code);
            ++ctx->errors;
        } else if (course_table_find(ctx->courses, code) == NULL) {
            fprintf(stderr, "课程 %s 的先修课程 %s 不存在\n", course->code, code);
            ++ctx->errors;
        }
    }
}

static int load_courses(AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    char line[FILEIO_LINE_MAX];
    char parsed[FILEIO_LINE_MAX];
    char *fields[CSV_MAX_FIELDS];
    int line_no = 0;
    int row = 0;
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_COURSES_NAME) != 0) {
        fprintf(stderr, "课程文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "无法打开课程文件 %s\n", path);
        return -1;
    }

    if (read_header(fp, FILEIO_COURSES_NAME, COURSE_HEADER, COURSE_FIELD_COUNT, &line_no) != 0) {
        fclose(fp);
        return -1;
    }

    while ((row = read_csv_row(fp, FILEIO_COURSES_NAME, &line_no,
                               line, sizeof(line), parsed, sizeof(parsed),
                               fields, COURSE_FIELD_COUNT)) == 1) {
        char code[COURSE_CODE_LEN];
        char name[COURSE_NAME_LEN];
        char type[COURSE_TYPE_LEN];
        char term[TERM_LEN];
        int credits = 0;
        int prerequisite_count = 0;
        CodeSet prerequisites;
        Course *course;
        TableResult result;

        codeset_clear(&prerequisites);

        if (copy_required_field(code, sizeof(code), fields[0]) != 0 ||
            copy_required_field(name, sizeof(name), fields[1]) != 0 ||
            copy_required_field(type, sizeof(type), fields[2]) != 0 ||
            parse_int(fields[3], &credits) != 0 || credits <= 0 ||
            copy_required_field(term, sizeof(term), fields[4]) != 0 ||
            parse_int(fields[6], &prerequisite_count) != 0 || prerequisite_count < 0 ||
            parse_codeset_field(fields[5], prerequisite_count, &prerequisites,
                                FILEIO_COURSES_NAME, line_no, "先修课程集合") != 0) {
            return fail_loading(fp, FILEIO_COURSES_NAME, line_no, "课程记录字段为空、过长或格式错误");
        }

        if (codeset_contains(&prerequisites, code)) {
            return fail_loading(fp, FILEIO_COURSES_NAME, line_no, "课程不能把自身设为先修课程");
        }

        course = calloc(1, sizeof(*course));
        if (course == NULL) {
            return fail_loading(fp, FILEIO_COURSES_NAME, line_no, "内存不足");
        }

        strcpy(course->code, code);
        strcpy(course->name, name);
        strcpy(course->type, type);
        strcpy(course->term, term);
        course->credits = credits;
        course->prerequisites = prerequisites;

        result = course_table_insert(&app->courses, course);
        if (result != TABLE_OK) {
            free(course);
            if (result == TABLE_DUPLICATE) {
                return fail_loading(fp, FILEIO_COURSES_NAME, line_no, "课程号重复");
            }
            return fail_loading(fp, FILEIO_COURSES_NAME, line_no, "插入课程哈希表失败");
        }
    }

    if (row < 0) {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        report_file_error(FILEIO_COURSES_NAME, 0, "关闭课程文件失败");
        return -1;
    }

    {
        CoursePrerequisiteContext ctx;
        ctx.courses = &app->courses;
        ctx.errors = 0;
        course_table_for_each(&app->courses, validate_course_prerequisites, &ctx);
        if (ctx.errors > 0) {
            return -1;
        }
    }

    return 0;
}

static int load_students(AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    char line[FILEIO_LINE_MAX];
    char parsed[FILEIO_LINE_MAX];
    char *fields[CSV_MAX_FIELDS];
    int line_no = 0;
    int row = 0;
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_STUDENTS_NAME) != 0) {
        fprintf(stderr, "学生文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "无法打开学生文件 %s\n", path);
        return -1;
    }

    if (read_header(fp, FILEIO_STUDENTS_NAME, STUDENT_HEADER, STUDENT_FIELD_COUNT, &line_no) != 0) {
        fclose(fp);
        return -1;
    }

    while ((row = read_csv_row(fp, FILEIO_STUDENTS_NAME, &line_no,
                               line, sizeof(line), parsed, sizeof(parsed),
                               fields, STUDENT_FIELD_COUNT)) == 1) {
        char id[STUDENT_ID_LEN];
        char name[NAME_LEN];
        char gender[GENDER_LEN];
        char major[MAJOR_LEN];
        char class_name[CLASS_NAME_LEN];
        int grade = 0;
        int earned_credits = 0;
        int current_credits = 0;
        int completed_count = 0;
        int max_credits = 0;
        CodeSet completed;
        Student *student;
        TableResult result;
        int i;

        codeset_clear(&completed);

        if (copy_required_field(id, sizeof(id), fields[0]) != 0 ||
            copy_required_field(name, sizeof(name), fields[1]) != 0 ||
            copy_required_field(gender, sizeof(gender), fields[2]) != 0 ||
            copy_required_field(major, sizeof(major), fields[3]) != 0 ||
            copy_required_field(class_name, sizeof(class_name), fields[4]) != 0 ||
            parse_int(fields[5], &grade) != 0 || grade <= 0 ||
            parse_int(fields[6], &earned_credits) != 0 || earned_credits < 0 ||
            parse_int(fields[7], &current_credits) != 0 || current_credits < 0 ||
            parse_int(fields[9], &completed_count) != 0 || completed_count < 0 ||
            parse_int(fields[10], &max_credits) != 0 || max_credits <= 0 ||
            parse_codeset_field(fields[8], completed_count, &completed,
                                FILEIO_STUDENTS_NAME, line_no, "已修课程集合") != 0) {
            return fail_loading(fp, FILEIO_STUDENTS_NAME, line_no, "学生记录字段为空、过长或格式错误");
        }

        for (i = 0; i < completed.count; ++i) {
            if (course_table_find(&app->courses, completed.codes[i]) == NULL) {
                char message[256];
                snprintf(message, sizeof(message), "已修课程 %s 不存在", completed.codes[i]);
                return fail_loading(fp, FILEIO_STUDENTS_NAME, line_no, message);
            }
        }

        student = calloc(1, sizeof(*student));
        if (student == NULL) {
            return fail_loading(fp, FILEIO_STUDENTS_NAME, line_no, "内存不足");
        }

        strcpy(student->id, id);
        strcpy(student->name, name);
        strcpy(student->gender, gender);
        strcpy(student->major, major);
        strcpy(student->class_name, class_name);
        student->grade = grade;
        student->earned_credits = earned_credits;
        student->current_credits = current_credits;
        student->completed_courses = completed;
        student->max_credits = max_credits;

        result = student_table_insert(&app->students, student);
        if (result != TABLE_OK) {
            free(student);
            if (result == TABLE_DUPLICATE) {
                return fail_loading(fp, FILEIO_STUDENTS_NAME, line_no, "学号重复");
            }
            return fail_loading(fp, FILEIO_STUDENTS_NAME, line_no, "插入学生哈希表失败");
        }
    }

    if (row < 0) {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        report_file_error(FILEIO_STUDENTS_NAME, 0, "关闭学生文件失败");
        return -1;
    }

    return 0;
}

static int load_offerings(AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    char line[FILEIO_LINE_MAX];
    char parsed[FILEIO_LINE_MAX];
    char *fields[CSV_MAX_FIELDS];
    int line_no = 0;
    int row = 0;
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_OFFERINGS_NAME) != 0) {
        fprintf(stderr, "开课记录文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "无法打开开课记录文件 %s\n", path);
        return -1;
    }

    if (read_header(fp, FILEIO_OFFERINGS_NAME, OFFERING_HEADER, OFFERING_FIELD_COUNT, &line_no) != 0) {
        fclose(fp);
        return -1;
    }

    while ((row = read_csv_row(fp, FILEIO_OFFERINGS_NAME, &line_no,
                               line, sizeof(line), parsed, sizeof(parsed),
                               fields, OFFERING_FIELD_COUNT)) == 1) {
        char id[OFFERING_ID_LEN];
        char course_code[COURSE_CODE_LEN];
        char week_text[32];
        char time_text[32];
        char teacher[TEACHER_NAME_LEN];
        char term[TERM_LEN];
        int capacity = 0;
        int enrolled = 0;
        int start_period = 0;
        int end_period = 0;
        Weekday weekday;
        Course *course;
        Offering *offering;
        WaitQueue *queue;

        if (copy_required_field(id, sizeof(id), fields[0]) != 0 ||
            copy_required_field(course_code, sizeof(course_code), fields[1]) != 0 ||
            parse_int(fields[2], &capacity) != 0 || capacity <= 0 ||
            copy_required_field(week_text, sizeof(week_text), fields[3]) != 0 ||
            copy_required_field(time_text, sizeof(time_text), fields[4]) != 0 ||
            parse_int(fields[5], &enrolled) != 0 || enrolled < 0 ||
            copy_required_field(teacher, sizeof(teacher), fields[6]) != 0 ||
            copy_required_field(term, sizeof(term), fields[7]) != 0 ||
            weekday_from_text(week_text, &weekday) != 0 ||
            parse_period_range(time_text, &start_period, &end_period) != 0) {
            return fail_loading(fp, FILEIO_OFFERINGS_NAME, line_no, "开课记录字段为空、过长或格式错误");
        }

        if (offering_list_find(app->offerings, id) != NULL) {
            return fail_loading(fp, FILEIO_OFFERINGS_NAME, line_no, "开课记录编号重复");
        }

        course = course_table_find(&app->courses, course_code);
        if (course == NULL) {
            return fail_loading(fp, FILEIO_OFFERINGS_NAME, line_no, "开课记录引用的课程不存在");
        }

        offering = calloc(1, sizeof(*offering));
        if (offering == NULL) {
            return fail_loading(fp, FILEIO_OFFERINGS_NAME, line_no, "内存不足");
        }
        queue = wait_queue_create();
        if (queue == NULL) {
            free(offering);
            return fail_loading(fp, FILEIO_OFFERINGS_NAME, line_no, "候补队列分配失败");
        }

        strcpy(offering->id, id);
        offering->course = course;
        offering->capacity = capacity;
        offering->weekday = weekday;
        offering->start_period = start_period;
        offering->end_period = end_period;
        offering->enrolled_count = enrolled;
        strcpy(offering->teacher, teacher);
        strcpy(offering->term, term);
        offering->wait_queue = queue;

        if (offering_list_append(&app->offerings, offering) != 0) {
            wait_queue_destroy(queue);
            free(offering);
            return fail_loading(fp, FILEIO_OFFERINGS_NAME, line_no, "追加开课记录失败");
        }
    }

    if (row < 0) {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        report_file_error(FILEIO_OFFERINGS_NAME, 0, "关闭开课记录文件失败");
        return -1;
    }

    return 0;
}

static int load_selections(AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    char line[FILEIO_LINE_MAX];
    char parsed[FILEIO_LINE_MAX];
    char *fields[CSV_MAX_FIELDS];
    int line_no = 0;
    int row = 0;
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_SELECTIONS_NAME) != 0) {
        fprintf(stderr, "选课记录文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "无法打开选课记录文件 %s\n", path);
        return -1;
    }

    if (read_header(fp, FILEIO_SELECTIONS_NAME, SELECTION_HEADER, SELECTION_FIELD_COUNT, &line_no) != 0) {
        fclose(fp);
        return -1;
    }

    while ((row = read_csv_row(fp, FILEIO_SELECTIONS_NAME, &line_no,
                               line, sizeof(line), parsed, sizeof(parsed),
                               fields, SELECTION_FIELD_COUNT)) == 1) {
        char record_id[RECORD_ID_LEN];
        char student_id[STUDENT_ID_LEN];
        char offering_id[OFFERING_ID_LEN];
        char select_time[TIME_STR_LEN];
        char status_text[16];
        SelectionStatus status;
        int grade = -1;
        int earned_credits = 0;
        Student *student;
        Offering *offering;
        Selection *selection;

        if (copy_required_field(record_id, sizeof(record_id), fields[0]) != 0 ||
            copy_required_field(student_id, sizeof(student_id), fields[1]) != 0 ||
            copy_required_field(offering_id, sizeof(offering_id), fields[2]) != 0 ||
            copy_required_field(select_time, sizeof(select_time), fields[3]) != 0 ||
            copy_required_field(status_text, sizeof(status_text), fields[4]) != 0 ||
            status_from_text(status_text, &status) != 0) {
            return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "选课记录字段为空、过长或状态非法");
        }

        if (status == SEL_COMPLETED) {
            if (fields[5][0] == '\0' || fields[6][0] == '\0' ||
                parse_int(fields[5], &grade) != 0 || grade < 0 || grade > 100 ||
                parse_int(fields[6], &earned_credits) != 0 || earned_credits < 0) {
                return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "已完成记录的成绩或学分非法");
            }
        } else {
            if (fields[5][0] != '\0' || fields[6][0] != '\0') {
                return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "非已完成记录不应有成绩或获得学分");
            }
            grade = -1;
            earned_credits = 0;
        }

        student = student_table_find(&app->students, student_id);
        if (student == NULL) {
            return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "选课记录引用的学生不存在");
        }

        offering = offering_list_find(app->offerings, offering_id);
        if (offering == NULL) {
            return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "选课记录引用的开课记录不存在");
        }

        selection = calloc(1, sizeof(*selection));
        if (selection == NULL) {
            return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "内存不足");
        }

        strcpy(selection->record_id, record_id);
        selection->student = student;
        selection->offering = offering;
        strcpy(selection->select_time, select_time);
        selection->status = status;
        selection->grade = grade;
        selection->earned_credits = earned_credits;

        if (selection_list_append(student, selection) != 0) {
            free(selection);
            return fail_loading(fp, FILEIO_SELECTIONS_NAME, line_no, "追加个人选课记录失败");
        }
    }

    if (row < 0) {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        report_file_error(FILEIO_SELECTIONS_NAME, 0, "关闭选课记录文件失败");
        return -1;
    }

    return 0;
}

static int load_waitlist(AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    char line[FILEIO_LINE_MAX];
    char parsed[FILEIO_LINE_MAX];
    char *fields[CSV_MAX_FIELDS];
    int line_no = 0;
    int row = 0;
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_WAITLIST_NAME) != 0) {
        fprintf(stderr, "候补文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        fprintf(stderr, "无法打开候补文件 %s\n", path);
        return -1;
    }

    if (read_header(fp, FILEIO_WAITLIST_NAME, WAITLIST_HEADER, WAITLIST_FIELD_COUNT, &line_no) != 0) {
        fclose(fp);
        return -1;
    }

    while ((row = read_csv_row(fp, FILEIO_WAITLIST_NAME, &line_no,
                               line, sizeof(line), parsed, sizeof(parsed),
                               fields, WAITLIST_FIELD_COUNT)) == 1) {
        char queue_id[QUEUE_ID_LEN];
        char offering_id[OFFERING_ID_LEN];
        char student_id[STUDENT_ID_LEN];
        char enqueue_time[TIME_STR_LEN];
        Student *student;
        Offering *offering;
        Selection *selection;

        if (copy_required_field(queue_id, sizeof(queue_id), fields[0]) != 0 ||
            copy_required_field(offering_id, sizeof(offering_id), fields[1]) != 0 ||
            copy_required_field(student_id, sizeof(student_id), fields[2]) != 0 ||
            copy_required_field(enqueue_time, sizeof(enqueue_time), fields[3]) != 0) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "候补记录字段为空或过长");
        }

        student = student_table_find(&app->students, student_id);
        if (student == NULL) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "候补记录引用的学生不存在");
        }

        offering = offering_list_find(app->offerings, offering_id);
        if (offering == NULL) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "候补记录引用的开课记录不存在");
        }

        if (offering->wait_queue == NULL) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "开课记录没有候补队列");
        }

        selection = selection_find_by_offering_status(student, offering, SEL_WAITLISTED);
        if (selection == NULL) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "候补记录找不到对应的候补中选课记录");
        }

        if (waitlist_contains(offering->wait_queue, selection)) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "同一候补请求被重复加入队列");
        }

        if (waitlist_enqueue(offering->wait_queue, queue_id, enqueue_time, selection) == NULL) {
            return fail_loading(fp, FILEIO_WAITLIST_NAME, line_no, "候补记录入队失败");
        }
    }

    if (row < 0) {
        fclose(fp);
        return -1;
    }

    if (fclose(fp) != 0) {
        report_file_error(FILEIO_WAITLIST_NAME, 0, "关闭候补文件失败");
        return -1;
    }

    return 0;
}

static int compare_student_id(const void *left, const void *right)
{
    const Student *a = *(Student * const *)left;
    const Student *b = *(Student * const *)right;
    return strcmp(a->id, b->id);
}

static int compare_course_code(const void *left, const void *right)
{
    const Course *a = *(Course * const *)left;
    const Course *b = *(Course * const *)right;
    return strcmp(a->code, b->code);
}

static int compare_selection_id(const void *left, const void *right)
{
    const Selection *a = *(Selection * const *)left;
    const Selection *b = *(Selection * const *)right;
    return strcmp(a->record_id, b->record_id);
}

static int compare_wait_node_id(const void *left, const void *right)
{
    const WaitNode *a = *(WaitNode * const *)left;
    const WaitNode *b = *(WaitNode * const *)right;
    return strcmp(a->queue_id, b->queue_id);
}

typedef struct {
    Student **items;
    int count;
} StudentBuilder;

static void collect_student_visit(Student *student, void *context)
{
    StudentBuilder *builder = (StudentBuilder *)context;
    builder->items[builder->count++] = student;
}

static int collect_students(const AppState *app, Student ***out_items, int *out_count)
{
    Student **items;
    StudentBuilder builder;
    int count;

    *out_items = NULL;
    *out_count = 0;

    count = app->students.size;
    if (count <= 0) {
        return 0;
    }

    items = malloc((size_t)count * sizeof(*items));
    if (items == NULL) {
        return -1;
    }

    builder.items = items;
    builder.count = 0;
    student_table_for_each(&app->students, collect_student_visit, &builder);
    if (builder.count != count) {
        free(items);
        return -1;
    }

    *out_items = items;
    *out_count = count;
    return 0;
}

typedef struct {
    Course **items;
    int count;
} CourseBuilder;

static void collect_course_visit(Course *course, void *context)
{
    CourseBuilder *builder = (CourseBuilder *)context;
    builder->items[builder->count++] = course;
}

static int collect_courses(const AppState *app, Course ***out_items, int *out_count)
{
    Course **items;
    CourseBuilder builder;
    int count;

    *out_items = NULL;
    *out_count = 0;

    count = app->courses.size;
    if (count <= 0) {
        return 0;
    }

    items = malloc((size_t)count * sizeof(*items));
    if (items == NULL) {
        return -1;
    }

    builder.items = items;
    builder.count = 0;
    course_table_for_each(&app->courses, collect_course_visit, &builder);
    if (builder.count != count) {
        free(items);
        return -1;
    }

    *out_items = items;
    *out_count = count;
    return 0;
}

static int collect_offerings(const AppState *app, Offering ***out_items, int *out_count)
{
    Offering **items;
    Offering *current;
    int count;
    int i;

    *out_items = NULL;
    *out_count = 0;

    count = offering_list_count(app->offerings);
    if (count <= 0) {
        return 0;
    }

    items = malloc((size_t)count * sizeof(*items));
    if (items == NULL) {
        return -1;
    }

    current = app->offerings;
    for (i = 0; i < count; ++i) {
        items[i] = current;
        current = current->next;
    }

    *out_items = items;
    *out_count = count;
    return 0;
}

typedef struct {
    int count;
} SelectionCounter;

static void count_selection_visit(Student *student, void *context)
{
    SelectionCounter *counter = (SelectionCounter *)context;
    Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        ++counter->count;
    }
}

typedef struct {
    Selection **items;
    int count;
} SelectionBuilder;

static void collect_selection_visit(Student *student, void *context)
{
    SelectionBuilder *builder = (SelectionBuilder *)context;
    Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        builder->items[builder->count++] = selection;
    }
}

static int collect_selections(const AppState *app, Selection ***out_items, int *out_count)
{
    SelectionCounter counter;
    SelectionBuilder builder;
    Selection **items;
    int count;

    *out_items = NULL;
    *out_count = 0;

    counter.count = 0;
    student_table_for_each(&app->students, count_selection_visit, &counter);
    count = counter.count;
    if (count <= 0) {
        return 0;
    }

    items = malloc((size_t)count * sizeof(*items));
    if (items == NULL) {
        return -1;
    }

    builder.items = items;
    builder.count = 0;
    student_table_for_each(&app->students, collect_selection_visit, &builder);
    if (builder.count != count) {
        free(items);
        return -1;
    }

    *out_items = items;
    *out_count = count;
    return 0;
}

static int collect_wait_nodes(const AppState *app, WaitNode ***out_items, int *out_count)
{
    WaitNode **items;
    Offering *offering;
    WaitNode *node;
    int count = 0;
    int index = 0;

    *out_items = NULL;
    *out_count = 0;

    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        if (offering->wait_queue != NULL) {
            count += offering->wait_queue->count;
        }
    }

    if (count <= 0) {
        return 0;
    }

    items = malloc((size_t)count * sizeof(*items));
    if (items == NULL) {
        return -1;
    }

    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        WaitQueue *queue = offering->wait_queue;
        if (queue == NULL) {
            continue;
        }
        for (node = queue->head; node != NULL; node = node->next) {
            items[index++] = node;
        }
    }

    if (index != count) {
        free(items);
        return -1;
    }

    *out_items = items;
    *out_count = count;
    return 0;
}

static int parse_sequence_number(const char *id, char prefix, int *number)
{
    const char *p;
    long value = 0;

    if (id == NULL || number == NULL || id[0] != prefix || id[1] == '\0') {
        return -1;
    }

    for (p = id + 1; *p != '\0'; ++p) {
        if (*p < '0' || *p > '9') {
            return -1;
        }
        value = value * 10 + (*p - '0');
        if (value > INT_MAX) {
            return -1;
        }
    }

    *number = (int)value;
    return 0;
}

static int validate_selection_ids(Selection **items, int count, int *next_number)
{
    int i;
    int maximum = 0;

    if (count > 1) {
        qsort(items, (size_t)count, sizeof(*items), compare_selection_id);
    }

    for (i = 0; i < count; ++i) {
        int number;
        if (parse_sequence_number(items[i]->record_id, 'X', &number) != 0) {
            fprintf(stderr, "选课记录编号非法：%s\n", items[i]->record_id);
            return -1;
        }
        if (i > 0 && strcmp(items[i - 1]->record_id, items[i]->record_id) == 0) {
            fprintf(stderr, "选课记录编号重复：%s\n", items[i]->record_id);
            return -1;
        }
        if (number > maximum) {
            maximum = number;
        }
    }

    if (maximum == INT_MAX) {
        fprintf(stderr, "选课记录流水号已达到上限\n");
        return -1;
    }

    *next_number = maximum + 1;
    return 0;
}

static int validate_waitlist_ids(WaitNode **items, int count, int *next_number)
{
    int i;
    int maximum = 0;

    if (count > 1) {
        qsort(items, (size_t)count, sizeof(*items), compare_wait_node_id);
    }

    for (i = 0; i < count; ++i) {
        int number;
        if (parse_sequence_number(items[i]->queue_id, 'H', &number) != 0) {
            fprintf(stderr, "候补排队编号非法：%s\n", items[i]->queue_id);
            return -1;
        }
        if (i > 0 && strcmp(items[i - 1]->queue_id, items[i]->queue_id) == 0) {
            fprintf(stderr, "候补排队编号重复：%s\n", items[i]->queue_id);
            return -1;
        }
        if (number > maximum) {
            maximum = number;
        }
    }

    if (maximum == INT_MAX) {
        fprintf(stderr, "候补排队流水号已达到上限\n");
        return -1;
    }

    *next_number = maximum + 1;
    return 0;
}

static void print_rule1_conflict(const Student *student,
                                 const Selection *first,
                                 const Selection *second)
{
    printf("  规则1冲突：学号 %s，课程 %s，%s %s 与 %s %s\n",
           student->id,
           first->offering->course->code,
           status_to_text(first->status), first->offering->id,
           status_to_text(second->status), second->offering->id);
}

static int validate_and_rebuild_dataset(AppState *app, ValidationReport *report_out)
{
    ValidationReport report;
    Student **students = NULL;
    Offering **offerings = NULL;
    Selection **selections = NULL;
    WaitNode **wait_nodes = NULL;
    int *offering_file_counts = NULL;
    int student_count = 0;
    int offering_count = 0;
    int selection_count = 0;
    int wait_node_count = 0;
    int i;
    int waitlisted_selection_count = 0;
    int status = -1;

    memset(&report, 0, sizeof(report));

    if (collect_students(app, &students, &student_count) != 0 ||
        collect_offerings(app, &offerings, &offering_count) != 0 ||
        collect_selections(app, &selections, &selection_count) != 0 ||
        collect_wait_nodes(app, &wait_nodes, &wait_node_count) != 0) {
        fprintf(stderr, "数据校验失败：内存分配失败\n");
        goto cleanup;
    }

    if (student_count > 1) {
        qsort(students, (size_t)student_count, sizeof(*students), compare_student_id);
    }

    if (validate_selection_ids(selections, selection_count, &app->next_selection_no) != 0 ||
        validate_waitlist_ids(wait_nodes, wait_node_count, &app->next_waitlist_no) != 0) {
        goto cleanup;
    }

    if (offering_count > 0) {
        offering_file_counts = malloc((size_t)offering_count * sizeof(*offering_file_counts));
        if (offering_file_counts == NULL) {
            fprintf(stderr, "数据校验失败：内存分配失败\n");
            goto cleanup;
        }
    }

    for (i = 0; i < offering_count; ++i) {
        offering_file_counts[i] = offerings[i]->enrolled_count;
        offerings[i]->enrolled_count = 0;
    }

    for (i = 0; i < student_count; ++i) {
        Student *student = students[i];
        CodeSet old_completed = student->completed_courses;
        int old_earned = student->earned_credits;
        int old_current = student->current_credits;
        Selection *selection;

        student->earned_credits = 0;
        student->current_credits = 0;
        codeset_clear(&student->completed_courses);
        memset(student->timetable, 0, sizeof(student->timetable));

        for (selection = student->selections; selection != NULL; selection = selection->next) {
            Offering *offering = selection->offering;
            Course *course;

            if (offering == NULL || offering->course == NULL) {
                fprintf(stderr, "数据校验失败：选课记录 %s 缺少开课记录或课程\n",
                        selection->record_id);
                goto cleanup;
            }
            course = offering->course;

            if (selection->status != SEL_WAITLISTED) {
                ++offering->enrolled_count;
            }

            if (selection->status == SEL_COMPLETED) {
                if (codeset_add(&student->completed_courses, course->code) != 0) {
                    fprintf(stderr, "数据校验失败：学生 %s 的已修课程集合无法加入 %s\n",
                            student->id, course->code);
                    goto cleanup;
                }
                student->earned_credits += selection->earned_credits;
            } else if (selection->status == SEL_SELECTED &&
                       strcmp(offering->term, app->current_term) == 0) {
                Offering *conflict_with = NULL;
                int period;

                student->current_credits += course->credits;

                for (period = offering->start_period; period <= offering->end_period; ++period) {
                    if (student->timetable[offering->weekday][period - 1] != NULL) {
                        conflict_with = student->timetable[offering->weekday][period - 1];
                        break;
                    }
                }

                if (conflict_with != NULL) {
                    ++report.time_conflicts;
                    printf("  时间冲突：学号 %s，教学班 %s 与 %s 时段重叠\n",
                           student->id, offering->id, conflict_with->id);
                } else {
                    for (period = offering->start_period; period <= offering->end_period; ++period) {
                        student->timetable[offering->weekday][period - 1] = offering;
                    }
                }
            }

            if (selection->status == SEL_WAITLISTED) {
                ++waitlisted_selection_count;
            }
        }

        if (!codeset_equal(&old_completed, &student->completed_courses)) {
            ++report.completed_set_mismatches;
            printf("  已修课程集合不一致：学号 %s，文件中的汇总与选课明细不同，已按明细重算\n",
                   student->id);
        }

        if (old_earned != student->earned_credits || old_current != student->current_credits) {
            ++report.credit_mismatches;
            printf("  学分缓存不一致：学号 %s，已修 %d->%d，本学期 %d->%d，已按明细重算\n",
                   student->id, old_earned, student->earned_credits,
                   old_current, student->current_credits);
        }

        {
            Selection *first;
            for (first = student->selections; first != NULL; first = first->next) {
                Selection *second;
                if (strcmp(first->offering->term, app->current_term) != 0) {
                    continue;
                }
                if (first->status != SEL_SELECTED) {
                    continue;
                }
                for (second = first->next; second != NULL; second = second->next) {
                    if (second->status == SEL_SELECTED &&
                        strcmp(second->offering->term, app->current_term) == 0 &&
                        strcmp(first->offering->course->code,
                               second->offering->course->code) == 0) {
                        ++report.rule1_conflicts;
                        print_rule1_conflict(student, first, second);
                    }
                }
            }
        }
    }

    for (i = 0; i < offering_count; ++i) {
        if (offerings[i]->enrolled_count != offering_file_counts[i]) {
            ++report.offering_count_mismatches;
            printf("  已选人数不一致：开课记录 %s，文件 %d，按明细重算后 %d\n",
                   offerings[i]->id, offering_file_counts[i], offerings[i]->enrolled_count);
        }
    }

    for (i = 0; i < student_count; ++i) {
        Selection *selection;
        for (selection = students[i]->selections; selection != NULL; selection = selection->next) {
            if (selection->status == SEL_WAITLISTED) {
                WaitQueue *queue = selection->offering->wait_queue;
                if (queue == NULL || !waitlist_contains(queue, selection)) {
                    ++report.waitlist_mismatches;
                    printf("  候补不一致：选课记录 %s 没有对应的候补队列结点\n",
                           selection->record_id);
                }
            }
        }
    }

    if (waitlisted_selection_count != wait_node_count) {
        int difference = waitlisted_selection_count - wait_node_count;
        if (difference < 0) {
            difference = -difference;
        }
        report.waitlist_mismatches += difference;
        printf("  候补不一致：候补中选课记录 %d 条，候补队列结点 %d 个\n",
               waitlisted_selection_count, wait_node_count);
    }

    {
        Offering *offering;
        for (offering = app->offerings; offering != NULL; offering = offering->next) {
            WaitQueue *queue = offering->wait_queue;
            WaitNode *node;
            if (queue == NULL) {
                continue;
            }
            for (node = queue->head; node != NULL; node = node->next) {
                if (node->selection == NULL ||
                    node->selection->status != SEL_WAITLISTED ||
                    node->selection->offering != offering) {
                    ++report.waitlist_mismatches;
                    printf("  候补不一致：开课记录 %s 的候补结点关联了错误的选课记录\n",
                           offering->id);
                }
            }
        }
    }

    report.total_warnings = report.rule1_conflicts +
                            report.completed_set_mismatches +
                            report.credit_mismatches +
                            report.offering_count_mismatches +
                            report.time_conflicts +
                            report.waitlist_mismatches;

    if (report.total_warnings == 0) {
        printf("数据校验通过：未发现警告。\n");
    } else {
        printf("数据校验完成：规则1冲突 %d 处，其他警告 %d 条，合计 %d 条。\n",
               report.rule1_conflicts,
               report.total_warnings - report.rule1_conflicts,
               report.total_warnings);
    }

    if (report_out != NULL) {
        *report_out = report;
    }

    status = 0;

cleanup:
    free(students);
    free(offerings);
    free(selections);
    free(wait_nodes);
    free(offering_file_counts);
    return status;
}

int fileio_load_all(AppState *app, const char *data_dir, ValidationReport *report)
{
    if (report != NULL) {
        memset(report, 0, sizeof(*report));
    }

    if (app == NULL || data_dir == NULL) {
        fprintf(stderr, "加载数据失败：参数为空\n");
        return -1;
    }

    if (app->students.buckets == NULL || app->courses.buckets == NULL) {
        fprintf(stderr, "加载数据失败：AppState 尚未初始化\n");
        return -1;
    }

    if (app->students.size != 0 || app->courses.size != 0 || app->offerings != NULL) {
        fprintf(stderr, "加载数据失败：AppState 不是空状态\n");
        return -1;
    }

    if (load_config(app, data_dir) != 0) {
        return -1;
    }

    if (load_courses(app, data_dir) != 0) {
        return -1;
    }

    if (load_students(app, data_dir) != 0) {
        return -1;
    }

    if (load_offerings(app, data_dir) != 0) {
        return -1;
    }

    if (load_selections(app, data_dir) != 0) {
        return -1;
    }

    if (load_waitlist(app, data_dir) != 0) {
        return -1;
    }

    if (validate_and_rebuild_dataset(app, report) != 0) {
        return -1;
    }

    return 0;
}

static void write_csv_header(FILE *fp, const char *const *header, int count)
{
    int i;

    for (i = 0; i < count; ++i) {
        if (i > 0) {
            fputc(',', fp);
        }
        csv_write_field(fp, header[i]);
    }
    fputs("\r\n", fp);
}

static int save_students(const AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    Student **students = NULL;
    int count = 0;
    int i;
    FILE *fp;

    if (collect_students(app, &students, &count) != 0) {
        fprintf(stderr, "保存失败：收集学生数据失败\n");
        return -1;
    }

    if (make_path(path, sizeof(path), data_dir, FILEIO_STUDENTS_NAME) != 0) {
        free(students);
        fprintf(stderr, "保存失败：学生文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "wb");
    if (fp == NULL) {
        free(students);
        fprintf(stderr, "保存失败：无法打开 %s\n", path);
        return -1;
    }

    if (count > 1) {
        qsort(students, (size_t)count, sizeof(*students), compare_student_id);
    }

    fputs("\xEF\xBB\xBF", fp);
    write_csv_header(fp, STUDENT_HEADER, STUDENT_FIELD_COUNT);

    for (i = 0; i < count; ++i) {
        Student *student = students[i];
        char code_buffer[MAX_CODE_SET * COURSE_CODE_LEN];

        if (codeset_to_string(&student->completed_courses, code_buffer, sizeof(code_buffer)) != 0) {
            fclose(fp);
            free(students);
            fprintf(stderr, "保存失败：学生 %s 的已修课程集合过长\n", student->id);
            return -1;
        }

        csv_write_field(fp, student->id);
        fputc(',', fp);
        csv_write_field(fp, student->name);
        fputc(',', fp);
        csv_write_field(fp, student->gender);
        fputc(',', fp);
        csv_write_field(fp, student->major);
        fputc(',', fp);
        csv_write_field(fp, student->class_name);
        fputc(',', fp);
        fprintf(fp, "%d,%d,%d,", student->grade, student->earned_credits,
                student->current_credits);
        csv_write_field(fp, code_buffer);
        fputc(',', fp);
        fprintf(fp, "%d,%d\r\n", student->completed_courses.count, student->max_credits);
    }

    if (ferror(fp) || fclose(fp) != 0) {
        free(students);
        fprintf(stderr, "保存失败：写入 %s 时出错\n", path);
        return -1;
    }

    free(students);
    return 0;
}

static int save_courses(const AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    Course **courses = NULL;
    int count = 0;
    int i;
    FILE *fp;

    if (collect_courses(app, &courses, &count) != 0) {
        fprintf(stderr, "保存失败：收集课程数据失败\n");
        return -1;
    }

    if (make_path(path, sizeof(path), data_dir, FILEIO_COURSES_NAME) != 0) {
        free(courses);
        fprintf(stderr, "保存失败：课程文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "wb");
    if (fp == NULL) {
        free(courses);
        fprintf(stderr, "保存失败：无法打开 %s\n", path);
        return -1;
    }

    if (count > 1) {
        qsort(courses, (size_t)count, sizeof(*courses), compare_course_code);
    }

    fputs("\xEF\xBB\xBF", fp);
    write_csv_header(fp, COURSE_HEADER, COURSE_FIELD_COUNT);

    for (i = 0; i < count; ++i) {
        Course *course = courses[i];
        char code_buffer[MAX_CODE_SET * COURSE_CODE_LEN];

        if (codeset_to_string(&course->prerequisites, code_buffer, sizeof(code_buffer)) != 0) {
            fclose(fp);
            free(courses);
            fprintf(stderr, "保存失败：课程 %s 的先修课程集合过长\n", course->code);
            return -1;
        }

        csv_write_field(fp, course->code);
        fputc(',', fp);
        csv_write_field(fp, course->name);
        fputc(',', fp);
        csv_write_field(fp, course->type);
        fputc(',', fp);
        fprintf(fp, "%d,", course->credits);
        csv_write_field(fp, course->term);
        fputc(',', fp);
        csv_write_field(fp, code_buffer);
        fprintf(fp, ",%d\r\n", course->prerequisites.count);
    }

    if (ferror(fp) || fclose(fp) != 0) {
        free(courses);
        fprintf(stderr, "保存失败：写入 %s 时出错\n", path);
        return -1;
    }

    free(courses);
    return 0;
}

static int save_offerings(const AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    Offering *offering;
    char time_buffer[32];
    FILE *fp;

    if (make_path(path, sizeof(path), data_dir, FILEIO_OFFERINGS_NAME) != 0) {
        fprintf(stderr, "保存失败：开课记录文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "wb");
    if (fp == NULL) {
        fprintf(stderr, "保存失败：无法打开 %s\n", path);
        return -1;
    }

    fputs("\xEF\xBB\xBF", fp);
    write_csv_header(fp, OFFERING_HEADER, OFFERING_FIELD_COUNT);

    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        if (snprintf(time_buffer, sizeof(time_buffer), "%d-%d节",
                     offering->start_period, offering->end_period) < 0) {
            fclose(fp);
            fprintf(stderr, "保存失败：开课记录 %s 的上课时间格式化失败\n", offering->id);
            return -1;
        }

        csv_write_field(fp, offering->id);
        fputc(',', fp);
        csv_write_field(fp, offering->course->code);
        fputc(',', fp);
        fprintf(fp, "%d,", offering->capacity);
        csv_write_field(fp, weekday_to_text(offering->weekday));
        fputc(',', fp);
        csv_write_field(fp, time_buffer);
        fputc(',', fp);
        fprintf(fp, "%d,", offering->enrolled_count);
        csv_write_field(fp, offering->teacher);
        fputc(',', fp);
        csv_write_field(fp, offering->term);
        fputs("\r\n", fp);
    }

    if (ferror(fp) || fclose(fp) != 0) {
        fprintf(stderr, "保存失败：写入 %s 时出错\n", path);
        return -1;
    }
    return 0;
}

static int save_selections(const AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    Selection **selections = NULL;
    int count = 0;
    int i;
    FILE *fp;

    if (collect_selections(app, &selections, &count) != 0) {
        fprintf(stderr, "保存失败：收集选课记录失败\n");
        return -1;
    }

    if (make_path(path, sizeof(path), data_dir, FILEIO_SELECTIONS_NAME) != 0) {
        free(selections);
        fprintf(stderr, "保存失败：选课记录文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "wb");
    if (fp == NULL) {
        free(selections);
        fprintf(stderr, "保存失败：无法打开 %s\n", path);
        return -1;
    }

    if (count > 1) {
        qsort(selections, (size_t)count, sizeof(*selections), compare_selection_id);
    }

    fputs("\xEF\xBB\xBF", fp);
    write_csv_header(fp, SELECTION_HEADER, SELECTION_FIELD_COUNT);

    for (i = 0; i < count; ++i) {
        Selection *selection = selections[i];

        csv_write_field(fp, selection->record_id);
        fputc(',', fp);
        csv_write_field(fp, selection->student->id);
        fputc(',', fp);
        csv_write_field(fp, selection->offering->id);
        fputc(',', fp);
        csv_write_field(fp, selection->select_time);
        fputc(',', fp);
        csv_write_field(fp, status_to_text(selection->status));
        fputc(',', fp);

        if (selection->status == SEL_COMPLETED) {
            fprintf(fp, "%d,%d", selection->grade, selection->earned_credits);
        } else {
            fputc(',', fp);
        }
        fputs("\r\n", fp);
    }

    if (ferror(fp) || fclose(fp) != 0) {
        free(selections);
        fprintf(stderr, "保存失败：写入 %s 时出错\n", path);
        return -1;
    }

    free(selections);
    return 0;
}

static int save_waitlist(const AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    WaitNode **nodes = NULL;
    int count = 0;
    int i;
    FILE *fp;

    if (collect_wait_nodes(app, &nodes, &count) != 0) {
        fprintf(stderr, "保存失败：收集候补记录失败\n");
        return -1;
    }

    if (make_path(path, sizeof(path), data_dir, FILEIO_WAITLIST_NAME) != 0) {
        free(nodes);
        fprintf(stderr, "保存失败：候补文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "wb");
    if (fp == NULL) {
        free(nodes);
        fprintf(stderr, "保存失败：无法打开 %s\n", path);
        return -1;
    }

    if (count > 1) {
        qsort(nodes, (size_t)count, sizeof(*nodes), compare_wait_node_id);
    }

    fputs("\xEF\xBB\xBF", fp);
    write_csv_header(fp, WAITLIST_HEADER, WAITLIST_FIELD_COUNT);

    for (i = 0; i < count; ++i) {
        WaitNode *node = nodes[i];

        if (node->selection == NULL || node->selection->student == NULL ||
            node->selection->offering == NULL) {
            fclose(fp);
            free(nodes);
            fprintf(stderr, "保存失败：候补结点缺少关联选课记录\n");
            return -1;
        }

        csv_write_field(fp, node->queue_id);
        fputc(',', fp);
        csv_write_field(fp, node->selection->offering->id);
        fputc(',', fp);
        csv_write_field(fp, node->selection->student->id);
        fputc(',', fp);
        csv_write_field(fp, node->enqueue_time);
        fputs("\r\n", fp);
    }

    if (ferror(fp) || fclose(fp) != 0) {
        free(nodes);
        fprintf(stderr, "保存失败：写入 %s 时出错\n", path);
        return -1;
    }

    free(nodes);
    return 0;
}

static int save_config(const AppState *app, const char *data_dir)
{
    char path[FILEIO_PATH_MAX];
    FILE *fp;

    if (app->current_term[0] == '\0') {
        fprintf(stderr, "保存失败：当前学期为空\n");
        return -1;
    }

    if (make_path(path, sizeof(path), data_dir, FILEIO_CONFIG_NAME) != 0) {
        fprintf(stderr, "保存失败：配置文件路径过长\n");
        return -1;
    }

    fp = fopen(path, "wb");
    if (fp == NULL) {
        fprintf(stderr, "保存失败：无法打开 %s\n", path);
        return -1;
    }

    fprintf(fp, "current_term=%s\r\n", app->current_term);

    if (ferror(fp) || fclose(fp) != 0) {
        fprintf(stderr, "保存失败：写入 %s 时出错\n", path);
        return -1;
    }
    return 0;
}

int fileio_save_all(const AppState *app, const char *data_dir)
{
    if (app == NULL || data_dir == NULL) {
        fprintf(stderr, "保存失败：参数为空\n");
        return -1;
    }

    if (save_students(app, data_dir) != 0) {
        return -1;
    }
    if (save_courses(app, data_dir) != 0) {
        return -1;
    }
    if (save_offerings(app, data_dir) != 0) {
        return -1;
    }
    if (save_selections(app, data_dir) != 0) {
        return -1;
    }
    if (save_waitlist(app, data_dir) != 0) {
        return -1;
    }
    if (save_config(app, data_dir) != 0) {
        return -1;
    }

    return 0;
}
