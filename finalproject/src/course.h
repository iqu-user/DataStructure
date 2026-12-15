#ifndef COURSE_SYSTEM_COURSE_H
#define COURSE_SYSTEM_COURSE_H

#include "types.h"
#include "hash_util.h"

#define COURSE_TABLE_INITIAL_CAPACITY 23

/*
 * 课程哈希表（链地址法）。
 *
 * 所有权约定：
 *   - course_table_insert 成功时，表接管 course 的内存；失败时仍由调用者负责。
 *   - course_table_remove 成功后，返回被摘下的 Course，调用者负责释放。
 *   - course_table_destroy 释放桶数组和表中所有 Course 节点。
 */
TableResult course_table_init(CourseTable *table);
void course_table_destroy(CourseTable *table);
Course *course_table_find(const CourseTable *table, const char *code);
TableResult course_table_insert(CourseTable *table, Course *course);
Course *course_table_remove(CourseTable *table, const char *code);

#endif /* COURSE_SYSTEM_COURSE_H */
