#ifndef COURSE_SYSTEM_UI_H
#define COURSE_SYSTEM_UI_H

#include "app.h"

/*
 * 运行控制台多级菜单。
 * data_dir 用于手动“保存数据”和退出前保存。
 * 正常退出返回 0；退出保存失败返回 -1。
 */
int ui_run(AppState *app, const char *data_dir);

#endif /* COURSE_SYSTEM_UI_H */
