#ifndef COURSE_SYSTEM_FILEIO_H
#define COURSE_SYSTEM_FILEIO_H

#include "app.h"
#include "types.h"

/*
 * 启动数据校验报告。
 * 这里只统计警告；结构性错误（打不开文件、格式错误、关联对象不存在等）
 * 由 fileio_load_all 返回 -1 表示。
 */
typedef struct {
    int rule1_conflicts;              /* 同一学生同一学期同一课程的多条“已选上”记录对数 */
    int completed_set_mismatches;     /* 已修课程集合与选课明细不一致的学生数 */
    int credit_mismatches;            /* 已修/本学期学分与选课明细不一致的学生数 */
    int offering_count_mismatches;    /* 开课记录已选人数与明细不一致的开课记录数 */
    int time_conflicts;               /* 当前学期已选课程的时间冲突数 */
    int waitlist_mismatches;          /* 候补表与候补中选课记录不一致的数量 */
    int total_warnings;
} ValidationReport;

/*
 * 从 data_dir 下的 config.txt 和五个 CSV 加载全部数据。
 *
 * 约定：
 *   - app 必须已经用 app_init 初始化，且当前为空；
 *   - 加载失败时，已加载的部分仍留在 app 中，由调用者执行 app_destroy 清理；
 *   - finish 后会把校验统计写入 report（如果 report 非空），同时把警告打印到 stdout。
 *
 * 成功返回 0，失败返回 -1。
 */
int fileio_load_all(AppState *app, const char *data_dir, ValidationReport *report);

/*
 * 把当前 AppState 写回 data_dir：
 * config.txt、students.csv、courses.csv、offerings.csv、selections.csv、waitlist.csv。
 * CSV 保持 UTF-8 BOM + CRLF；学生/课程/选课记录/候补记录按主键排序，
 * 开课记录按链表顺序写出。成功返回 0，失败返回 -1。
 */
int fileio_save_all(const AppState *app, const char *data_dir);

#endif /* COURSE_SYSTEM_FILEIO_H */
