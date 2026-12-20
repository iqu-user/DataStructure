#ifndef COURSE_SYSTEM_CSV_H
#define COURSE_SYSTEM_CSV_H

#include <stddef.h>
#include <stdio.h>

#define CSV_MAX_FIELDS 16

/*
 * 把一行 CSV 拆成字段，保留空字段，支持双引号包裹的字段和 "" 转义。
 * 只处理单行；不支持字段内嵌换行。
 *
 * line       : 原始行（只读），可带 UTF-8 BOM 和行尾换行
 * out        : 存放拆出的字段内容，字段之间用 '\0' 分隔
 * fields     : 返回每个字段在 out 中的起始地址
 * max_fields : fields 数组的容量
 *
 * 返回字段数；遇到空行返回 0；格式错误或缓冲区不够返回 -1。
 */
int csv_split(const char *line,
              char *out,
              size_t out_size,
              char *fields[],
              int max_fields);

/* 写一个 CSV 字段；必要时加双引号并转义内部的引号。 */
void csv_write_field(FILE *out, const char *text);

#endif /* COURSE_SYSTEM_CSV_H */
