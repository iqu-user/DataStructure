#include "selection.h"

#include <stdlib.h>

int selection_list_append(Student *student, Selection *selection)
{
    Selection *current;

    if (student == NULL || selection == NULL) {
        return -1;
    }

    selection->next = NULL;

    if (student->selections == NULL) {
        student->selections = selection;
        return 0;
    }

    current = student->selections;
    while (current->next != NULL) {
        current = current->next;
    }
    current->next = selection;
    return 0;
}

int selection_list_remove(Student *student, Selection *selection)
{
    Selection **link;

    if (student == NULL || selection == NULL) {
        return -1;
    }

    link = &student->selections;
    while (*link != NULL) {
        if (*link == selection) {
            *link = selection->next;
            selection->next = NULL;
            return 0;
        }
        link = &(*link)->next;
    }
    return -1;
}

void selection_list_destroy(Selection *head)
{
    while (head != NULL) {
        Selection *next = head->next;
        free(head);
        head = next;
    }
}

Selection *selection_find_by_offering(const Student *student, const Offering *offering)
{
    Selection *current;

    if (student == NULL || offering == NULL) {
        return NULL;
    }

    for (current = student->selections; current != NULL; current = current->next) {
        if (current->offering == offering) {
            return current;
        }
    }
    return NULL;
}

Selection *selection_find_by_offering_status(const Student *student,
                                             const Offering *offering,
                                             SelectionStatus status)
{
    Selection *current;

    if (student == NULL || offering == NULL) {
        return NULL;
    }

    for (current = student->selections; current != NULL; current = current->next) {
        if (current->offering == offering && current->status == status) {
            return current;
        }
    }
    return NULL;
}
