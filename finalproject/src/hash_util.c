#include "hash_util.h"

#include <stddef.h>

/*
 * 递增的素数桶容量表。
 * 初始容量：学生表 97，课程表 23；扩容时取当前容量的下一个素数。
 * 这组数均经过素数校验。
 */
static const int HASH_PRIME_CAPACITIES[] = {
    23, 47, 97, 197, 397, 797, 1597, 3203, 6421,
    12853, 25717, 51437, 102877, 205759, 411527,
    823117, 1646237
};

unsigned long hash_string(const char *text)
{
    unsigned long hash = 5381UL;

    if (text == NULL) {
        return 0UL;
    }

    /* djb2: h = h * 33 + c */
    while (*text != '\0') {
        hash = ((hash << 5) + hash) + (unsigned long)(unsigned char)*text;
        ++text;
    }
    return hash;
}

int hash_next_capacity(int current_capacity)
{
    size_t i;
    size_t count = sizeof(HASH_PRIME_CAPACITIES) / sizeof(HASH_PRIME_CAPACITIES[0]);

    for (i = 0; i < count; ++i) {
        if (HASH_PRIME_CAPACITIES[i] > current_capacity) {
            return HASH_PRIME_CAPACITIES[i];
        }
    }
    return 0;
}
