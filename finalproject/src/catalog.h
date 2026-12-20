#ifndef COURSE_SYSTEM_CATALOG_H
#define COURSE_SYSTEM_CATALOG_H

#include "app.h"
#include "types.h"

typedef enum {
    CATALOG_OK = 0,
    CATALOG_ERR_INVALID,
    CATALOG_ERR_DUPLICATE,
    CATALOG_ERR_NOT_FOUND,
    CATALOG_ERR_IN_USE,
    CATALOG_ERR_CONFLICT,
    CATALOG_ERR_NO_MEMORY
} CatalogResult;

/*
 * 学生基础信息管理。
 *
 * 新增/修改只接收基本资料：姓名、性别、专业、班级、年级、最大可选学分。
 * 学号是主键，新增后不能修改；已修学分、本学期学分、已修课程集合、
 * 选课记录和课表缓存不通过这些函数修改。
 */
CatalogResult catalog_student_add(AppState *app, const Student *input);
CatalogResult catalog_student_update(AppState *app, const char *id, const Student *input);
CatalogResult catalog_student_delete(AppState *app, const char *id);

/*
 * 课程基础信息管理。
 *
 * 课程号是主键，新增后不能修改；可修改课程名称、类型、学分、开课学期和先修课程。
 * 修改课程学分时不回算历史成绩/已获得学分；仍在修读的本学期选课学分会同步重算。
 */
CatalogResult catalog_course_add(AppState *app, const Course *input);
CatalogResult catalog_course_update(AppState *app, const char *code, const Course *input);
CatalogResult catalog_course_delete(AppState *app, const char *code);

/*
 * 开课记录管理。
 *
 * 新增/修改时课程号（Course *）和开课学期不可变；可修改容量、上课星期、
 * 起止节次和授课教师。减少容量不能低于已选人数；修改上课时间不能造成
 * 当前学期已选学生出现时间冲突。
 */
CatalogResult catalog_offering_add(AppState *app, const Offering *input);
CatalogResult catalog_offering_update(AppState *app, const char *id, const Offering *input);
CatalogResult catalog_offering_delete(AppState *app, const char *id);

const char *catalog_result_message(CatalogResult result);

#endif /* COURSE_SYSTEM_CATALOG_H */
