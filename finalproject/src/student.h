#ifndef COURSE_SYSTEM_STUDENT_H
#define COURSE_SYSTEM_STUDENT_H

#include "types.h"
#include "hash_util.h"

#define STUDENT_TABLE_INITIAL_CAPACITY 97

/*
 * 学生哈希表（链地址法）。
 *
 * 所有权约定：
 *   - student_table_insert 成功时，表接管 student 的内存；失败时仍由调用者负责。
 *   - student_table_remove 成功后，返回被摘下的 Student，调用者负责释放。
 *   - student_table_destroy 释放桶数组和表中所有 Student 节点。
 *     它不负责释放 Student.selections；选课记录由 AppState 的销毁流程统一释放。
 */
TableResult student_table_init(StudentTable *table);
void student_table_destroy(StudentTable *table);
Student *student_table_find(const StudentTable *table, const char *id);
TableResult student_table_insert(StudentTable *table, Student *student);
Student *student_table_remove(StudentTable *table, const char *id);

/* 按桶顺序遍历所有学生；遍历过程中不要删除节点。 */
void student_table_for_each(const StudentTable *table,
                            void (*visit)(Student *, void *),
                            void *context);

#endif /* COURSE_SYSTEM_STUDENT_H */
