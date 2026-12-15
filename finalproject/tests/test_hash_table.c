#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "course.h"
#include "hash_util.h"
#include "student.h"
#include "types.h"

#define STUDENT_TEST_COUNT 300
#define COURSE_TEST_COUNT  80

static void fail(const char *message)
{
    fprintf(stderr, "TEST FAILURE: %s\n", message);
    exit(EXIT_FAILURE);
}

static void *xcalloc(size_t count, size_t size)
{
    void *memory = calloc(count, size);
    if (memory == NULL) {
        fail("out of memory");
    }
    return memory;
}

static Student *make_student(int n)
{
    Student *student = xcalloc(1, sizeof(*student));
    snprintf(student->id, sizeof(student->id), "2024%06d", n);
    snprintf(student->name, sizeof(student->name), "Student%d", n);
    return student;
}

static Course *make_course(int n)
{
    Course *course = xcalloc(1, sizeof(*course));
    snprintf(course->code, sizeof(course->code), "C%03d", n);
    snprintf(course->name, sizeof(course->name), "Course%d", n);
    course->credits = 3;
    return course;
}

static void test_hash_util(void)
{
    assert(hash_string(NULL) == 0UL);
    assert(hash_string("2024210001") != 0UL);
    assert(hash_string("C001") == hash_string("C001"));
    assert(hash_next_capacity(23) == 47);
    assert(hash_next_capacity(97) == 197);
    assert(hash_next_capacity(1646237) == 0);
    puts("PASS hash_util");
}

static void test_invalid_arguments(void)
{
    StudentTable students = {0};
    CourseTable courses = {0};
    Student *student = make_student(9999);
    Course *course = make_course(999);

    assert(student_table_init(NULL) == TABLE_INVALID);
    assert(course_table_init(NULL) == TABLE_INVALID);
    assert(student_table_insert(&students, student) == TABLE_INVALID);
    assert(course_table_insert(&courses, course) == TABLE_INVALID);
    assert(student_table_find(&students, student->id) == NULL);
    assert(course_table_find(&courses, course->code) == NULL);
    assert(student_table_remove(&students, student->id) == NULL);
    assert(course_table_remove(&courses, course->code) == NULL);

    free(student);
    free(course);
    puts("PASS invalid_arguments");
}

static void test_student_table(void)
{
    StudentTable table;
    Student *students[STUDENT_TEST_COUNT] = {0};
    int i;
    int removed = 0;

    assert(student_table_init(&table) == TABLE_OK);
    assert(table.capacity == STUDENT_TABLE_INITIAL_CAPACITY);
    assert(table.size == 0);

    for (i = 0; i < STUDENT_TEST_COUNT; ++i) {
        students[i] = make_student(i);
        assert(student_table_insert(&table, students[i]) == TABLE_OK);
        assert(table.size == i + 1);
    }

    assert(table.capacity > STUDENT_TABLE_INITIAL_CAPACITY);

    for (i = 0; i < STUDENT_TEST_COUNT; ++i) {
        assert(student_table_find(&table, students[i]->id) == students[i]);
    }

    {
        Student *duplicate = make_student(7);
        assert(student_table_insert(&table, duplicate) == TABLE_DUPLICATE);
        assert(table.size == STUDENT_TEST_COUNT);
        free(duplicate);
    }

    for (i = 0; i < STUDENT_TEST_COUNT; i += 3) {
        Student *removed_student = student_table_remove(&table, students[i]->id);
        assert(removed_student == students[i]);
        assert(removed_student->hash_next == NULL);
        assert(student_table_find(&table, students[i]->id) == NULL);
        free(removed_student);
        students[i] = NULL;
        ++removed;
        assert(table.size == STUDENT_TEST_COUNT - removed);
    }

    assert(student_table_find(&table, "9999999999") == NULL);
    assert(student_table_remove(&table, "9999999999") == NULL);

    for (i = 0; i < STUDENT_TEST_COUNT; i += 3) {
        students[i] = make_student(i);
        assert(student_table_insert(&table, students[i]) == TABLE_OK);
    }

    assert(table.size == STUDENT_TEST_COUNT);
    for (i = 0; i < STUDENT_TEST_COUNT; ++i) {
        assert(student_table_find(&table, students[i]->id) == students[i]);
    }

    printf("student table: %d records, final capacity %d\n", table.size, table.capacity);
    student_table_destroy(&table);
    assert(table.buckets == NULL);
    assert(table.capacity == 0);
    assert(table.size == 0);
    student_table_destroy(&table);
    puts("PASS student_table");
}

static void test_course_table(void)
{
    CourseTable table;
    Course *courses[COURSE_TEST_COUNT] = {0};
    int i;
    int removed = 0;

    assert(course_table_init(&table) == TABLE_OK);
    assert(table.capacity == COURSE_TABLE_INITIAL_CAPACITY);
    assert(table.size == 0);

    for (i = 0; i < COURSE_TEST_COUNT; ++i) {
        courses[i] = make_course(i + 1);
        assert(course_table_insert(&table, courses[i]) == TABLE_OK);
        assert(table.size == i + 1);
    }

    assert(table.capacity > COURSE_TABLE_INITIAL_CAPACITY);

    for (i = 0; i < COURSE_TEST_COUNT; ++i) {
        assert(course_table_find(&table, courses[i]->code) == courses[i]);
    }

    {
        Course *duplicate = make_course(1);
        assert(course_table_insert(&table, duplicate) == TABLE_DUPLICATE);
        assert(table.size == COURSE_TEST_COUNT);
        free(duplicate);
    }

    for (i = 0; i < COURSE_TEST_COUNT; i += 2) {
        Course *removed_course = course_table_remove(&table, courses[i]->code);
        assert(removed_course == courses[i]);
        assert(removed_course->hash_next == NULL);
        assert(course_table_find(&table, courses[i]->code) == NULL);
        free(removed_course);
        courses[i] = NULL;
        ++removed;
        assert(table.size == COURSE_TEST_COUNT - removed);
    }

    assert(course_table_find(&table, "C999") == NULL);
    assert(course_table_remove(&table, "C999") == NULL);

    for (i = 0; i < COURSE_TEST_COUNT; i += 2) {
        courses[i] = make_course(i + 1);
        assert(course_table_insert(&table, courses[i]) == TABLE_OK);
    }

    assert(table.size == COURSE_TEST_COUNT);
    for (i = 0; i < COURSE_TEST_COUNT; ++i) {
        assert(course_table_find(&table, courses[i]->code) == courses[i]);
    }

    printf("course table: %d records, final capacity %d\n", table.size, table.capacity);
    course_table_destroy(&table);
    assert(table.buckets == NULL);
    assert(table.capacity == 0);
    assert(table.size == 0);
    course_table_destroy(&table);
    puts("PASS course_table");
}

int main(void)
{
    test_hash_util();
    test_invalid_arguments();
    test_student_table();
    test_course_table();
    puts("ALL HASH TABLE TESTS PASSED");
    return 0;
}
