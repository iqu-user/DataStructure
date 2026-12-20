#ifndef COURSE_SYSTEM_CODESET_H
#define COURSE_SYSTEM_CODESET_H

#include <stddef.h>

#include "types.h"

void codeset_clear(CodeSet *set);
int  codeset_add(CodeSet *set, const char *code);       /* 成功返回 0；非法/已满返回 -1 */
int  codeset_contains(const CodeSet *set, const char *code);
int  codeset_equal(const CodeSet *a, const CodeSet *b);
int  codeset_to_string(const CodeSet *set, char *buffer, size_t buffer_size);

#endif /* COURSE_SYSTEM_CODESET_H */
