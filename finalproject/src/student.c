#include "student.h"

#include <stdlib.h>
#include <string.h>

static size_t student_bucket_index(const char *id, int capacity)
{
    return (size_t)(hash_string(id) % (unsigned long)capacity);
}

/*
 * 重新分配桶数组，并把现有节点按新容量重新挂链。
 * 只移动桶数组，不移动 Student 节点本身，所以外部持有的 Student * 仍然有效。
 */
static TableResult student_table_rehash(StudentTable *table, int new_capacity)
{
    Student **new_buckets;
    int i;

    if (new_capacity <= 0) {
        return TABLE_NOMEM;
    }

    new_buckets = calloc((size_t)new_capacity, sizeof(*new_buckets));
    if (new_buckets == NULL) {
        return TABLE_NOMEM;
    }

    for (i = 0; i < table->capacity; ++i) {
        Student *current = table->buckets[i];
        while (current != NULL) {
            Student *next = current->hash_next;
            size_t index = student_bucket_index(current->id, new_capacity);

            current->hash_next = new_buckets[index];
            new_buckets[index] = current;
            current = next;
        }
    }

    free(table->buckets);
    table->buckets = new_buckets;
    table->capacity = new_capacity;
    return TABLE_OK;
}

TableResult student_table_init(StudentTable *table)
{
    if (table == NULL) {
        return TABLE_INVALID;
    }

    table->buckets = NULL;
    table->capacity = 0;
    table->size = 0;

    table->buckets = calloc((size_t)STUDENT_TABLE_INITIAL_CAPACITY,
                            sizeof(*table->buckets));
    if (table->buckets == NULL) {
        return TABLE_NOMEM;
    }

    table->capacity = STUDENT_TABLE_INITIAL_CAPACITY;
    return TABLE_OK;
}

void student_table_destroy(StudentTable *table)
{
    int i;

    if (table == NULL) {
        return;
    }

    if (table->buckets != NULL) {
        for (i = 0; i < table->capacity; ++i) {
            Student *current = table->buckets[i];
            while (current != NULL) {
                Student *next = current->hash_next;
                free(current);
                current = next;
            }
        }
        free(table->buckets);
    }

    table->buckets = NULL;
    table->capacity = 0;
    table->size = 0;
}

Student *student_table_find(const StudentTable *table, const char *id)
{
    Student *current;
    size_t index;

    if (table == NULL || table->buckets == NULL || table->capacity <= 0 ||
        id == NULL || id[0] == '\0') {
        return NULL;
    }

    index = student_bucket_index(id, table->capacity);
    for (current = table->buckets[index]; current != NULL; current = current->hash_next) {
        if (strcmp(current->id, id) == 0) {
            return current;
        }
    }
    return NULL;
}

TableResult student_table_insert(StudentTable *table, Student *student)
{
    size_t index;

    if (table == NULL || table->buckets == NULL || table->capacity <= 0 ||
        student == NULL || student->id[0] == '\0') {
        return TABLE_INVALID;
    }

    /* 重复主键不允许插入，失败时调用者仍然拥有 student。 */
    if (student_table_find(table, student->id) != NULL) {
        return TABLE_DUPLICATE;
    }

    /* 插入前检查装载因子，避免插入后超过阈值。 */
    if ((double)(table->size + 1) / (double)table->capacity > HASH_LOAD_FACTOR) {
        int next_capacity = hash_next_capacity(table->capacity);
        TableResult result = student_table_rehash(table, next_capacity);
        if (result != TABLE_OK) {
            return result;
        }
    }

    index = student_bucket_index(student->id, table->capacity);
    student->hash_next = table->buckets[index];
    table->buckets[index] = student;
    ++table->size;
    return TABLE_OK;
}

Student *student_table_remove(StudentTable *table, const char *id)
{
    Student **link;
    size_t index;

    if (table == NULL || table->buckets == NULL || table->capacity <= 0 ||
        id == NULL || id[0] == '\0') {
        return NULL;
    }

    index = student_bucket_index(id, table->capacity);
    link = &table->buckets[index];

    while (*link != NULL) {
        Student *current = *link;
        if (strcmp(current->id, id) == 0) {
            *link = current->hash_next;
            current->hash_next = NULL;
            --table->size;
            return current;
        }
        link = &current->hash_next;
    }
    return NULL;
}

void student_table_for_each(const StudentTable *table,
                            void (*visit)(Student *, void *),
                            void *context)
{
    int i;

    if (table == NULL || table->buckets == NULL || visit == NULL) {
        return;
    }

    for (i = 0; i < table->capacity; ++i) {
        Student *current = table->buckets[i];
        while (current != NULL) {
            visit(current, context);
            current = current->hash_next;
        }
    }
}
