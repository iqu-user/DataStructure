#include <stdio.h>

#include "app.h"
#include "fileio.h"
#include "offering.h"
#include "ui.h"
#include "waitlist.h"

static int total_waitlist(const AppState *app)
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

int main(int argc, char **argv)
{
    const char *data_dir;
    AppState app;
    ValidationReport report;
    int rc;

    if (argc > 2) {
        fprintf(stderr, "用法：%s [数据目录]\n", argv[0]);
        return 1;
    }
    data_dir = argc == 2 ? argv[1] : "data";

    if (app_init(&app) != 0) {
        fprintf(stderr, "初始化失败：内存不足。\n");
        return 1;
    }

    printf("正在加载数据目录：%s\n", data_dir);
    if (fileio_load_all(&app, data_dir, &report) != 0) {
        fprintf(stderr, "数据加载失败，请检查目录和 CSV 格式。\n");
        app_destroy(&app);
        return 1;
    }

    printf("加载完成：当前学期 %s，学生 %d 人，课程 %d 门，开课记录 %d 个，候补 %d 条。\n",
           app.current_term, app.students.size, app.courses.size,
           offering_list_count(app.offerings), total_waitlist(&app));

    rc = ui_run(&app, data_dir);
    app_destroy(&app);
    return rc == 0 ? 0 : 1;
}
