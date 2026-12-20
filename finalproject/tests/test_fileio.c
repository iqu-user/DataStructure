#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app.h"
#include "course.h"
#include "csv.h"
#include "fileio.h"
#include "offering.h"
#include "student.h"

#ifdef _WIN32
#include <direct.h>
#define TEST_MKDIR(path) _mkdir(path)
#define TEST_RMDIR(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define TEST_MKDIR(path) mkdir((path), 0777)
#define TEST_RMDIR(path) rmdir(path)
#endif

#define TEST_TMP_DIR "tests/_tmp_fileio"
#define PATH_BUFFER_SIZE 1024

static const char *const DATASET_FILES[] = {
    "config.txt",
    "students.csv",
    "courses.csv",
    "offerings.csv",
    "selections.csv",
    "waitlist.csv"
};

#define DATASET_FILE_COUNT ((int)(sizeof(DATASET_FILES) / sizeof(DATASET_FILES[0])))

typedef struct {
    int selections;
    int waitlisted;
} SelectionStats;

static void cleanup_test_dir(void)
{
    int i;

    for (i = 0; i < DATASET_FILE_COUNT; ++i) {
        char path[PATH_BUFFER_SIZE];
        snprintf(path, sizeof(path), "%s/%s", TEST_TMP_DIR, DATASET_FILES[i]);
        remove(path);
    }
    TEST_RMDIR(TEST_TMP_DIR);
}

static void prepare_test_dir(void)
{
    cleanup_test_dir();

    errno = 0;
    if (TEST_MKDIR(TEST_TMP_DIR) != 0 && errno != EEXIST) {
        fprintf(stderr, "无法创建测试临时目录 %s: %s\n", TEST_TMP_DIR, strerror(errno));
        exit(EXIT_FAILURE);
    }
}

static int files_equal(const char *left, const char *right)
{
    FILE *a = fopen(left, "rb");
    FILE *b = fopen(right, "rb");
    unsigned char buffer_a[4096];
    unsigned char buffer_b[4096];
    int equal = 1;

    if (a == NULL || b == NULL) {
        fprintf(stderr, "无法比较文件：%s 或 %s\n", left, right);
        if (a != NULL) {
            fclose(a);
        }
        if (b != NULL) {
            fclose(b);
        }
        return 0;
    }

    while (1) {
        size_t count_a = fread(buffer_a, 1, sizeof(buffer_a), a);
        size_t count_b = fread(buffer_b, 1, sizeof(buffer_b), b);

        if (count_a != count_b ||
            (count_a > 0 && memcmp(buffer_a, buffer_b, count_a) != 0)) {
            equal = 0;
            break;
        }
        if (count_a == 0) {
            break;
        }
    }

    fclose(a);
    fclose(b);
    return equal;
}

static void count_selection_visit(Student *student, void *context)
{
    SelectionStats *stats = (SelectionStats *)context;
    Selection *selection;

    for (selection = student->selections; selection != NULL; selection = selection->next) {
        ++stats->selections;
        if (selection->status == SEL_WAITLISTED) {
            ++stats->waitlisted;
        }
    }
}

static SelectionStats get_selection_stats(const AppState *app)
{
    SelectionStats stats;

    stats.selections = 0;
    stats.waitlisted = 0;
    student_table_for_each(&app->students, count_selection_visit, &stats);
    return stats;
}

static void assert_common_dataset(AppState *app, const ValidationReport *report)
{
    Student *student;
    Course *course;
    Offering *offering;
    SelectionStats stats;
    Selection *selection;
    int wait_nodes = 0;

    assert(app->students.size == 50);
    assert(app->courses.size == 14);
    assert(offering_list_count(app->offerings) == 29);
    assert(strcmp(app->current_term, "2026-2027-1") == 0);
    assert(app->next_selection_no == 406);
    assert(app->next_waitlist_no == 12);

    assert(report->rule1_conflicts == 12);
    assert(report->completed_set_mismatches == 0);
    assert(report->credit_mismatches == 0);
    assert(report->offering_count_mismatches == 0);
    assert(report->time_conflicts == 0);
    assert(report->waitlist_mismatches == 0);
    assert(report->total_warnings == 12);

    stats = get_selection_stats(app);
    assert(stats.selections == 405);
    assert(stats.waitlisted == 11);

    for (offering = app->offerings; offering != NULL; offering = offering->next) {
        if (offering->wait_queue != NULL) {
            wait_nodes += offering->wait_queue->count;
        }
    }
    assert(wait_nodes == 11);

    student = student_table_find(&app->students, "2024210001");
    assert(student != NULL);
    assert(student->earned_credits == 24);
    assert(student->current_credits == 10);
    assert(student->completed_courses.count == 8);
    assert(strcmp(student->completed_courses.codes[0], "C001") == 0);
    assert(strcmp(student->completed_courses.codes[7], "C007") == 0);

    course = course_table_find(&app->courses, "C004");
    assert(course != NULL);
    assert(course->credits == 4);
    assert(course->prerequisites.count == 1);
    assert(strcmp(course->prerequisites.codes[0], "C003") == 0);

    offering = offering_list_find(app->offerings, "K006");
    assert(offering != NULL);
    assert(offering->capacity == 10);
    assert(offering->enrolled_count == 10);
    assert(offering->wait_queue != NULL);
    assert(offering->wait_queue->count == 6);
    assert(offering->wait_queue->head != NULL);
    assert(strcmp(offering->wait_queue->head->queue_id, "H001") == 0);
    assert(strcmp(offering->wait_queue->head->selection->student->id,
                  "2025210002") == 0);
    assert(offering->wait_queue->head->selection->status == SEL_WAITLISTED);

    selection = student->selections;
    assert(selection != NULL);
    assert(strcmp(selection->record_id, "X0001") == 0);
    assert(selection->status == SEL_COMPLETED);
    assert(selection->grade == 62);
    assert(selection->earned_credits == 3);
}

static void test_csv_split(void)
{
    char output[256];
    char *fields[8];
    int count;

    count = csv_split("\xEF\xBB\xBF\"a,b\",c,,", output, sizeof(output), fields, 8);
    assert(count == 4);
    assert(strcmp(fields[0], "a,b") == 0);
    assert(strcmp(fields[1], "c") == 0);
    assert(strcmp(fields[2], "") == 0);
    assert(strcmp(fields[3], "") == 0);

    count = csv_split("a,\"b\"\"c\"\r\n", output, sizeof(output), fields, 8);
    assert(count == 2);
    assert(strcmp(fields[0], "a") == 0);
    assert(strcmp(fields[1], "b\"c") == 0);

    assert(csv_split("\r\n", output, sizeof(output), fields, 8) == 0);
    assert(csv_split("\"unterminated", output, sizeof(output), fields, 8) == -1);
    assert(csv_split("abcd", output, 3, fields, 8) == -1);

    puts("PASS csv_split");
}

static void test_load_dataset(void)
{
    AppState app;
    ValidationReport report;

    assert(app_init(&app) == 0);
    assert(fileio_load_all(&app, "data", &report) == 0);
    assert_common_dataset(&app, &report);
    app_destroy(&app);
    puts("PASS load_dataset");
}

static void test_roundtrip(void)
{
    AppState app;
    AppState reloaded;
    ValidationReport report;
    ValidationReport reloaded_report;
    int i;

    prepare_test_dir();

    assert(app_init(&app) == 0);
    assert(fileio_load_all(&app, "data", &report) == 0);
    assert_common_dataset(&app, &report);
    assert(fileio_save_all(&app, TEST_TMP_DIR) == 0);

    for (i = 0; i < DATASET_FILE_COUNT; ++i) {
        char original_path[PATH_BUFFER_SIZE];
        char saved_path[PATH_BUFFER_SIZE];

        snprintf(original_path, sizeof(original_path), "data/%s", DATASET_FILES[i]);
        snprintf(saved_path, sizeof(saved_path), "%s/%s", TEST_TMP_DIR, DATASET_FILES[i]);

        if (!files_equal(original_path, saved_path)) {
            fprintf(stderr, "ROUNDTRIP MISMATCH: %s\n", DATASET_FILES[i]);
            assert(0);
        }
    }

    app_destroy(&app);

    assert(app_init(&reloaded) == 0);
    assert(fileio_load_all(&reloaded, TEST_TMP_DIR, &reloaded_report) == 0);
    assert_common_dataset(&reloaded, &reloaded_report);
    app_destroy(&reloaded);

    cleanup_test_dir();
    puts("PASS roundtrip");
}

static void test_missing_directory(void)
{
    AppState app;
    ValidationReport report;

    assert(app_init(&app) == 0);
    assert(fileio_load_all(&app, "tests/_no_such_data_dir", &report) == -1);
    app_destroy(&app);
    puts("PASS missing_directory");
}

int main(void)
{
    test_csv_split();
    test_load_dataset();
    test_roundtrip();
    test_missing_directory();
    puts("ALL FILE IO TESTS PASSED");
    return 0;
}
