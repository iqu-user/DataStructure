#include "course.h"

#include <stdlib.h>
#include <string.h>

static size_t course_bucket_index(const char *code, int capacity)
{
    return (size_t)(hash_string(code) % (unsigned long)capacity);
}

static TableResult course_table_rehash(CourseTable *table, int new_capacity)
{
    Course **new_buckets;
    int i;

    if (new_capacity <= 0) {
        return TABLE_NOMEM;
    }

    new_buckets = calloc((size_t)new_capacity, sizeof(*new_buckets));
    if (new_buckets == NULL) {
        return TABLE_NOMEM;
    }

    for (i = 0; i < table->capacity; ++i) {
        Course *current = table->buckets[i];
        while (current != NULL) {
            Course *next = current->hash_next;
            size_t index = course_bucket_index(current->code, new_capacity);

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

TableResult course_table_init(CourseTable *table)
{
    if (table == NULL) {
        return TABLE_INVALID;
    }

    table->buckets = NULL;
    table->capacity = 0;
    table->size = 0;

    table->buckets = calloc((size_t)COURSE_TABLE_INITIAL_CAPACITY,
                            sizeof(*table->buckets));
    if (table->buckets == NULL) {
        return TABLE_NOMEM;
    }

    table->capacity = COURSE_TABLE_INITIAL_CAPACITY;
    return TABLE_OK;
}

void course_table_destroy(CourseTable *table)
{
    int i;

    if (table == NULL) {
        return;
    }

    if (table->buckets != NULL) {
        for (i = 0; i < table->capacity; ++i) {
            Course *current = table->buckets[i];
            while (current != NULL) {
                Course *next = current->hash_next;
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

Course *course_table_find(const CourseTable *table, const char *code)
{
    Course *current;
    size_t index;

    if (table == NULL || table->buckets == NULL || table->capacity <= 0 ||
        code == NULL || code[0] == '\0') {
        return NULL;
    }

    index = course_bucket_index(code, table->capacity);
    for (current = table->buckets[index]; current != NULL; current = current->hash_next) {
        if (strcmp(current->code, code) == 0) {
            return current;
        }
    }
    return NULL;
}

TableResult course_table_insert(CourseTable *table, Course *course)
{
    size_t index;

    if (table == NULL || table->buckets == NULL || table->capacity <= 0 ||
        course == NULL || course->code[0] == '\0') {
        return TABLE_INVALID;
    }

    if (course_table_find(table, course->code) != NULL) {
        return TABLE_DUPLICATE;
    }

    if ((double)(table->size + 1) / (double)table->capacity > HASH_LOAD_FACTOR) {
        int next_capacity = hash_next_capacity(table->capacity);
        TableResult result = course_table_rehash(table, next_capacity);
        if (result != TABLE_OK) {
            return result;
        }
    }

    index = course_bucket_index(course->code, table->capacity);
    course->hash_next = table->buckets[index];
    table->buckets[index] = course;
    ++table->size;
    return TABLE_OK;
}

Course *course_table_remove(CourseTable *table, const char *code)
{
    Course **link;
    size_t index;

    if (table == NULL || table->buckets == NULL || table->capacity <= 0 ||
        code == NULL || code[0] == '\0') {
        return NULL;
    }

    index = course_bucket_index(code, table->capacity);
    link = &table->buckets[index];

    while (*link != NULL) {
        Course *current = *link;
        if (strcmp(current->code, code) == 0) {
            *link = current->hash_next;
            current->hash_next = NULL;
            --table->size;
            return current;
        }
        link = &current->hash_next;
    }
    return NULL;
}

void course_table_for_each(const CourseTable *table,
                           void (*visit)(Course *, void *),
                           void *context)
{
    int i;

    if (table == NULL || table->buckets == NULL || visit == NULL) {
        return;
    }

    for (i = 0; i < table->capacity; ++i) {
        Course *current = table->buckets[i];
        while (current != NULL) {
            visit(current, context);
            current = current->hash_next;
        }
    }
}
