#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "course.h"
#include "fileio.h"
#include "offering.h"
#include "query.h"
#include "student.h"

int main(void)
{
    AppState app;
    ValidationReport report;
    Student *student;
    Offering *k001;
    Offering *k005;
    Offering *k006;
    Offering *k013;
    Offering *k016;
    Offering conflict;
    Offering full;
    Student limited;
    char schedule[96];

    assert(app_init(&app) == 0);
    assert(fileio_load_all(&app, "data", &report) == 0);
    assert(report.rule1_conflicts == 3);
    assert(report.total_warnings == 3);

    assert(strcmp(query_weekday_name(WEEKDAY_MON), "星期一") == 0);
    assert(strcmp(query_weekday_name(WEEKDAY_SUN), "星期日") == 0);
    assert(strcmp(query_status_name(SEL_COMPLETED), "已完成") == 0);
    assert(strcmp(query_status_name(SEL_SELECTED), "已选上") == 0);
    assert(strcmp(query_status_name(SEL_WAITLISTED), "候补中") == 0);

    k001 = offering_list_find(app.offerings, "K001");
    k005 = offering_list_find(app.offerings, "K005");
    k006 = offering_list_find(app.offerings, "K006");
    k013 = offering_list_find(app.offerings, "K013");
    k016 = offering_list_find(app.offerings, "K016");
    student = student_table_find(&app.students, "2025210002");
    assert(k001 != NULL);
    assert(k005 != NULL);
    assert(k006 != NULL);
    assert(k013 != NULL);
    assert(k016 != NULL);
    assert(student != NULL);

    query_format_schedule(k001, schedule, sizeof(schedule));
    assert(strcmp(schedule, "星期一 第1-2节") == 0);

    assert(query_offering_is_recommendable(&app, student, k013) == 1);
    assert(query_offering_is_recommendable(&app, student, k016) == 1);
    assert(query_offering_is_recommendable(&app, student, k001) == 0);
    assert(query_offering_is_recommendable(&app, student, k005) == 0);
    assert(query_offering_is_recommendable(&app, student, k006) == 0);

    conflict = *k013;
    conflict.weekday = WEEKDAY_TUE;
    conflict.start_period = 1;
    conflict.end_period = 2;
    conflict.enrolled_count = 0;
    conflict.capacity = 100;
    assert(query_offering_is_recommendable(&app, student, &conflict) == 0);

    full = *k013;
    full.enrolled_count = full.capacity;
    assert(query_offering_is_recommendable(&app, student, &full) == 0);

    limited = *student;
    limited.current_credits = limited.max_credits;
    assert(query_offering_is_recommendable(&app, &limited, k013) == 0);

    app_destroy(&app);
    puts("PASS query_recommendation");
    puts("ALL QUERY TESTS PASSED");
    return 0;
}
