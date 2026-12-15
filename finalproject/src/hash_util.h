#ifndef COURSE_SYSTEM_HASH_UTIL_H
#define COURSE_SYSTEM_HASH_UTIL_H

/* 装载因子上限：插入前检查，超过后触发扩容 */
#define HASH_LOAD_FACTOR 0.75

/*
 * 哈希表函数的统一返回码。
 * 查找/删除不存在的元素时直接返回 NULL，不需要单独的 NOT_FOUND 码。
 */
typedef enum {
    TABLE_OK = 0,
    TABLE_DUPLICATE = 1,   /* 主键已存在 */
    TABLE_NOMEM = -1,      /* 内存分配失败或容量已到上限 */
    TABLE_INVALID = -2     /* 参数无效，或表尚未初始化 */
} TableResult;

/*
 * 对 C 字符串计算散列值（djb2）。
 * 键是学号/课程号等字符串，不能直接对整数取余。
 */
unsigned long hash_string(const char *text);

/*
 * 返回大于 current_capacity 的下一个素数容量；
 * 若已超出内置素数表上限，返回 0。
 */
int hash_next_capacity(int current_capacity);

#endif /* COURSE_SYSTEM_HASH_UTIL_H */
