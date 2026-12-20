#include "app.h"

#include <string.h>

#include "course.h"
#include "offering.h"
#include "selection.h"
#include "student.h"

static void free_student_selections(Student *student, void *context)
{
    (void)context;
    selection_list_destroy(student->selections);
    student->selections = NULL;
}

int app_init(AppState *app)
{
    if (app == NULL) {
        return -1;
    }

    memset(app, 0, sizeof(*app));

    if (student_table_init(&app->students) != TABLE_OK) {
        return -1;
    }

    if (course_table_init(&app->courses) != TABLE_OK) {
        student_table_destroy(&app->students);
        memset(app, 0, sizeof(*app));
        return -1;
    }

    return 0;
}

void app_destroy(AppState *app)
{
    if (app == NULL) {
        return;
    }

    /*
     * 清理顺序：
     *   1. 开课记录链表：同时释放每个开课记录的候补队列（WaitQueue/WaitNode）
     *   2. 每个学生的选课记录链表
     *   3. 学生表和课程表
     * WaitNode 只引用 Selection，不拥有它；Selection 只引用 Offering，不拥有它。
     */
    offering_list_destroy(app->offerings);
    app->offerings = NULL;

    student_table_for_each(&app->students, free_student_selections, NULL);

    student_table_destroy(&app->students);
    course_table_destroy(&app->courses);

    memset(app, 0, sizeof(*app));
}
