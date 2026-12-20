#include "offering.h"

#include <stdlib.h>
#include <string.h>

#include "waitlist.h"

Offering *offering_list_find(const Offering *head, const char *id)
{
    const Offering *current;

    if (id == NULL || id[0] == '\0') {
        return NULL;
    }

    for (current = head; current != NULL; current = current->next) {
        if (strcmp(current->id, id) == 0) {
            return (Offering *)current;
        }
    }
    return NULL;
}

Offering *offering_list_remove(Offering **head, const char *id)
{
    Offering **link;

    if (head == NULL || id == NULL || id[0] == '\0') {
        return NULL;
    }

    link = head;
    while (*link != NULL) {
        Offering *current = *link;
        if (strcmp(current->id, id) == 0) {
            *link = current->next;
            current->next = NULL;
            return current;
        }
        link = &current->next;
    }
    return NULL;
}

int offering_list_append(Offering **head, Offering *offering)
{
    Offering *current;

    if (head == NULL || offering == NULL) {
        return -1;
    }

    offering->next = NULL;

    if (*head == NULL) {
        *head = offering;
        return 0;
    }

    current = *head;
    while (current->next != NULL) {
        current = current->next;
    }
    current->next = offering;
    return 0;
}

int offering_list_count(const Offering *head)
{
    int count = 0;
    const Offering *current;

    for (current = head; current != NULL; current = current->next) {
        ++count;
    }
    return count;
}

void offering_list_destroy(Offering *head)
{
    while (head != NULL) {
        Offering *next = head->next;
        wait_queue_destroy(head->wait_queue);
        free(head);
        head = next;
    }
}
