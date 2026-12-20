#include "codeset.h"

#include <string.h>

void codeset_clear(CodeSet *set)
{
    if (set != NULL) {
        set->count = 0;
    }
}

int codeset_contains(const CodeSet *set, const char *code)
{
    int i;

    if (set == NULL || code == NULL) {
        return 0;
    }

    for (i = 0; i < set->count; ++i) {
        if (strcmp(set->codes[i], code) == 0) {
            return 1;
        }
    }
    return 0;
}

int codeset_add(CodeSet *set, const char *code)
{
    size_t length;

    if (set == NULL || code == NULL || code[0] == '\0') {
        return -1;
    }

    length = strlen(code);
    if (length >= COURSE_CODE_LEN) {
        return -1;
    }

    if (codeset_contains(set, code)) {
        return 0;
    }

    if (set->count >= MAX_CODE_SET) {
        return -1;
    }

    memcpy(set->codes[set->count], code, length + 1);
    ++set->count;
    return 0;
}

int codeset_equal(const CodeSet *a, const CodeSet *b)
{
    int i;

    if (a == NULL || b == NULL || a->count != b->count) {
        return 0;
    }

    for (i = 0; i < a->count; ++i) {
        if (!codeset_contains(b, a->codes[i])) {
            return 0;
        }
    }
    return 1;
}

int codeset_to_string(const CodeSet *set, char *buffer, size_t buffer_size)
{
    size_t used = 0;
    int i;

    if (set == NULL || buffer == NULL || buffer_size == 0) {
        return -1;
    }

    buffer[0] = '\0';

    for (i = 0; i < set->count; ++i) {
        size_t length = strlen(set->codes[i]);
        size_t needed = length + (i > 0 ? 1 : 0);

        if (used + needed + 1 > buffer_size) {
            return -1;
        }

        if (i > 0) {
            buffer[used++] = ';';
        }
        memcpy(buffer + used, set->codes[i], length);
        used += length;
    }

    buffer[used] = '\0';
    return 0;
}
