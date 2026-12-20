#ifndef COURSE_SYSTEM_SELECTION_H
#define COURSE_SYSTEM_SELECTION_H

#include "types.h"

int selection_list_append(Student *student, Selection *selection);
int selection_list_remove(Student *student, Selection *selection);
void selection_list_destroy(Selection *head);

Selection *selection_find_by_offering(const Student *student, const Offering *offering);
Selection *selection_find_by_offering_status(const Student *student,
                                             const Offering *offering,
                                             SelectionStatus status);

#endif /* COURSE_SYSTEM_SELECTION_H */
