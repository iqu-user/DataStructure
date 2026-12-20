/*
 * 高校选课管理系统 —— Windows 原生桌面界面
 *
 * 所有业务仍然调用已有的 catalog / enrollment / query / fileio 模块。
 * 本文件只负责窗口、控件、表单、消息和界面文字，不重新实现选课规则。
 */

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0601
#define _WIN32_IE 0x0600

#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "app.h"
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

#define APP_CLIENT_W 1220
#define APP_CLIENT_H 780
#define TOPBAR_H 72
#define SIDEBAR_W 208
#define CONTENT_X 236
#define CONTENT_RIGHT 24
#define TITLE_Y 82
#define HINT_Y 111
#define TOOLBAR_Y 136
#define LIST_Y 184
#define FOOTER_H 36

#define ID_NAV_BASE 1000
#define ID_TOOL_BASE 1100
#define ID_SAVE_BUTTON 1200
#define ID_STUDENT_COMBO 1300
#define ID_QUERY_OUTPUT 1301
#define ID_LIST_VIEW 1302
#define ID_FORM_OK 1400
#define ID_FORM_CANCEL 1401
#define ID_FORM_FIRST_EDIT 1500
#define ID_FORM_FIRST_STATIC 1600

#define MAX_FORM_FIELDS 8
#define QUERY_BUFFER_SIZE 65536

#define COLOR_TOPBAR RGB(30, 41, 59)
#define COLOR_TOPBAR_MUTED RGB(203, 213, 225)
#define COLOR_SIDEBAR RGB(241, 245, 249)
#define COLOR_APP_BG RGB(248, 250, 252)
#define COLOR_TEXT RGB(15, 23, 42)
#define COLOR_MUTED RGB(100, 116, 139)
#define COLOR_ACCENT RGB(37, 99, 235)
#define COLOR_BORDER RGB(226, 232, 240)
#define COLOR_WARN RGB(180, 83, 9)

typedef enum {
    PAGE_OVERVIEW = 0,
    PAGE_STUDENTS,
    PAGE_COURSES,
    PAGE_OFFERINGS,
    PAGE_ENROLLMENT,
    PAGE_QUERY,
    PAGE_COUNT
} Page;

typedef enum {
    FORM_STUDENT = 0,
    FORM_COURSE,
    FORM_OFFERING
} FormKind;

typedef enum {
    FIELD_TEXT = 0,
    FIELD_INT,
    FIELD_WEEKDAY
} FieldKind;

typedef struct {
    const wchar_t *label;
    FieldKind kind;
    int readonly;
    wchar_t initial[256];
    int initial_weekday;
    HWND control;
} FormField;

typedef struct {
    FormKind kind;
    int is_new;
    void *original;
    FormField fields[MAX_FORM_FIELDS];
    int field_count;
    HWND hwnd;
    int completed;
} FormContext;

typedef struct {
    char data[QUERY_BUFFER_SIZE];
    size_t length;
} Utf8Buffer;

static HINSTANCE g_instance;
static HWND g_hwnd;
static HWND g_nav[PAGE_COUNT];
static HWND g_tool[4];
static HWND g_list;
static HWND g_combo;
static HWND g_combo_label;
static HWND g_query;
static HWND g_save_button;
static HBRUSH g_brush_bg;

static HFONT g_font_title;
static HFONT g_font_page;
static HFONT g_font_hint;
static HFONT g_font_ui;
static HFONT g_font_list;
static HFONT g_font_nav;
static HFONT g_font_nav_bold;
static HFONT g_font_small;
static HFONT g_font_stat;
static HFONT g_font_mono;

static AppState g_app;
static ValidationReport g_report;
static int g_app_initialized;
static char g_data_dir[1024];
static wchar_t g_status_text[512];
static Page g_page = PAGE_OVERVIEW;
static char g_selected_student_id[STUDENT_ID_LEN];
static int g_save_failed;

static const wchar_t *const MAIN_CLASS_NAME = L"CourseSystemGuiMain";
static const wchar_t *const FORM_CLASS_NAME = L"CourseSystemGuiForm";

static const wchar_t *const NAV_LABELS[PAGE_COUNT] = {
    L"概览",
    L"学生管理",
    L"课程管理",
    L"教学班管理",
    L"选课 / 退课",
    L"查询 / 推荐"
};

static const wchar_t *const PAGE_TITLES[PAGE_COUNT] = {
    L"系统概览",
    L"学生管理",
    L"课程管理",
    L"教学班管理",
    L"选课与退课",
    L"查询与推荐"
};

static const wchar_t *const PAGE_HINTS[PAGE_COUNT] = {
    L"从左侧选择功能；每次修改成功后会自动保存到 data 目录。",
    L"选中一行后可编辑或删除；新增/编辑在弹窗中完成，修改后自动保存。",
    L"课程号不可修改；有开课、学生已修或其它课程先修引用时不能删除。",
    L"可修改容量、上课时间和教师；修改时间会检查并同步已选学生的课表。",
    L"先选择学生，再选中教学班：有空位可选课，满员时自动加入候补；退课会自动递补。",
    L"先选择学生，再点击按钮查看课表、学分统计、推荐课程或选课记录。"
};

static const wchar_t *const TOOL_LABELS[PAGE_COUNT][4] = {
    {NULL, NULL, NULL, NULL},
    {L"新增学生", L"编辑学生", L"删除学生", L"刷新"},
    {L"新增课程", L"编辑课程", L"删除课程", L"刷新"},
    {L"新增教学班", L"编辑教学班", L"删除教学班", L"刷新"},
    {L"选课 / 候补", L"退课", L"查看候补队列", L"刷新"},
    {L"打印课表", L"学分统计", L"推荐课程", L"选课记录"}
};

static int gui_has_combo(Page page)
{
    return page == PAGE_ENROLLMENT || page == PAGE_QUERY;
}

static int gui_utf8_to_wide(const char *source, wchar_t *target, int target_count)
{
    int result;

    if (target == NULL || target_count <= 0) {
        return 0;
    }
    if (source == NULL) {
        source = "";
    }
    result = MultiByteToWideChar(CP_UTF8, 0, source, -1, target, target_count);
    if (result == 0) {
        target[0] = L'\0';
        return 0;
    }
    return result - 1;
}

static void gui_show_message(HWND owner, const wchar_t *text, const wchar_t *title, UINT flags)
{
    MessageBoxW(owner, text, title, flags);
}

static void gui_show_error_utf8(const char *text)
{
    wchar_t wide[2048];

    gui_utf8_to_wide(text, wide, (int)(sizeof(wide) / sizeof(wide[0])));
    gui_show_message(g_hwnd, wide, L"操作未完成", MB_OK | MB_ICONWARNING);
}

static void gui_set_status(const wchar_t *format, ...)
{
    va_list args;

    va_start(args, format);
    _vsnwprintf(g_status_text, (sizeof(g_status_text) / sizeof(g_status_text[0])) - 1,
                format, args);
    va_end(args);
    g_status_text[(sizeof(g_status_text) / sizeof(g_status_text[0])) - 1] = L'\0';
    if (g_hwnd != NULL) {
        InvalidateRect(g_hwnd, NULL, FALSE);
    }
}

static HFONT gui_make_font(int points, int weight, const wchar_t *face)
{
    HDC screen = GetDC(NULL);
    int height;
    HFONT font;

    if (screen == NULL) {
        return NULL;
    }
    height = -MulDiv(points, GetDeviceCaps(screen, LOGPIXELSY), 72);
    ReleaseDC(NULL, screen);
    font = CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, face);
    return font;
}

static void gui_create_fonts(void)
{
    g_font_title = gui_make_font(18, FW_BOLD, L"Microsoft YaHei UI");
    g_font_page = gui_make_font(16, FW_BOLD, L"Microsoft YaHei UI");
    g_font_hint = gui_make_font(9, FW_NORMAL, L"Microsoft YaHei UI");
    g_font_ui = gui_make_font(10, FW_NORMAL, L"Microsoft YaHei UI");
    g_font_list = gui_make_font(9, FW_NORMAL, L"Microsoft YaHei UI");
    g_font_nav = gui_make_font(11, FW_NORMAL, L"Microsoft YaHei UI");
    g_font_nav_bold = gui_make_font(11, FW_SEMIBOLD, L"Microsoft YaHei UI");
    g_font_small = gui_make_font(9, FW_NORMAL, L"Microsoft YaHei UI");
    g_font_stat = gui_make_font(24, FW_BOLD, L"Microsoft YaHei UI");
    g_font_mono = gui_make_font(10, FW_NORMAL, L"Consolas");
}

static void gui_destroy_fonts(void)
{
    HFONT fonts[] = {
        g_font_title, g_font_page, g_font_hint, g_font_ui, g_font_list,
        g_font_nav, g_font_nav_bold, g_font_small, g_font_stat, g_font_mono
    };
    size_t i;

    for (i = 0; i < sizeof(fonts) / sizeof(fonts[0]); ++i) {
        if (fonts[i] != NULL) {
            DeleteObject(fonts[i]);
        }
    }
}

static void gui_set_control_font(HWND control, HFONT font)
{
    if (control != NULL && font != NULL) {
        SendMessageW(control, WM_SETFONT, (WPARAM)font, TRUE);
    }
}

static int gui_compare_student_ptr(const void *left, const void *right)
{
    const Student *a = *(Student *const *)left;
    const Student *b = *(Student *const *)right;
    return strcmp(a->id, b->id);
}

static int gui_compare_course_ptr(const void *left, const void *right)
{
    const Course *a = *(Course *const *)left;
    const Course *b = *(Course *const *)right;
    return strcmp(a->code, b->code);
}

static int gui_compare_offering_ptr(const void *left, const void *right)
{
    const Offering *a = *(Offering *const *)left;
    const Offering *b = *(Offering *const *)right;
    return strcmp(a->id, b->id);
}

static int gui_collect_students(Student ***out_students)
{
    Student **students;
    int count = 0;
    int bucket;

    *out_students = NULL;
    if (g_app.students.size == 0) {
        return 0;
    }
    students = (Student **)malloc(sizeof(*students) * (size_t)g_app.students.size);
    if (students == NULL) {
        return 0;
    }
    for (bucket = 0; bucket < g_app.students.capacity; ++bucket) {
        Student *current = g_app.students.buckets[bucket];
        while (current != NULL) {
            students[count++] = current;
            current = current->hash_next;
        }
    }
    qsort(students, (size_t)count, sizeof(*students), gui_compare_student_ptr);
    *out_students = students;
    return count;
}

static int gui_collect_courses(Course ***out_courses)
{
    Course **courses;
    int count = 0;
    int bucket;

    *out_courses = NULL;
    if (g_app.courses.size == 0) {
        return 0;
    }
    courses = (Course **)malloc(sizeof(*courses) * (size_t)g_app.courses.size);
    if (courses == NULL) {
        return 0;
    }
    for (bucket = 0; bucket < g_app.courses.capacity; ++bucket) {
        Course *current = g_app.courses.buckets[bucket];
        while (current != NULL) {
            courses[count++] = current;
            current = current->hash_next;
        }
    }
    qsort(courses, (size_t)count, sizeof(*courses), gui_compare_course_ptr);
    *out_courses = courses;
    return count;
}

static int gui_collect_offerings(Offering ***out_offerings, int current_only)
{
    Offering **offerings;
    Offering *current;
    int count = 0;

    *out_offerings = NULL;
    for (current = g_app.offerings; current != NULL; current = current->next) {
        if (!current_only || strcmp(current->term, g_app.current_term) == 0) {
            ++count;
        }
    }
    if (count == 0) {
        return 0;
    }
    offerings = (Offering **)malloc(sizeof(*offerings) * (size_t)count);
    if (offerings == NULL) {
        return 0;
    }
    count = 0;
    for (current = g_app.offerings; current != NULL; current = current->next) {
        if (!current_only || strcmp(current->term, g_app.current_term) == 0) {
            offerings[count++] = current;
        }
    }
    qsort(offerings, (size_t)count, sizeof(*offerings), gui_compare_offering_ptr);
    *out_offerings = offerings;
    return count;
}

static int gui_count_waiting(void)
{
    Offering *offering;
    int total = 0;

    for (offering = g_app.offerings; offering != NULL; offering = offering->next) {
        if (offering->wait_queue != NULL) {
            total += offering->wait_queue->count;
        }
    }
    return total;
}

static int gui_current_offering_count(void)
{
    Offering *offering;
    int count = 0;

    for (offering = g_app.offerings; offering != NULL; offering = offering->next) {
        if (strcmp(offering->term, g_app.current_term) == 0) {
            ++count;
        }
    }
    return count;
}

static void gui_list_set_columns(const wchar_t *const *labels, const int *widths, int count)
{
    int i;

    ListView_DeleteAllItems(g_list);
    while (ListView_DeleteColumn(g_list, 0)) {
    }
    for (i = 0; i < count; ++i) {
        LVCOLUMNW column;
        ZeroMemory(&column, sizeof(column));
        column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        column.fmt = LVCFMT_LEFT;
        column.cx = widths[i];
        column.pszText = (LPWSTR)labels[i];
        ListView_InsertColumn(g_list, i, &column);
    }
}

static void gui_list_add_row_utf8(char *const *cells, int cell_count, LPARAM data)
{
    wchar_t wide[512];
    LVITEMW item;
    int row;
    int column;

    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = ListView_GetItemCount(g_list);
    item.lParam = data;
    gui_utf8_to_wide(cells[0], wide, (int)(sizeof(wide) / sizeof(wide[0])));
    item.pszText = wide;
    row = ListView_InsertItem(g_list, &item);
    for (column = 1; column < cell_count; ++column) {
        gui_utf8_to_wide(cells[column], wide, (int)(sizeof(wide) / sizeof(wide[0])));
        ListView_SetItemText(g_list, row, column, wide);
    }
}

static void gui_populate_students(void)
{
    static const wchar_t *const headers[] = {
        L"学号", L"姓名", L"性别", L"专业", L"班级", L"年级", L"已修学分", L"本学期/上限"
    };
    static const int widths[] = {125, 90, 50, 230, 110, 68, 88, 112};
    Student **students = NULL;
    int count;
    int i;

    gui_list_set_columns(headers, widths, 8);
    count = gui_collect_students(&students);
    for (i = 0; i < count; ++i) {
        Student *student = students[i];
        char grade[16];
        char earned[16];
        char current[32];
        char *cells[8];

        snprintf(grade, sizeof(grade), "%d", student->grade);
        snprintf(earned, sizeof(earned), "%d", student->earned_credits);
        snprintf(current, sizeof(current), "%d / %d",
                 student->current_credits, student->max_credits);
        cells[0] = student->id;
        cells[1] = student->name;
        cells[2] = student->gender;
        cells[3] = student->major;
        cells[4] = student->class_name;
        cells[5] = grade;
        cells[6] = earned;
        cells[7] = current;
        gui_list_add_row_utf8(cells, 8, (LPARAM)student);
    }
    free(students);
}

static void gui_populate_courses(void)
{
    static const wchar_t *const headers[] = {
        L"课程号", L"课程名称", L"课程类型", L"学分", L"开课学期", L"先修课程"
    };
    static const int widths[] = {82, 230, 150, 55, 150, 250};
    Course **courses = NULL;
    int count;
    int i;

    gui_list_set_columns(headers, widths, 6);
    count = gui_collect_courses(&courses);
    for (i = 0; i < count; ++i) {
        Course *course = courses[i];
        char credits[16];
        char prerequisites[512];
        char *cells[6];

        snprintf(credits, sizeof(credits), "%d", course->credits);
        if (course->prerequisites.count == 0) {
            snprintf(prerequisites, sizeof(prerequisites), "%s", "无");
        } else if (codeset_to_string(&course->prerequisites, prerequisites,
                                      sizeof(prerequisites)) != 0) {
            snprintf(prerequisites, sizeof(prerequisites), "%s", "（列表过长）");
        }
        cells[0] = course->code;
        cells[1] = course->name;
        cells[2] = course->type;
        cells[3] = credits;
        cells[4] = course->term;
        cells[5] = prerequisites;
        gui_list_add_row_utf8(cells, 6, (LPARAM)course);
    }
    free(courses);
}

static void gui_populate_offerings(void)
{
    static const wchar_t *const headers[] = {
        L"编号", L"课程", L"教师", L"时间", L"已选/容量", L"候补", L"学期", L"状态"
    };
    static const int widths[] = {80, 220, 95, 150, 108, 60, 135, 70};
    Offering **offerings = NULL;
    int count;
    int i;

    gui_list_set_columns(headers, widths, 8);
    count = gui_collect_offerings(&offerings, 0);
    for (i = 0; i < count; ++i) {
        Offering *offering = offerings[i];
        char course_info[256];
        char schedule[96];
        char seats[32];
        char waiting[16];
        char *cells[8];

        snprintf(course_info, sizeof(course_info), "%s %s",
                 offering->course->code, offering->course->name);
        query_format_schedule(offering, schedule, sizeof(schedule));
        snprintf(seats, sizeof(seats), "%d / %d",
                 offering->enrolled_count, offering->capacity);
        snprintf(waiting, sizeof(waiting), "%d",
                 offering->wait_queue != NULL ? offering->wait_queue->count : 0);
        cells[0] = offering->id;
        cells[1] = course_info;
        cells[2] = offering->teacher;
        cells[3] = schedule;
        cells[4] = seats;
        cells[5] = waiting;
        cells[6] = offering->term;
        cells[7] = offering->enrolled_count >= offering->capacity ?
                   (char *)"已满" : (char *)"可选";
        gui_list_add_row_utf8(cells, 8, (LPARAM)offering);
    }
    free(offerings);
}

static void gui_populate_enrollment(void)
{
    static const wchar_t *const headers[] = {
        L"编号", L"课程", L"教师", L"时间", L"已选/容量", L"候补", L"状态"
    };
    static const int widths[] = {86, 250, 95, 150, 108, 60, 96};
    Student *student;
    Offering **offerings = NULL;
    int count;
    int i;

    gui_list_set_columns(headers, widths, 7);
    {
        int selected = (int)SendMessageW(g_combo, CB_GETCURSEL, 0, 0);
        if (selected < 0) {
            return;
        }
        student = (Student *)SendMessageW(g_combo, CB_GETITEMDATA,
                                          (WPARAM)selected, 0);
    }
    if (student == NULL) {
        return;
    }
    count = gui_collect_offerings(&offerings, 1);
    for (i = 0; i < count; ++i) {
        Offering *offering = offerings[i];
        char course_info[256];
        char schedule[96];
        char seats[32];
        char waiting[16];
        const char *status;
        char *cells[7];

        snprintf(course_info, sizeof(course_info), "%s %s",
                 offering->course->code, offering->course->name);
        query_format_schedule(offering, schedule, sizeof(schedule));
        snprintf(seats, sizeof(seats), "%d / %d",
                 offering->enrolled_count, offering->capacity);
        snprintf(waiting, sizeof(waiting), "%d",
                 offering->wait_queue != NULL ? offering->wait_queue->count : 0);

        if (selection_find_by_offering_status(student, offering, SEL_SELECTED) != NULL) {
            status = "已选上";
        } else if (selection_find_by_offering_status(student, offering,
                                                      SEL_WAITLISTED) != NULL) {
            status = "候补中";
        } else if (offering->enrolled_count >= offering->capacity) {
            status = "已满";
        } else {
            status = "可选";
        }

        cells[0] = offering->id;
        cells[1] = course_info;
        cells[2] = offering->teacher;
        cells[3] = schedule;
        cells[4] = seats;
        cells[5] = waiting;
        cells[6] = (char *)status;
        gui_list_add_row_utf8(cells, 7, (LPARAM)offering);
    }
    free(offerings);
}

static Student *gui_selected_list_student(void)
{
    int selected = ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
    LVITEMW item;

    if (selected < 0) {
        return NULL;
    }
    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_PARAM;
    item.iItem = selected;
    if (SendMessageW(g_list, LVM_GETITEMW, 0, (LPARAM)&item) == 0) {
        return NULL;
    }
    return (Student *)item.lParam;
}

static Course *gui_selected_list_course(void)
{
    int selected = ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
    LVITEMW item;

    if (selected < 0) {
        return NULL;
    }
    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_PARAM;
    item.iItem = selected;
    if (SendMessageW(g_list, LVM_GETITEMW, 0, (LPARAM)&item) == 0) {
        return NULL;
    }
    return (Course *)item.lParam;
}

static Offering *gui_selected_list_offering(void)
{
    int selected = ListView_GetNextItem(g_list, -1, LVNI_SELECTED);
    LVITEMW item;

    if (selected < 0) {
        return NULL;
    }
    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_PARAM;
    item.iItem = selected;
    if (SendMessageW(g_list, LVM_GETITEMW, 0, (LPARAM)&item) == 0) {
        return NULL;
    }
    return (Offering *)item.lParam;
}

static Student *gui_combo_student(void)
{
    int selected = (int)SendMessageW(g_combo, CB_GETCURSEL, 0, 0);
    if (selected < 0) {
        return NULL;
    }
    return (Student *)SendMessageW(g_combo, CB_GETITEMDATA, (WPARAM)selected, 0);
}

static void gui_rebuild_student_combo(void)
{
    Student **students = NULL;
    int count;
    int selected = -1;
    int i;

    SendMessageW(g_combo, CB_RESETCONTENT, 0, 0);
    count = gui_collect_students(&students);
    for (i = 0; i < count; ++i) {
        char label[128];
        wchar_t wide[256];
        int index;

        snprintf(label, sizeof(label), "%s  %s", students[i]->id, students[i]->name);
        gui_utf8_to_wide(label, wide, (int)(sizeof(wide) / sizeof(wide[0])));
        index = (int)SendMessageW(g_combo, CB_ADDSTRING, 0, (LPARAM)wide);
        if (index >= 0) {
            SendMessageW(g_combo, CB_SETITEMDATA, (WPARAM)index, (LPARAM)students[i]);
        }
        if (strcmp(g_selected_student_id, students[i]->id) == 0) {
            selected = i;
        }
    }
    if (count > 0) {
        if (selected < 0) {
            selected = 0;
        }
        SendMessageW(g_combo, CB_SETCURSEL, (WPARAM)selected, 0);
        snprintf(g_selected_student_id, sizeof(g_selected_student_id), "%s",
                 students[selected]->id);
    } else {
        g_selected_student_id[0] = '\0';
    }
    free(students);
}

static void gui_buffer_init(Utf8Buffer *buffer)
{
    buffer->data[0] = '\0';
    buffer->length = 0;
}

static void gui_buffer_append(Utf8Buffer *buffer, const char *format, ...)
{
    va_list args;
    int written;
    size_t remaining;

    if (buffer->length >= sizeof(buffer->data) - 1) {
        return;
    }
    remaining = sizeof(buffer->data) - buffer->length;
    va_start(args, format);
    written = vsnprintf(buffer->data + buffer->length, remaining, format, args);
    va_end(args);
    if (written < 0) {
        return;
    }
    if ((size_t)written >= remaining) {
        buffer->length = sizeof(buffer->data) - 1;
    } else {
        buffer->length += (size_t)written;
    }
}

static void gui_build_timetable_text(Utf8Buffer *buffer, const Student *student)
{
    int day;
    int period;

    gui_buffer_append(buffer, "课表 · %s %s · 当前学期 %s\n",
                      student->id, student->name, g_app.current_term);
    gui_buffer_append(buffer, "==============================================\n");
    for (day = 0; day < WEEK_DAYS; ++day) {
        int printed = 0;
        gui_buffer_append(buffer, "%s：", query_weekday_name((Weekday)day));
        period = 0;
        while (period < CLASS_PERIODS) {
            const Offering *offering = student->timetable[day][period];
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
                gui_buffer_append(buffer, "；");
            }
            if (start == end) {
                gui_buffer_append(buffer, "第%d节 %s %s %s（%s）",
                                  start + 1, offering->id, offering->course->code,
                                  offering->course->name, offering->teacher);
            } else {
                gui_buffer_append(buffer, "第%d-%d节 %s %s %s（%s）",
                                  start + 1, end + 1, offering->id,
                                  offering->course->code, offering->course->name,
                                  offering->teacher);
            }
            printed = 1;
            ++period;
        }
        if (!printed) {
            gui_buffer_append(buffer, "无课");
        }
        gui_buffer_append(buffer, "\n");
    }
}

static void gui_build_credit_text(Utf8Buffer *buffer, const Student *student)
{
    const Selection *selection;
    int completed = 0;
    int selected = 0;
    int waiting = 0;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->status == SEL_COMPLETED) {
            ++completed;
        } else if (selection->status == SEL_SELECTED) {
            ++selected;
        } else if (selection->status == SEL_WAITLISTED) {
            ++waiting;
        }
    }
    gui_buffer_append(buffer, "学分统计 · %s %s\n", student->id, student->name);
    gui_buffer_append(buffer, "==============================================\n");
    gui_buffer_append(buffer, "当前学期：%s\n", g_app.current_term);
    gui_buffer_append(buffer, "本学期已选学分：%d / %d\n",
                      student->current_credits, student->max_credits);
    gui_buffer_append(buffer, "已获得学分：%d\n", student->earned_credits);
    gui_buffer_append(buffer, "已修课程数：%d 门\n", student->completed_courses.count);
    gui_buffer_append(buffer, "选课记录：已完成 %d 条，已选上 %d 条，候补中 %d 条\n",
                      completed, selected, waiting);
    gui_buffer_append(buffer, "已修课程：");
    if (student->completed_courses.count == 0) {
        gui_buffer_append(buffer, "无");
    } else {
        int i;
        for (i = 0; i < student->completed_courses.count; ++i) {
            gui_buffer_append(buffer, "%s%s", i == 0 ? "" : "、",
                              student->completed_courses.codes[i]);
        }
    }
    gui_buffer_append(buffer, "\n");
}

static void gui_build_recommendation_text(Utf8Buffer *buffer, const Student *student)
{
    const Offering *offering;
    int count = 0;

    gui_buffer_append(buffer, "推荐可选课程 · %s %s\n", student->id, student->name);
    gui_buffer_append(buffer, "仅显示当前学期、有空位、符合先修/时间/学分条件的教学班。\n");
    gui_buffer_append(buffer, "==============================================\n");
    for (offering = g_app.offerings; offering != NULL; offering = offering->next) {
        char schedule[96];

        if (!query_offering_is_recommendable(&g_app, student, offering)) {
            continue;
        }
        query_format_schedule(offering, schedule, sizeof(schedule));
        gui_buffer_append(buffer, "%s  %s %s  %d 学分  %s  %s  余量 %d\n",
                          offering->id, offering->course->code,
                          offering->course->name, offering->course->credits,
                          offering->teacher, schedule,
                          offering->capacity - offering->enrolled_count);
        ++count;
    }
    if (count == 0) {
        gui_buffer_append(buffer, "当前没有满足直接选课条件的教学班。\n");
    } else {
        gui_buffer_append(buffer, "\n共推荐 %d 个教学班。满员教学班不在此列表中，可手动选课进入候补。\n",
                          count);
    }
}

static void gui_build_selection_text(Utf8Buffer *buffer, const Student *student)
{
    const Selection *selection;

    gui_buffer_append(buffer, "选课记录 · %s %s\n", student->id, student->name);
    gui_buffer_append(buffer, "==============================================\n");
    if (student->selections == NULL) {
        gui_buffer_append(buffer, "暂无选课记录。\n");
        return;
    }
    for (selection = student->selections; selection != NULL; selection = selection->next) {
        if (selection->offering == NULL || selection->offering->course == NULL) {
            continue;
        }
        gui_buffer_append(buffer,
                          "[%s] %s | %s | %s %s | %s | 成绩 %d | 获得学分 %d | 选课时间 %s\n",
                          query_status_name(selection->status), selection->record_id,
                          selection->offering->id, selection->offering->course->code,
                          selection->offering->course->name, selection->offering->term,
                          selection->grade, selection->earned_credits, selection->select_time);
    }
}

static void gui_set_query_wide(const wchar_t *source)
{
    static wchar_t with_crlf[QUERY_BUFFER_SIZE * 2];
    const wchar_t *source_pointer;
    size_t used = 0;

    for (source_pointer = source; *source_pointer != L'\0'; ++source_pointer) {
        if (*source_pointer == L'\n' &&
            (source_pointer == source || source_pointer[-1] != L'\r')) {
            if (used + 2 >= sizeof(with_crlf) / sizeof(with_crlf[0])) {
                break;
            }
            with_crlf[used++] = L'\r';
        }
        if (used + 1 >= sizeof(with_crlf) / sizeof(with_crlf[0])) {
            break;
        }
        with_crlf[used++] = *source_pointer;
    }
    with_crlf[used] = L'\0';
    SetWindowTextW(g_query, with_crlf);
    SendMessageW(g_query, EM_SETSEL, 0, 0);
}

static void gui_set_query_utf8(const char *text)
{
    static wchar_t wide[QUERY_BUFFER_SIZE];

    gui_utf8_to_wide(text, wide, QUERY_BUFFER_SIZE);
    gui_set_query_wide(wide);
}

static void gui_show_query_result(int kind)
{
    Student *student = gui_combo_student();
    Utf8Buffer buffer;

    if (student == NULL) {
        gui_show_message(g_hwnd, L"请先选择学生。", L"查询", MB_OK | MB_ICONINFORMATION);
        return;
    }
    gui_buffer_init(&buffer);
    switch (kind) {
    case 0:
        gui_build_timetable_text(&buffer, student);
        break;
    case 1:
        gui_build_credit_text(&buffer, student);
        break;
    case 2:
        gui_build_recommendation_text(&buffer, student);
        break;
    default:
        gui_build_selection_text(&buffer, student);
        break;
    }
    gui_set_query_utf8(buffer.data);
}

static void gui_fill_rect(HDC dc, const RECT *rect, COLORREF color)
{
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, rect, brush);
    DeleteObject(brush);
}

static void gui_round_panel(HDC dc, const RECT *rect, int radius,
                            COLORREF fill, COLORREF border)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ old_brush = SelectObject(dc, brush);
    HGDIOBJ old_pen = SelectObject(dc, pen);

    RoundRect(dc, rect->left, rect->top, rect->right, rect->bottom, radius, radius);
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(brush);
    DeleteObject(pen);
}

static void gui_draw_text(HDC dc, HFONT font, COLORREF color,
                          const wchar_t *text, int left, int top, int width, int height,
                          UINT format)
{
    RECT rect;
    HGDIOBJ old_font;

    rect.left = left;
    rect.top = top;
    rect.right = left + width;
    rect.bottom = top + height;
    old_font = SelectObject(dc, font);
    SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &rect, format);
    SelectObject(dc, old_font);
}

static void gui_paint_overview(HDC dc, int width)
{
    const COLORREF card_colors[4] = {
        RGB(239, 246, 255), RGB(240, 253, 244), RGB(250, 245, 255), RGB(255, 247, 237)
    };
    const COLORREF card_borders[4] = {
        RGB(191, 219, 254), RGB(187, 247, 208), RGB(233, 213, 255), RGB(254, 215, 170)
    };
    const wchar_t *const card_labels[4] = {
        L"在册学生", L"课程目录", L"教学班", L"候补学生"
    };
    const wchar_t *const card_units[4] = {L"人", L"门", L"个", L"人"};
    int counts[4];
    int content_width = width - CONTENT_X - CONTENT_RIGHT;
    int gap = 16;
    int card_width = (content_width - gap * 3) / 4;
    int card_top = 164;
    int card_height = 116;
    int i;
    wchar_t line[1024];
    wchar_t data_dir_wide[1024];
    int other_warnings;

    counts[0] = g_app.students.size;
    counts[1] = g_app.courses.size;
    counts[2] = offering_list_count(g_app.offerings);
    counts[3] = gui_count_waiting();

    for (i = 0; i < 4; ++i) {
        RECT card;
        wchar_t number[32];

        card.left = CONTENT_X + i * (card_width + gap);
        card.top = card_top;
        card.right = card.left + card_width;
        card.bottom = card_top + card_height;
        gui_round_panel(dc, &card, 16, card_colors[i], card_borders[i]);
        swprintf(number, 32, L"%d", counts[i]);
        gui_draw_text(dc, g_font_stat, COLOR_TEXT, number, card.left + 20,
                      card.top + 16, card_width - 40, 48,
                      DT_LEFT | DT_TOP | DT_SINGLELINE);
        gui_draw_text(dc, g_font_ui, COLOR_MUTED, card_labels[i], card.left + 20,
                      card.top + 74, card_width - 40, 24,
                      DT_LEFT | DT_TOP | DT_SINGLELINE);
        gui_draw_text(dc, g_font_small, COLOR_MUTED, card_units[i],
                      card.right - 42, card.top + 28, 24, 24,
                      DT_RIGHT | DT_TOP | DT_SINGLELINE);
    }

    gui_utf8_to_wide(g_data_dir, data_dir_wide,
                     (int)(sizeof(data_dir_wide) / sizeof(data_dir_wide[0])));
    swprintf(line, (sizeof(line) / sizeof(line[0])),
             L"当前学期：%hs    当前学期教学班：%d 个    全部教学班：%d 个",
             g_app.current_term, gui_current_offering_count(),
             offering_list_count(g_app.offerings));
    gui_draw_text(dc, g_font_ui, COLOR_TEXT, line, CONTENT_X, card_top + card_height + 26,
                  content_width, 26, DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
    swprintf(line, (sizeof(line) / sizeof(line[0])), L"数据目录：%ls", data_dir_wide);
    gui_draw_text(dc, g_font_ui, COLOR_MUTED, line, CONTENT_X,
                  card_top + card_height + 58, content_width, 26,
                  DT_LEFT | DT_TOP | DT_SINGLELINE | DT_PATH_ELLIPSIS);

    other_warnings = g_report.total_warnings - g_report.rule1_conflicts;
    if (g_report.rule1_conflicts > 0 || other_warnings > 0) {
        swprintf(line, (sizeof(line) / sizeof(line[0])),
                 L"数据校验：规则1冲突 %d 条，其他警告 %d 条。存在冲突时系统只报告，不自动修改原始记录。",
                 g_report.rule1_conflicts, other_warnings);
        gui_draw_text(dc, g_font_ui, COLOR_WARN, line, CONTENT_X,
                      card_top + card_height + 90, content_width, 26,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
    } else {
        gui_draw_text(dc, g_font_ui, RGB(22, 101, 52),
                      L"数据校验：未发现冲突或警告。", CONTENT_X,
                      card_top + card_height + 90, content_width, 26,
                      DT_LEFT | DT_TOP | DT_SINGLELINE);
    }

    {
        RECT panel;
        panel.left = CONTENT_X;
        panel.top = card_top + card_height + 142;
        panel.right = width - CONTENT_RIGHT;
        panel.bottom = panel.top + 222;
        gui_round_panel(dc, &panel, 16, RGB(255, 255, 255), COLOR_BORDER);
        gui_draw_text(dc, g_font_page, COLOR_TEXT, L"使用提示",
                      panel.left + 22, panel.top + 16, 200, 30,
                      DT_LEFT | DT_TOP | DT_SINGLELINE);
        gui_draw_text(dc, g_font_ui, COLOR_TEXT,
                      L"·  左侧选择功能模块；表格中选中一行后，可点击上方按钮编辑、删除或操作。",
                      panel.left + 22, panel.top + 58, content_width - 44, 28,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
        gui_draw_text(dc, g_font_ui, COLOR_TEXT,
                      L"·  “选课 / 退课”先选择学生，再在教学班列表中选择目标。满员时按钮会自动加入候补。",
                      panel.left + 22, panel.top + 92, content_width - 44, 28,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
        gui_draw_text(dc, g_font_ui, COLOR_TEXT,
                      L"·  “查询 / 推荐”可查看课表、学分统计、推荐课程和选课记录。",
                      panel.left + 22, panel.top + 126, content_width - 44, 28,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
        gui_draw_text(dc, g_font_ui, COLOR_MUTED,
                      L"·  每次修改成功后自动写回 data/ 下的 CSV；右上角“保存数据”可手动再次保存。",
                      panel.left + 22, panel.top + 160, content_width - 44, 28,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}

static LRESULT gui_on_paint(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC window_dc;
    HDC dc;
    RECT client;
    HBITMAP bitmap;
    HGDIOBJ old_bitmap;
    int width;
    int height;
    int footer_top;
    wchar_t line[512];
    wchar_t term_wide[TERM_LEN * 3];
    wchar_t data_dir_wide[1024];
    RECT footer;
    RECT topbar;
    RECT sidebar;
    HGDIOBJ old_font;

    window_dc = BeginPaint(hwnd, &ps);
    GetClientRect(hwnd, &client);
    width = client.right;
    height = client.bottom;
    dc = CreateCompatibleDC(window_dc);
    bitmap = CreateCompatibleBitmap(window_dc, width, height);
    old_bitmap = SelectObject(dc, bitmap);
    SetBkMode(dc, TRANSPARENT);

    {
        RECT all = {0, 0, width, height};
        gui_fill_rect(dc, &all, COLOR_APP_BG);
    }
    topbar.left = 0;
    topbar.top = 0;
    topbar.right = width;
    topbar.bottom = TOPBAR_H;
    gui_fill_rect(dc, &topbar, COLOR_TOPBAR);
    gui_draw_text(dc, g_font_title, RGB(255, 255, 255), L"高校选课管理系统",
                  24, 12, width - 180, 34, DT_LEFT | DT_TOP | DT_SINGLELINE);
    gui_utf8_to_wide(g_app.current_term, term_wide,
                     (int)(sizeof(term_wide) / sizeof(term_wide[0])));
    swprintf(line, (sizeof(line) / sizeof(line[0])),
             L"当前学期 %ls  ·  C11 数据结构课程设计  ·  本地 CSV 数据", term_wide);
    gui_draw_text(dc, g_font_hint, COLOR_TOPBAR_MUTED, line,
                  26, 45, width - 180, 22, DT_LEFT | DT_TOP | DT_SINGLELINE);

    footer_top = height - FOOTER_H;
    sidebar.left = 0;
    sidebar.top = TOPBAR_H;
    sidebar.right = SIDEBAR_W;
    sidebar.bottom = footer_top;
    gui_fill_rect(dc, &sidebar, COLOR_SIDEBAR);
    {
        RECT separator = {SIDEBAR_W - 1, TOPBAR_H, SIDEBAR_W, footer_top};
        gui_fill_rect(dc, &separator, COLOR_BORDER);
    }

    gui_draw_text(dc, g_font_page, COLOR_TEXT, PAGE_TITLES[g_page],
                  CONTENT_X, TITLE_Y, width - CONTENT_X - CONTENT_RIGHT, 30,
                  DT_LEFT | DT_TOP | DT_SINGLELINE);
    gui_draw_text(dc, g_font_hint, COLOR_MUTED, PAGE_HINTS[g_page],
                  CONTENT_X, HINT_Y, width - CONTENT_X - CONTENT_RIGHT, 22,
                  DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS);

    if (g_page == PAGE_OVERVIEW) {
        gui_paint_overview(dc, width);
    }

    footer.left = 0;
    footer.top = footer_top;
    footer.right = width;
    footer.bottom = height;
    gui_fill_rect(dc, &footer, RGB(226, 232, 240));
    old_font = SelectObject(dc, g_font_small);
    SetTextColor(dc, RGB(51, 65, 85));
    TextOutW(dc, 16, footer_top + 10, g_status_text, (int)wcslen(g_status_text));
    SelectObject(dc, old_font);
    gui_utf8_to_wide(g_data_dir, data_dir_wide,
                     (int)(sizeof(data_dir_wide) / sizeof(data_dir_wide[0])));
    swprintf(line, (sizeof(line) / sizeof(line[0])), L"数据目录：%ls", data_dir_wide);
    gui_draw_text(dc, g_font_small, RGB(71, 85, 105), line,
                  SIDEBAR_W + 20, footer_top + 10, width - SIDEBAR_W - 40, 20,
                  DT_RIGHT | DT_SINGLELINE | DT_PATH_ELLIPSIS);

    BitBlt(window_dc, 0, 0, width, height, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old_bitmap);
    DeleteObject(bitmap);
    DeleteDC(dc);
    EndPaint(hwnd, &ps);
    return 0;
}

static void gui_layout_controls(void)
{
    RECT client;
    int width;
    int height;
    int i;
    int button_start;
    int list_height;

    GetClientRect(g_hwnd, &client);
    width = client.right;
    height = client.bottom;

    for (i = 0; i < PAGE_COUNT; ++i) {
        MoveWindow(g_nav[i], 12, TOPBAR_H + 18 + i * 50, SIDEBAR_W - 24, 44, TRUE);
    }
    MoveWindow(g_save_button, width - 126, 19, 102, 32, TRUE);

    button_start = gui_has_combo(g_page) ? CONTENT_X + 430 : CONTENT_X;
    for (i = 0; i < 4; ++i) {
        MoveWindow(g_tool[i], button_start + i * 120, TOOLBAR_Y, 112, 32, TRUE);
    }
    MoveWindow(g_combo_label, CONTENT_X, TOOLBAR_Y + 5, 126, 24, TRUE);
    MoveWindow(g_combo, CONTENT_X + 128, TOOLBAR_Y, 282, 280, TRUE);

    list_height = height - LIST_Y - FOOTER_H - 16;
    if (list_height < 140) {
        list_height = 140;
    }
    MoveWindow(g_list, CONTENT_X, LIST_Y, width - CONTENT_X - CONTENT_RIGHT,
               list_height, TRUE);
    MoveWindow(g_query, CONTENT_X, LIST_Y, width - CONTENT_X - CONTENT_RIGHT,
               list_height, TRUE);
}

static void gui_refresh_page(void)
{
    int i;
    int with_combo = gui_has_combo(g_page);

    for (i = 0; i < 4; ++i) {
        const wchar_t *label = TOOL_LABELS[g_page][i];
        if (label != NULL) {
            SetWindowTextW(g_tool[i], label);
            ShowWindow(g_tool[i], SW_SHOW);
        } else {
            ShowWindow(g_tool[i], SW_HIDE);
        }
    }
    ShowWindow(g_list, (g_page >= PAGE_STUDENTS && g_page <= PAGE_ENROLLMENT) ?
                         SW_SHOW : SW_HIDE);
    ShowWindow(g_query, g_page == PAGE_QUERY ? SW_SHOW : SW_HIDE);
    ShowWindow(g_combo, with_combo ? SW_SHOW : SW_HIDE);
    ShowWindow(g_combo_label, with_combo ? SW_SHOW : SW_HIDE);

    gui_layout_controls();

    if (g_page == PAGE_STUDENTS) {
        gui_populate_students();
    } else if (g_page == PAGE_COURSES) {
        gui_populate_courses();
    } else if (g_page == PAGE_OFFERINGS) {
        gui_populate_offerings();
    } else if (g_page == PAGE_ENROLLMENT) {
        gui_rebuild_student_combo();
        gui_populate_enrollment();
    } else if (g_page == PAGE_QUERY) {
        gui_rebuild_student_combo();
    }
    InvalidateRect(g_hwnd, NULL, TRUE);
}

static void gui_go_page(Page page)
{
    int i;

    g_page = page;
    if (page == PAGE_QUERY) {
        gui_set_query_wide(
            L"请在工具栏选择学生，然后点击按钮查看课表、学分统计、推荐课程或选课记录。\r\n");
    }
    for (i = 0; i < PAGE_COUNT; ++i) {
        InvalidateRect(g_nav[i], NULL, TRUE);
    }
    gui_refresh_page();
}

static void gui_commit_change(void)
{
    if (fileio_save_all(&g_app, g_data_dir) != 0) {
        g_save_failed = 1;
        gui_set_status(L"自动保存失败：请检查 data 目录是否可写，右上角可再次手动保存。");
        gui_show_message(g_hwnd,
                         L"修改已在内存中生效，但写入 CSV 失败。\n请检查 data 目录权限后点击右上角“保存数据”。",
                         L"保存失败", MB_OK | MB_ICONERROR);
    } else {
        g_save_failed = 0;
        gui_set_status(L"修改成功，已自动保存到 CSV。");
    }
    gui_refresh_page();
}

static void gui_save_manual(void)
{
    if (fileio_save_all(&g_app, g_data_dir) != 0) {
        g_save_failed = 1;
        gui_set_status(L"手动保存失败：请检查 data 目录是否可写。");
        gui_show_message(g_hwnd, L"保存失败，请检查 data 目录是否可写。",
                         L"保存数据", MB_OK | MB_ICONERROR);
    } else {
        g_save_failed = 0;
        gui_set_status(L"数据已手动保存到 CSV。");
        gui_show_message(g_hwnd, L"数据已保存到 data 目录。",
                         L"保存数据", MB_OK | MB_ICONINFORMATION);
    }
}

static void gui_show_catalog_error(CatalogResult result)
{
    switch (result) {
    case CATALOG_ERR_IN_USE:
        gui_show_error_utf8("操作被拒绝：仍存在关联的选课、候补、开课或引用记录，不能删除。");
        break;
    case CATALOG_ERR_CONFLICT:
        gui_show_error_utf8("操作被拒绝：容量不能小于已选人数，或新时间与现有选课时间冲突。");
        break;
    case CATALOG_ERR_DUPLICATE:
        gui_show_error_utf8("主键已经存在，不能重复新增。");
        break;
    case CATALOG_ERR_NOT_FOUND:
        gui_show_error_utf8("没有找到目标记录。");
        break;
    default:
        gui_show_error_utf8(catalog_result_message(result));
        break;
    }
}

static int gui_parse_prerequisites(const char *text, CodeSet *result)
{
    char copy[512];
    char *token;

    if (text == NULL || result == NULL || strlen(text) >= sizeof(copy)) {
        return 0;
    }
    strcpy(copy, text);
    memset(result, 0, sizeof(*result));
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
        if (*start == '\0' || codeset_add(result, start) != 0) {
            return 0;
        }
    }
    return 1;
}

static void gui_add_form_field(FormContext *context, const wchar_t *label,
                               FieldKind kind, int readonly, const char *initial)
{
    FormField *field;

    if (context->field_count >= MAX_FORM_FIELDS) {
        return;
    }
    field = &context->fields[context->field_count++];
    ZeroMemory(field, sizeof(*field));
    field->label = label;
    field->kind = kind;
    field->readonly = readonly;
    gui_utf8_to_wide(initial != NULL ? initial : "",
                     field->initial, (int)(sizeof(field->initial) / sizeof(field->initial[0])));
}

static void gui_add_form_int(FormContext *context, const wchar_t *label,
                             int value, int readonly)
{
    char buffer[32];

    snprintf(buffer, sizeof(buffer), "%d", value);
    gui_add_form_field(context, label, FIELD_INT, readonly, buffer);
}

static void gui_add_form_weekday(FormContext *context, const wchar_t *label, Weekday value)
{
    FormField *field;

    if (context->field_count >= MAX_FORM_FIELDS) {
        return;
    }
    field = &context->fields[context->field_count++];
    ZeroMemory(field, sizeof(*field));
    field->label = label;
    field->kind = FIELD_WEEKDAY;
    field->initial_weekday = (int)value;
}

static void gui_form_init_student(FormContext *context, Student *student)
{
    ZeroMemory(context, sizeof(*context));
    context->kind = FORM_STUDENT;
    context->is_new = student == NULL;
    context->original = student;
    if (student == NULL) {
        gui_add_form_field(context, L"学号", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"姓名", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"性别", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"专业", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"班级", FIELD_TEXT, 0, "");
        gui_add_form_int(context, L"年级（如 2026）", 2026, 0);
        gui_add_form_int(context, L"最大可选学分", 30, 0);
    } else {
        gui_add_form_field(context, L"学号", FIELD_TEXT, 1, student->id);
        gui_add_form_field(context, L"姓名", FIELD_TEXT, 0, student->name);
        gui_add_form_field(context, L"性别", FIELD_TEXT, 0, student->gender);
        gui_add_form_field(context, L"专业", FIELD_TEXT, 0, student->major);
        gui_add_form_field(context, L"班级", FIELD_TEXT, 0, student->class_name);
        gui_add_form_int(context, L"年级", student->grade, 0);
        gui_add_form_int(context, L"最大可选学分", student->max_credits, 0);
    }
}

static void gui_form_init_course(FormContext *context, Course *course)
{
    char prerequisites[512];

    ZeroMemory(context, sizeof(*context));
    context->kind = FORM_COURSE;
    context->is_new = course == NULL;
    context->original = course;
    prerequisites[0] = '\0';
    if (course == NULL) {
        gui_add_form_field(context, L"课程号", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"课程名称", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"课程类型", FIELD_TEXT, 0, "必修课");
        gui_add_form_int(context, L"学分（1-20）", 2, 0);
        gui_add_form_field(context, L"开课学期", FIELD_TEXT, 0, g_app.current_term);
        gui_add_form_field(context, L"先修课程（逗号分隔，可留空）", FIELD_TEXT, 0, "");
    } else {
        if (course->prerequisites.count > 0) {
            if (codeset_to_string(&course->prerequisites, prerequisites,
                                  sizeof(prerequisites)) != 0) {
                prerequisites[0] = '\0';
            }
        }
        gui_add_form_field(context, L"课程号", FIELD_TEXT, 1, course->code);
        gui_add_form_field(context, L"课程名称", FIELD_TEXT, 0, course->name);
        gui_add_form_field(context, L"课程类型", FIELD_TEXT, 0, course->type);
        gui_add_form_int(context, L"学分", course->credits, 0);
        gui_add_form_field(context, L"开课学期", FIELD_TEXT, 0, course->term);
        gui_add_form_field(context, L"先修课程（逗号分隔，留空清除）", FIELD_TEXT, 0, prerequisites);
    }
}

static void gui_form_init_offering(FormContext *context, Offering *offering)
{
    ZeroMemory(context, sizeof(*context));
    context->kind = FORM_OFFERING;
    context->is_new = offering == NULL;
    context->original = offering;
    if (offering == NULL) {
        gui_add_form_field(context, L"开课记录编号", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"课程号", FIELD_TEXT, 0, "");
        gui_add_form_int(context, L"容量（1-10000）", 30, 0);
        gui_add_form_weekday(context, L"上课星期", WEEKDAY_MON);
        gui_add_form_int(context, L"开始节次（1-12）", 1, 0);
        gui_add_form_int(context, L"结束节次（1-12）", 2, 0);
        gui_add_form_field(context, L"授课教师", FIELD_TEXT, 0, "");
        gui_add_form_field(context, L"开课学期", FIELD_TEXT, 0, g_app.current_term);
    } else {
        gui_add_form_field(context, L"开课记录编号", FIELD_TEXT, 1, offering->id);
        gui_add_form_field(context, L"课程号", FIELD_TEXT, 1, offering->course->code);
        gui_add_form_int(context, L"容量", offering->capacity, 0);
        gui_add_form_weekday(context, L"上课星期", offering->weekday);
        gui_add_form_int(context, L"开始节次", offering->start_period, 0);
        gui_add_form_int(context, L"结束节次", offering->end_period, 0);
        gui_add_form_field(context, L"授课教师", FIELD_TEXT, 0, offering->teacher);
        gui_add_form_field(context, L"开课学期", FIELD_TEXT, 1, offering->term);
    }
}

static void gui_form_error(FormContext *context, const wchar_t *format, ...)
{
    wchar_t message[1024];
    va_list args;

    va_start(args, format);
    _vsnwprintf(message, (sizeof(message) / sizeof(message[0])) - 1, format, args);
    va_end(args);
    message[(sizeof(message) / sizeof(message[0])) - 1] = L'\0';
    MessageBoxW(context->hwnd, message, L"输入有误", MB_OK | MB_ICONWARNING);
}

static int gui_get_control_utf8(HWND control, char *target, int target_size)
{
    wchar_t wide[1024];
    int length;

    if (control == NULL || target == NULL || target_size <= 0) {
        return 0;
    }
    length = GetWindowTextW(control, wide, (int)(sizeof(wide) / sizeof(wide[0])));
    if (length < 0 || length >= (int)(sizeof(wide) / sizeof(wide[0]))) {
        return 0;
    }
    wide[length] = L'\0';
    return WideCharToMultiByte(CP_UTF8, 0, wide, -1, target, target_size,
                               NULL, NULL) != 0;
}

static int gui_field_text(FormContext *context, int index, char *target, int target_size)
{
    return gui_get_control_utf8(context->fields[index].control, target, target_size);
}

static int gui_field_int(FormContext *context, int index, int minimum, int maximum, int *out)
{
    char text[64];
    char *end;
    long value;

    if (!gui_field_text(context, index, text, sizeof(text))) {
        return 0;
    }
    errno = 0;
    end = text;
    value = strtol(text, &end, 10);
    while (*end != '\0' && isspace((unsigned char)*end)) {
        ++end;
    }
    if (end == text || *end != '\0' || errno != 0 ||
        value < minimum || value > maximum) {
        return 0;
    }
    *out = (int)value;
    return 1;
}

static int gui_form_apply(FormContext *context)
{
    if (context->kind == FORM_STUDENT) {
        char id[STUDENT_ID_LEN];
        char name[NAME_LEN];
        char gender[GENDER_LEN];
        char major[MAJOR_LEN];
        char class_name[CLASS_NAME_LEN];
        int grade;
        int max_credits;
        Student input;
        Student *original = (Student *)context->original;
        CatalogResult result;

        if (!gui_field_text(context, 0, id, sizeof(id)) ||
            !gui_field_text(context, 1, name, sizeof(name)) ||
            !gui_field_text(context, 2, gender, sizeof(gender)) ||
            !gui_field_text(context, 3, major, sizeof(major)) ||
            !gui_field_text(context, 4, class_name, sizeof(class_name))) {
            gui_form_error(context, L"有字段为空或过长，请检查学号、姓名、性别、专业和班级。");
            return 0;
        }
        if (id[0] == '\0' || name[0] == '\0' || gender[0] == '\0' ||
            major[0] == '\0' || class_name[0] == '\0') {
            gui_form_error(context, L"请完整填写学号、姓名、性别、专业和班级。");
            return 0;
        }
        if (!gui_field_int(context, 5, 1900, 2100, &grade)) {
            gui_form_error(context, L"年级必须是 1900 到 2100 之间的整数。");
            return 0;
        }
        if (!gui_field_int(context, 6, 1, 200, &max_credits)) {
            gui_form_error(context, L"最大可选学分必须是 1 到 200 之间的整数。");
            return 0;
        }
        if (!context->is_new && max_credits < original->current_credits) {
            gui_form_error(context, L"最大可选学分不能小于本学期已选学分（%d）。",
                           original->current_credits);
            return 0;
        }

        ZeroMemory(&input, sizeof(input));
        snprintf(input.id, sizeof(input.id), "%s", id);
        snprintf(input.name, sizeof(input.name), "%s", name);
        snprintf(input.gender, sizeof(input.gender), "%s", gender);
        snprintf(input.major, sizeof(input.major), "%s", major);
        snprintf(input.class_name, sizeof(input.class_name), "%s", class_name);
        input.grade = grade;
        input.max_credits = max_credits;
        result = context->is_new ? catalog_student_add(&g_app, &input) :
                                   catalog_student_update(&g_app, original->id, &input);
        if (result != CATALOG_OK) {
            gui_show_catalog_error(result);
            return 0;
        }
        return 1;
    }

    if (context->kind == FORM_COURSE) {
        char code[COURSE_CODE_LEN];
        char name[COURSE_NAME_LEN];
        char type[COURSE_TYPE_LEN];
        char term[TERM_LEN];
        char prerequisites[512];
        int credits;
        Course input;
        Course *original = (Course *)context->original;
        CatalogResult result;

        if (!gui_field_text(context, 0, code, sizeof(code)) ||
            !gui_field_text(context, 1, name, sizeof(name)) ||
            !gui_field_text(context, 2, type, sizeof(type)) ||
            !gui_field_text(context, 4, term, sizeof(term)) ||
            !gui_field_text(context, 5, prerequisites, sizeof(prerequisites))) {
            gui_form_error(context, L"有字段为空或过长，请检查课程号、名称、类型、学期和先修课程。");
            return 0;
        }
        if (code[0] == '\0' || name[0] == '\0' || type[0] == '\0' || term[0] == '\0') {
            gui_form_error(context, L"请完整填写课程号、课程名称、课程类型和开课学期。");
            return 0;
        }
        if (!gui_field_int(context, 3, 1, 20, &credits)) {
            gui_form_error(context, L"学分必须是 1 到 20 之间的整数。");
            return 0;
        }

        ZeroMemory(&input, sizeof(input));
        snprintf(input.code, sizeof(input.code), "%s", code);
        snprintf(input.name, sizeof(input.name), "%s", name);
        snprintf(input.type, sizeof(input.type), "%s", type);
        snprintf(input.term, sizeof(input.term), "%s", term);
        input.credits = credits;
        if (prerequisites[0] != '\0' &&
            !gui_parse_prerequisites(prerequisites, &input.prerequisites)) {
            gui_form_error(context, L"先修课程格式无效：请用逗号分隔已存在的课程号，不要重复。");
            return 0;
        }
        result = context->is_new ? catalog_course_add(&g_app, &input) :
                                   catalog_course_update(&g_app, original->code, &input);
        if (result != CATALOG_OK) {
            gui_show_catalog_error(result);
            return 0;
        }
        return 1;
    }

    if (context->kind == FORM_OFFERING) {
        char id[OFFERING_ID_LEN];
        char course_code[32];
        char teacher[TEACHER_NAME_LEN];
        char term[TERM_LEN];
        int capacity;
        int start_period;
        int end_period;
        int weekday;
        Course *course;
        Offering *original = (Offering *)context->original;
        Offering input;
        CatalogResult result;

        if (!gui_field_text(context, 0, id, sizeof(id)) ||
            !gui_field_text(context, 1, course_code, sizeof(course_code)) ||
            !gui_field_text(context, 6, teacher, sizeof(teacher)) ||
            !gui_field_text(context, 7, term, sizeof(term))) {
            gui_form_error(context, L"有字段为空或过长，请检查编号、课程号、教师和开课学期。");
            return 0;
        }
        if (!gui_field_int(context, 2, 1, 10000, &capacity)) {
            gui_form_error(context, L"容量必须是 1 到 10000 之间的整数。");
            return 0;
        }
        weekday = (int)SendMessageW(context->fields[3].control, CB_GETCURSEL, 0, 0);
        if (weekday < 0 || weekday >= WEEK_DAYS) {
            gui_form_error(context, L"请选择上课星期。");
            return 0;
        }
        if (!gui_field_int(context, 4, 1, 12, &start_period) ||
            !gui_field_int(context, 5, 1, 12, &end_period)) {
            gui_form_error(context, L"开始和结束节次必须是 1 到 12 之间的整数。");
            return 0;
        }
        if (end_period < start_period) {
            gui_form_error(context, L"结束节次不能早于开始节次。");
            return 0;
        }
        if (teacher[0] == '\0') {
            gui_form_error(context, L"请填写授课教师。");
            return 0;
        }
        if (context->is_new &&
            (id[0] == '\0' || course_code[0] == '\0' || term[0] == '\0')) {
            gui_form_error(context, L"请填写开课记录编号、课程号和开课学期。");
            return 0;
        }

        ZeroMemory(&input, sizeof(input));
        if (context->is_new) {
            course = course_table_find(&g_app.courses, course_code);
            if (course == NULL) {
                gui_form_error(context, L"未找到课程号“%hs”对应的课程。", course_code);
                return 0;
            }
            snprintf(input.id, sizeof(input.id), "%s", id);
            input.course = course;
            snprintf(input.teacher, sizeof(input.teacher), "%s", teacher);
            snprintf(input.term, sizeof(input.term), "%s", term);
        } else {
            input = *original;
            snprintf(input.teacher, sizeof(input.teacher), "%s", teacher);
        }
        input.capacity = capacity;
        input.weekday = (Weekday)weekday;
        input.start_period = start_period;
        input.end_period = end_period;

        result = context->is_new ? catalog_offering_add(&g_app, &input) :
                                   catalog_offering_update(&g_app, original->id, &input);
        if (result != CATALOG_OK) {
            gui_show_catalog_error(result);
            return 0;
        }
        return 1;
    }
    return 0;
}

static void gui_form_build_controls(HWND hwnd, FormContext *context)
{
    int i;
    int y = 24;
    int button_top;
    int button_left;

    for (i = 0; i < context->field_count; ++i) {
        FormField *field = &context->fields[i];
        HWND label = CreateWindowExW(0, L"STATIC", field->label,
                                     WS_CHILD | WS_VISIBLE,
                                     24, y + 3, 218, 24, hwnd,
                                     (HMENU)(INT_PTR)(ID_FORM_FIRST_STATIC + i),
                                     g_instance, NULL);
        gui_set_control_font(label, g_font_ui);

        if (field->kind == FIELD_WEEKDAY) {
            HWND combo = CreateWindowExW(
                0, L"COMBOBOX", L"",
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
                250, y, 180, 190, hwnd,
                (HMENU)(INT_PTR)(ID_FORM_FIRST_EDIT + i), g_instance, NULL);
            int day;

            field->control = combo;
            for (day = 0; day < WEEK_DAYS; ++day) {
                wchar_t name[32];
                gui_utf8_to_wide(query_weekday_name((Weekday)day), name,
                                 (int)(sizeof(name) / sizeof(name[0])));
                SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)name);
            }
            SendMessageW(combo, CB_SETCURSEL, (WPARAM)field->initial_weekday, 0);
            gui_set_control_font(combo, g_font_ui);
        } else {
            DWORD style = WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL;
            HWND edit;

            if (field->readonly) {
                style |= ES_READONLY;
            } else {
                style |= WS_TABSTOP;
            }
            edit = CreateWindowExW(
                WS_EX_CLIENTEDGE, L"EDIT", field->initial, style,
                250, y, 320, 26, hwnd,
                (HMENU)(INT_PTR)(ID_FORM_FIRST_EDIT + i), g_instance, NULL);
            field->control = edit;
            gui_set_control_font(edit, g_font_ui);
        }
        y += 44;
    }

    button_top = y + 14;
    button_left = 168;
    {
        HWND ok = CreateWindowExW(0, L"BUTTON", L"确定",
                                  WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                  button_left, button_top, 124, 34, hwnd,
                                  (HMENU)(INT_PTR)ID_FORM_OK, g_instance, NULL);
        HWND cancel = CreateWindowExW(0, L"BUTTON", L"取消",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                      button_left + 140, button_top, 124, 34, hwnd,
                                      (HMENU)(INT_PTR)ID_FORM_CANCEL, g_instance, NULL);
        gui_set_control_font(ok, g_font_ui);
        gui_set_control_font(cancel, g_font_ui);
    }
}

static LRESULT CALLBACK gui_form_proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    FormContext *context = (FormContext *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_CREATE: {
        CREATESTRUCTW *create = (CREATESTRUCTW *)lParam;
        context = (FormContext *)create->lpCreateParams;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)context);
        if (context != NULL) {
            context->hwnd = hwnd;
            gui_form_build_controls(hwnd, context);
        }
        return 0;
    }
    case WM_COMMAND:
        if (context == NULL) {
            break;
        }
        if (LOWORD(wParam) == ID_FORM_OK) {
            if (gui_form_apply(context)) {
                context->completed = 1;
                DestroyWindow(hwnd);
            }
            return 0;
        }
        if (LOWORD(wParam) == ID_FORM_CANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wParam;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, COLOR_TEXT);
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

static int gui_form_show(FormContext *context)
{
    const wchar_t *kind_name;
    wchar_t title[128];
    int client_width = 600;
    int client_height = 24 + context->field_count * 44 + 14 + 34 + 28;
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    DWORD ex_style = WS_EX_DLGMODALFRAME | WS_EX_CONTROLPARENT;
    RECT window_rect;
    RECT owner_rect;
    HWND dialog;
    MSG message;
    int i;
    int quit = 0;

    switch (context->kind) {
    case FORM_STUDENT:
        kind_name = L"学生";
        break;
    case FORM_COURSE:
        kind_name = L"课程";
        break;
    default:
        kind_name = L"教学班";
        break;
    }
    swprintf(title, (sizeof(title) / sizeof(title[0])), L"%ls%ls",
             context->is_new ? L"新增" : L"编辑", kind_name);

    window_rect.left = 0;
    window_rect.top = 0;
    window_rect.right = client_width;
    window_rect.bottom = client_height;
    AdjustWindowRectEx(&window_rect, style, FALSE, ex_style);
    GetWindowRect(g_hwnd, &owner_rect);
    {
        int width = window_rect.right - window_rect.left;
        int height = window_rect.bottom - window_rect.top;
        int x = owner_rect.left + ((owner_rect.right - owner_rect.left) - width) / 2;
        int y = owner_rect.top + ((owner_rect.bottom - owner_rect.top) - height) / 2;

        dialog = CreateWindowExW(ex_style, FORM_CLASS_NAME, title, style | WS_VISIBLE,
                                 x, y, width, height, g_hwnd, NULL, g_instance, context);
    }
    if (dialog == NULL) {
        gui_show_message(g_hwnd, L"无法创建编辑窗口。", L"窗口错误", MB_OK | MB_ICONERROR);
        return 0;
    }
    EnableWindow(g_hwnd, FALSE);
    SetForegroundWindow(dialog);
    for (i = 0; i < context->field_count; ++i) {
        if (!context->fields[i].readonly) {
            SetFocus(context->fields[i].control);
            break;
        }
    }

    while (IsWindow(dialog)) {
        BOOL result = GetMessageW(&message, NULL, 0, 0);
        if (result <= 0) {
            if (result == 0) {
                quit = 1;
                DestroyWindow(dialog);
                PostQuitMessage((int)message.wParam);
            }
            break;
        }
        if (!IsDialogMessageW(dialog, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    EnableWindow(g_hwnd, TRUE);
    SetForegroundWindow(g_hwnd);
    if (quit) {
        return 0;
    }
    return context->completed;
}

static void gui_open_student_form(Student *student)
{
    FormContext context;

    gui_form_init_student(&context, student);
    if (gui_form_show(&context)) {
        gui_commit_change();
    }
}

static void gui_open_course_form(Course *course)
{
    FormContext context;

    gui_form_init_course(&context, course);
    if (gui_form_show(&context)) {
        gui_commit_change();
    }
}

static void gui_open_offering_form(Offering *offering)
{
    FormContext context;

    gui_form_init_offering(&context, offering);
    if (gui_form_show(&context)) {
        gui_commit_change();
    }
}

static void gui_delete_selected_student(void)
{
    Student *student = gui_selected_list_student();
    wchar_t name[NAME_LEN * 3];
    wchar_t prompt[512];
    CatalogResult result;

    if (student == NULL) {
        gui_show_message(g_hwnd, L"请先在学生列表中选择一行。", L"删除学生",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    gui_utf8_to_wide(student->name, name, (int)(sizeof(name) / sizeof(name[0])));
    swprintf(prompt, (sizeof(prompt) / sizeof(prompt[0])),
             L"确认删除学生 %hs %ls 吗？\n有选课记录时将不能删除。", student->id, name);
    if (MessageBoxW(g_hwnd, prompt, L"删除学生",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    result = catalog_student_delete(&g_app, student->id);
    if (result != CATALOG_OK) {
        gui_show_catalog_error(result);
        return;
    }
    gui_set_status(L"已删除学生，修改已保存。");
    gui_commit_change();
}

static void gui_delete_selected_course(void)
{
    Course *course = gui_selected_list_course();
    wchar_t name[COURSE_NAME_LEN * 3];
    wchar_t prompt[512];
    CatalogResult result;

    if (course == NULL) {
        gui_show_message(g_hwnd, L"请先在课程列表中选择一行。", L"删除课程",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    gui_utf8_to_wide(course->name, name, (int)(sizeof(name) / sizeof(name[0])));
    swprintf(prompt, (sizeof(prompt) / sizeof(prompt[0])),
             L"确认删除课程 %hs %ls 吗？\n存在开课记录、学生已修或其它课程先修引用时将不能删除。",
             course->code, name);
    if (MessageBoxW(g_hwnd, prompt, L"删除课程",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    result = catalog_course_delete(&g_app, course->code);
    if (result != CATALOG_OK) {
        gui_show_catalog_error(result);
        return;
    }
    gui_set_status(L"已删除课程，修改已保存。");
    gui_commit_change();
}

static void gui_delete_selected_offering(void)
{
    Offering *offering = gui_selected_list_offering();
    wchar_t course_name[COURSE_NAME_LEN * 3];
    wchar_t prompt[512];
    CatalogResult result;

    if (offering == NULL) {
        gui_show_message(g_hwnd, L"请先在开课记录列表中选择一行。", L"删除教学班",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    gui_utf8_to_wide(offering->course->name, course_name,
                     (int)(sizeof(course_name) / sizeof(course_name[0])));
    swprintf(prompt, (sizeof(prompt) / sizeof(prompt[0])),
             L"确认删除教学班 %hs（%hs %ls）吗？\n存在选课或候补记录时将不能删除。",
             offering->id, offering->course->code, course_name);
    if (MessageBoxW(g_hwnd, prompt, L"删除教学班",
                    MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) {
        return;
    }
    result = catalog_offering_delete(&g_app, offering->id);
    if (result != CATALOG_OK) {
        gui_show_catalog_error(result);
        return;
    }
    gui_set_status(L"已删除教学班，修改已保存。");
    gui_commit_change();
}

static void gui_enroll_selected(void)
{
    Student *student = gui_combo_student();
    Offering *offering = gui_selected_list_offering();
    Selection *created = NULL;
    EnrollmentResult result;
    wchar_t message[512];
    wchar_t record_id[RECORD_ID_LEN * 3];

    if (student == NULL) {
        gui_show_message(g_hwnd, L"请先选择学生。", L"选课",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (offering == NULL) {
        gui_show_message(g_hwnd, L"请先在教学班列表中选择一行。", L"选课",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    result = enrollment_select(&g_app, student, offering, &created);
    if (result != ENROLL_SELECTED && result != ENROLL_WAITLISTED) {
        wchar_t reason[1024];
        gui_utf8_to_wide(enrollment_result_message(result), reason,
                         (int)(sizeof(reason) / sizeof(reason[0])));
        swprintf(message, (sizeof(message) / sizeof(message[0])), L"%ls", reason);
        if (result == ENROLL_SAME_COURSE) {
            wcscat(message,
                   L"\n提示：已选同课程的一个教学班时，只有满员教学班可以候补转班。");
        }
        gui_show_message(g_hwnd, message, L"选课失败", MB_OK | MB_ICONWARNING);
        return;
    }

    gui_utf8_to_wide(created != NULL ? created->record_id : "", record_id,
                     (int)(sizeof(record_id) / sizeof(record_id[0])));
    swprintf(message, (sizeof(message) / sizeof(message[0])), L"%ls（记录编号：%ls）",
             result == ENROLL_SELECTED ? L"选课成功" : L"课程已满，已加入候补队列",
             record_id);
    gui_commit_change();
    gui_show_message(g_hwnd, message,
                     result == ENROLL_SELECTED ? L"选课成功" : L"候补已加入",
                     MB_OK | MB_ICONINFORMATION);
}

static void gui_drop_selected(void)
{
    Student *student = gui_combo_student();
    Offering *offering = gui_selected_list_offering();
    WaitlistPromotionReport promotion;
    EnrollmentResult result;
    wchar_t message[1024];

    if (student == NULL) {
        gui_show_message(g_hwnd, L"请先选择学生。", L"退课",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (offering == NULL) {
        gui_show_message(g_hwnd, L"请先在教学班列表中选择一行。", L"退课",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    result = enrollment_drop(&g_app, student, offering, &promotion);
    if (result != ENROLL_DROPPED) {
        gui_show_error_utf8(enrollment_result_message(result));
        return;
    }
    gui_commit_change();
    swprintf(message, (sizeof(message) / sizeof(message[0])),
             L"退课成功。\n本次候补递补：%d 人。", promotion.promoted_count);
    if (promotion.promoted_count > 0) {
        wcscat(message, L"\n已自动更新递补学生的学分、课表和已选人数；"
                        L"如原已选同课程另一教学班，将自动退出原教学班并转班。");
    } else if (!promotion.head_blocked) {
        wcscat(message, L"\n该教学班当前没有可递补的候补学生。");
    }
    if (promotion.head_blocked) {
        wcscat(message, L"\n候补队首不满足递补条件，本轮未递补，队列保持不变。");
    }
    gui_show_message(g_hwnd, message, L"退课成功", MB_OK | MB_ICONINFORMATION);
}

static void gui_show_waitlist(void)
{
    Offering *offering = gui_selected_list_offering();
    const WaitNode *node;
    int position = 0;
    Utf8Buffer buffer;
    static wchar_t wide[QUERY_BUFFER_SIZE];

    if (offering == NULL) {
        gui_show_message(g_hwnd, L"请先在教学班列表中选择一行。", L"候补队列",
                         MB_OK | MB_ICONINFORMATION);
        return;
    }
    gui_buffer_init(&buffer);
    gui_buffer_append(&buffer, "%s · %s %s · 候补队列\n",
                      offering->id, offering->course->code, offering->course->name);
    gui_buffer_append(&buffer, "==============================================\n");
    node = offering->wait_queue != NULL ? offering->wait_queue->head : NULL;
    if (node == NULL) {
        gui_buffer_append(&buffer, "候补队列为空。\n");
    }
    while (node != NULL) {
        ++position;
        if (node->selection != NULL && node->selection->student != NULL) {
            gui_buffer_append(&buffer, "第 %d 位 | %s | %s %s | 入队时间 %s | %s\n",
                              position, node->queue_id,
                              node->selection->student->id,
                              node->selection->student->name,
                              node->enqueue_time,
                              query_status_name(node->selection->status));
        } else {
            gui_buffer_append(&buffer, "第 %d 位 | %s | 记录缺失\n", position,
                              node->queue_id);
        }
        node = node->next;
    }
    gui_utf8_to_wide(buffer.data, wide, QUERY_BUFFER_SIZE);
    gui_show_message(g_hwnd, wide, L"候补队列", MB_OK | MB_ICONINFORMATION);
}

static void gui_handle_tool(int index)
{
    if (g_page == PAGE_STUDENTS) {
        if (index == 0) {
            gui_open_student_form(NULL);
        } else if (index == 1) {
            Student *student = gui_selected_list_student();
            if (student == NULL) {
                gui_show_message(g_hwnd, L"请先在学生列表中选择一行。", L"编辑学生",
                                 MB_OK | MB_ICONINFORMATION);
            } else {
                gui_open_student_form(student);
            }
        } else if (index == 2) {
            gui_delete_selected_student();
        } else if (index == 3) {
            gui_refresh_page();
        }
    } else if (g_page == PAGE_COURSES) {
        if (index == 0) {
            gui_open_course_form(NULL);
        } else if (index == 1) {
            Course *course = gui_selected_list_course();
            if (course == NULL) {
                gui_show_message(g_hwnd, L"请先在课程列表中选择一行。", L"编辑课程",
                                 MB_OK | MB_ICONINFORMATION);
            } else {
                gui_open_course_form(course);
            }
        } else if (index == 2) {
            gui_delete_selected_course();
        } else if (index == 3) {
            gui_refresh_page();
        }
    } else if (g_page == PAGE_OFFERINGS) {
        if (index == 0) {
            gui_open_offering_form(NULL);
        } else if (index == 1) {
            Offering *offering = gui_selected_list_offering();
            if (offering == NULL) {
                gui_show_message(g_hwnd, L"请先在开课记录列表中选择一行。", L"编辑教学班",
                                 MB_OK | MB_ICONINFORMATION);
            } else {
                gui_open_offering_form(offering);
            }
        } else if (index == 2) {
            gui_delete_selected_offering();
        } else if (index == 3) {
            gui_refresh_page();
        }
    } else if (g_page == PAGE_ENROLLMENT) {
        if (index == 0) {
            gui_enroll_selected();
        } else if (index == 1) {
            gui_drop_selected();
        } else if (index == 2) {
            gui_show_waitlist();
        } else if (index == 3) {
            gui_refresh_page();
        }
    } else if (g_page == PAGE_QUERY) {
        gui_show_query_result(index);
    }
}

static void gui_handle_combo_change(void)
{
    int selected = (int)SendMessageW(g_combo, CB_GETCURSEL, 0, 0);

    if (selected >= 0) {
        Student *student = (Student *)SendMessageW(g_combo, CB_GETITEMDATA,
                                                    (WPARAM)selected, 0);
        if (student != NULL) {
            snprintf(g_selected_student_id, sizeof(g_selected_student_id), "%s",
                     student->id);
        }
    }
    if (g_page == PAGE_ENROLLMENT) {
        gui_populate_enrollment();
    } else if (g_page == PAGE_QUERY) {
        gui_set_query_wide(
            L"学生已切换。请点击上方按钮查看课表、学分统计、推荐课程或选课记录。\r\n");
    }
}

static void gui_create_main_controls(HWND hwnd)
{
    int i;
    INITCOMMONCONTROLSEX common;

    common.dwSize = sizeof(common);
    common.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&common);

    for (i = 0; i < PAGE_COUNT; ++i) {
        g_nav[i] = CreateWindowExW(
            0, L"BUTTON", NAV_LABELS[i],
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 10, 10, hwnd,
            (HMENU)(INT_PTR)(ID_NAV_BASE + i), g_instance, NULL);
        gui_set_control_font(g_nav[i], g_font_nav);
    }

    for (i = 0; i < 4; ++i) {
        g_tool[i] = CreateWindowExW(
            0, L"BUTTON", L"",
            WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON,
            0, 0, 10, 10, hwnd,
            (HMENU)(INT_PTR)(ID_TOOL_BASE + i), g_instance, NULL);
        gui_set_control_font(g_tool[i], g_font_ui);
    }

    g_list = CreateWindowExW(
        WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL |
            LVS_SHOWSELALWAYS | LVS_NOSORTHEADER,
        0, 0, 10, 10, hwnd, (HMENU)(INT_PTR)ID_LIST_VIEW, g_instance, NULL);
    ListView_SetExtendedListViewStyle(
        g_list, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
    gui_set_control_font(g_list, g_font_list);

    g_combo_label = CreateWindowExW(
        0, L"STATIC", L"选择学生：",
        WS_CHILD, 0, 0, 10, 10, hwnd,
        (HMENU)(INT_PTR)0, g_instance, NULL);
    gui_set_control_font(g_combo_label, g_font_ui);

    g_combo = CreateWindowExW(
        0, L"COMBOBOX", L"",
        WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        0, 0, 200, 280, hwnd,
        (HMENU)(INT_PTR)ID_STUDENT_COMBO, g_instance, NULL);
    SendMessageW(g_combo, CB_SETDROPPEDWIDTH, 430, 0);
    gui_set_control_font(g_combo, g_font_ui);

    g_query = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_READONLY |
            ES_AUTOVSCROLL | ES_NOHIDESEL,
        0, 0, 10, 10, hwnd,
        (HMENU)(INT_PTR)ID_QUERY_OUTPUT, g_instance, NULL);
    SendMessageW(g_query, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                 MAKELPARAM(10, 10));
    gui_set_control_font(g_query, g_font_ui);

    g_save_button = CreateWindowExW(
        0, L"BUTTON", L"保存数据",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 100, 32, hwnd,
        (HMENU)(INT_PTR)ID_SAVE_BUTTON, g_instance, NULL);
    gui_set_control_font(g_save_button, g_font_ui);
}

static void gui_on_command(HWND hwnd, WPARAM wParam, LPARAM lParam)
{
    int id = LOWORD(wParam);
    int notification = HIWORD(wParam);

    (void)hwnd;
    (void)lParam;
    if (id >= ID_NAV_BASE && id < ID_NAV_BASE + PAGE_COUNT &&
        notification == BN_CLICKED) {
        gui_go_page((Page)(id - ID_NAV_BASE));
    } else if (id == ID_SAVE_BUTTON && notification == BN_CLICKED) {
        gui_save_manual();
    } else if (id >= ID_TOOL_BASE && id < ID_TOOL_BASE + 4 &&
               notification == BN_CLICKED) {
        gui_handle_tool(id - ID_TOOL_BASE);
    } else if (id == ID_STUDENT_COMBO && notification == CBN_SELCHANGE) {
        gui_handle_combo_change();
    }
}

static void gui_on_notify(LPARAM lParam)
{
    const NMHDR *header = (const NMHDR *)lParam;

    if (header != NULL && header->idFrom == ID_LIST_VIEW && header->code == NM_DBLCLK) {
        if (g_page == PAGE_STUDENTS || g_page == PAGE_COURSES ||
            g_page == PAGE_OFFERINGS) {
            gui_handle_tool(1);
        }
    }
}

static LRESULT gui_on_draw_item(LPARAM lParam)
{
    DRAWITEMSTRUCT *draw = (DRAWITEMSTRUCT *)lParam;

    if (draw == NULL) {
        return FALSE;
    }
    if (draw->CtlID == ID_SAVE_BUTTON) {
        COLORREF background = g_save_failed ? RGB(185, 28, 28) : COLOR_ACCENT;
        gui_fill_rect(draw->hDC, &draw->rcItem, background);
        gui_draw_text(draw->hDC, g_font_ui, RGB(255, 255, 255), L"保存数据",
                      draw->rcItem.left, draw->rcItem.top,
                      draw->rcItem.right - draw->rcItem.left,
                      draw->rcItem.bottom - draw->rcItem.top,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return TRUE;
    }
    if (draw->CtlID >= ID_NAV_BASE && draw->CtlID < ID_NAV_BASE + PAGE_COUNT) {
        int index = draw->CtlID - ID_NAV_BASE;
        int selected = index == (int)g_page;
        HBRUSH previous_brush;
        HFONT previous_font;

        if (selected) {
            gui_round_panel(draw->hDC, &draw->rcItem, 16, COLOR_ACCENT, COLOR_ACCENT);
        } else {
            gui_fill_rect(draw->hDC, &draw->rcItem, COLOR_SIDEBAR);
        }
        SetBkMode(draw->hDC, TRANSPARENT);
        SetTextColor(draw->hDC, selected ? RGB(255, 255, 255) : RGB(51, 65, 85));
        previous_font = (HFONT)SelectObject(draw->hDC,
                                            selected ? g_font_nav_bold : g_font_nav);
        (void)previous_brush;
        {
            RECT label_rect = draw->rcItem;
            label_rect.left += 20;
            DrawTextW(draw->hDC, NAV_LABELS[index], -1, &label_rect,
                      DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        }
        SelectObject(draw->hDC, previous_font);
        return TRUE;
    }
    return FALSE;
}

static LRESULT CALLBACK gui_main_proc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE:
        g_hwnd = hwnd;
        gui_create_main_controls(hwnd);
        return 0;
    case WM_SIZE:
        if (g_list != NULL) {
            gui_layout_controls();
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;
    case WM_PAINT:
        return gui_on_paint(hwnd);
    case WM_ERASEBKGND:
        return 1;
    case WM_DRAWITEM:
        return gui_on_draw_item(lParam);
    case WM_COMMAND:
        gui_on_command(hwnd, wParam, lParam);
        return 0;
    case WM_NOTIFY:
        gui_on_notify(lParam);
        return 0;
    case WM_CTLCOLORSTATIC:
        if ((HWND)lParam == g_query) {
            HDC dc = (HDC)wParam;
            SetBkColor(dc, RGB(255, 255, 255));
            SetTextColor(dc, COLOR_TEXT);
            return (LRESULT)GetStockObject(WHITE_BRUSH);
        }
        if ((HWND)lParam == g_combo_label && g_brush_bg != NULL) {
            HDC dc = (HDC)wParam;
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, COLOR_TEXT);
            return (LRESULT)g_brush_bg;
        }
        break;
    case WM_CLOSE:
        if (g_save_failed) {
            if (MessageBoxW(hwnd,
                            L"上次保存到 CSV 失败，当前修改可能尚未写入文件。\n确定仍然退出吗？",
                            L"确认退出",
                            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES) {
                return 0;
            }
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

static int gui_register_classes(HINSTANCE instance)
{
    WNDCLASSEXW window_class;
    WNDCLASSEXW form_class;

    ZeroMemory(&window_class, sizeof(window_class));
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_HREDRAW | CS_VREDRAW;
    window_class.lpfnWndProc = gui_main_proc;
    window_class.hInstance = instance;
    window_class.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = NULL;
    window_class.lpszClassName = MAIN_CLASS_NAME;
    if (RegisterClassExW(&window_class) == 0) {
        return 0;
    }

    ZeroMemory(&form_class, sizeof(form_class));
    form_class.cbSize = sizeof(form_class);
    form_class.lpfnWndProc = gui_form_proc;
    form_class.hInstance = instance;
    form_class.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    form_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    form_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    form_class.lpszClassName = FORM_CLASS_NAME;
    return RegisterClassExW(&form_class) != 0;
}

static int gui_prepare_data_directory(wchar_t *wide_data_dir, int wide_count)
{
    wchar_t executable[MAX_PATH];
    wchar_t *slash;

    if (GetModuleFileNameW(NULL, executable, MAX_PATH) == 0) {
        return 0;
    }
    slash = wcsrchr(executable, L'\\');
    if (slash == NULL) {
        executable[0] = L'\0';
    } else {
        slash[1] = L'\0';
    }
    if (swprintf(wide_data_dir, (size_t)wide_count, L"%lsdata", executable) < 0) {
        return 0;
    }
    if (WideCharToMultiByte(CP_UTF8, 0, wide_data_dir, -1, g_data_dir,
                            (int)sizeof(g_data_dir), NULL, NULL) == 0) {
        return 0;
    }
    return 1;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous_instance,
                   LPSTR command_line, int show_command)
{
    MSG message;
    int get_message_result;
    wchar_t data_dir_wide[MAX_PATH + 16];
    RECT window_rect;
    DWORD main_style;
    const DWORD main_ex_style = WS_EX_APPWINDOW;

    (void)previous_instance;
    (void)command_line;
    (void)freopen("NUL", "w", stdout);
    (void)freopen("NUL", "w", stderr);

    SetProcessDPIAware();
    g_instance = instance;
    message.wParam = 0;
    if (app_init(&g_app) != 0) {
        MessageBoxW(NULL, L"初始化失败：内存不足。", L"高校选课管理系统",
                    MB_OK | MB_ICONERROR);
        return 1;
    }
    g_app_initialized = 1;
    if (!gui_prepare_data_directory(data_dir_wide,
                                    (int)(sizeof(data_dir_wide) / sizeof(data_dir_wide[0])))) {
        MessageBoxW(NULL, L"无法确定数据目录。", L"高校选课管理系统",
                    MB_OK | MB_ICONERROR);
        app_destroy(&g_app);
        return 1;
    }
    if (fileio_load_all(&g_app, g_data_dir, &g_report) != 0) {
        wchar_t detail[1400];
        swprintf(detail, (sizeof(detail) / sizeof(detail[0])),
                 L"无法加载数据目录：\n%ls\n请确认 data 文件夹与程序位于同一目录，且 CSV 格式正确。",
                 data_dir_wide);
        MessageBoxW(NULL, detail, L"数据加载失败", MB_OK | MB_ICONERROR);
        app_destroy(&g_app);
        return 1;
    }

    gui_create_fonts();
    if (!gui_register_classes(instance)) {
        gui_destroy_fonts();
        app_destroy(&g_app);
        return 1;
    }
    g_brush_bg = CreateSolidBrush(COLOR_APP_BG);
    window_rect.left = 0;
    window_rect.top = 0;
    window_rect.right = APP_CLIENT_W;
    window_rect.bottom = APP_CLIENT_H;
    main_style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    AdjustWindowRectEx(&window_rect, main_style, FALSE, main_ex_style);
    g_hwnd = CreateWindowExW(
        main_ex_style, MAIN_CLASS_NAME, L"高校选课管理系统", main_style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        window_rect.right - window_rect.left, window_rect.bottom - window_rect.top,
        NULL, NULL, instance, NULL);
    if (g_hwnd == NULL) {
        if (g_brush_bg != NULL) {
            DeleteObject(g_brush_bg);
        }
        gui_destroy_fonts();
        app_destroy(&g_app);
        return 1;
    }

    gui_set_status(L"已加载数据 · 修改自动保存");
    gui_go_page(PAGE_OVERVIEW);
    ShowWindow(g_hwnd, show_command);
    UpdateWindow(g_hwnd);

    get_message_result = 0;
    while ((get_message_result = GetMessageW(&message, NULL, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    if (g_brush_bg != NULL) {
        DeleteObject(g_brush_bg);
        g_brush_bg = NULL;
    }
    gui_destroy_fonts();
    if (g_app_initialized) {
        app_destroy(&g_app);
    }
    return get_message_result == -1 ? 1 : (int)message.wParam;
}
