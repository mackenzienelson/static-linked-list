/*
 * pointerlib.c — singly linked list backed by a fixed node pool
 *
 * Author: Mackenzie Nelson
 *
 * Nodes are never malloc'd. Instead they come from NODE_LIST, a static pool
 * of MAX_NODE_LIST_SIZE nodes, each with a `used` flag:
 *
 *   create_node()  claims the first unused slot (returns NULL when full)
 *   destroy_node() marks a slot unused so it can be reused
 *
 * This is the same idea embedded systems use when dynamic allocation is not
 * allowed: memory use is fixed and known at compile time, and a "leak" shows
 * up as a slot that is marked used but is no longer reachable from any list.
 *
 * Inserting and removing use a pointer to the link being changed (either the
 * head pointer or some node's `next` field). That way index 0 is handled by
 * the same code as every other index instead of being a special case.
 */

#include "pointerlib.h"

/* The node pool. Every list node in the program lives here. */
list_node_t NODE_LIST[MAX_NODE_LIST_SIZE] = {0};

/* ── Basics ────────────────────────────────────────────────────────────── */

int swap_int_values(int *a, int *b)
{
    if (a == NULL || b == NULL) {
        return -1;
    }
    int temp = *a;
    *a = *b;
    *b = temp;
    return 0;
}

/* Claims the first free slot in the pool. Returns NULL if the pool is full. */
list_node_t *create_node(int data)
{
    for (int i = 0; i < MAX_NODE_LIST_SIZE; i++) {
        if (!NODE_LIST[i].used) {
            NODE_LIST[i].used = true;
            NODE_LIST[i].data = data;
            NODE_LIST[i].next = NULL;
            return &NODE_LIST[i];
        }
    }
    return NULL;
}

/* Returns a node to the pool. */
int destroy_node(list_node_t *node)
{
    if (node == NULL) {
        return -1;
    }
    node->used = false;
    node->data = 0;
    node->next = NULL;
    return 0;
}

int link_nodes(list_node_t *node1, list_node_t *node2)
{
    if (node1 == NULL) {
        return -1;
    }
    node1->next = node2;
    return 0;
}

/* ── Traversal ─────────────────────────────────────────────────────────── */

int list_length(list_node_t *head)
{
    int count = 0;
    for (list_node_t *node = head; node != NULL; node = node->next) {
        count++;
    }
    return count;
}

int append_new_node(list_node_t *head, int data)
{
    if (head == NULL) {
        return -1;
    }

    list_node_t *tail = head;
    while (tail->next != NULL) {
        tail = tail->next;
    }

    list_node_t *node = create_node(data);
    if (node == NULL) {
        return -1;
    }
    return link_nodes(tail, node);
}

/* Computes sum, min, max, and average in a single pass. Outputs are only
 * written when the whole call succeeds. */
int list_statistics(list_node_t *head, double *avg, int *min, int *max, int *sum)
{
    if (head == NULL || avg == NULL || min == NULL || max == NULL || sum == NULL) {
        return -1;
    }

    int total = 0;
    int lo = head->data;
    int hi = head->data;
    int count = 0;

    for (list_node_t *node = head; node != NULL; node = node->next) {
        if (node->data < lo) lo = node->data;
        if (node->data > hi) hi = node->data;
        total += node->data;
        count++;
    }

    *sum = total;
    *min = lo;
    *max = hi;
    *avg = (double)total / count;
    return 0;
}

list_node_t *list_find(list_node_t *head, int target)
{
    for (list_node_t *node = head; node != NULL; node = node->next) {
        if (node->data == target) {
            return node;
        }
    }
    return NULL;
}

list_node_t *list_get_index(list_node_t *head, int index)
{
    if (index < 0) {
        return NULL;
    }

    list_node_t *node = head;
    for (int i = 0; i < index && node != NULL; i++) {
        node = node->next;
    }
    return node; /* NULL if the list ran out first */
}

/* ── Insert / remove ───────────────────────────────────────────────────── */

/*
 * Returns the address of the link that points to position `index`: the head
 * pointer itself for index 0, otherwise the `next` field of node index-1.
 * Returns NULL if the list is shorter than `index`. Asking for the position
 * just past the last node is allowed, since that is where an append goes.
 */
static list_node_t **link_to_index(list_node_t **head, int index)
{
    list_node_t **link = head;
    for (int i = 0; i < index; i++) {
        if (*link == NULL) {
            return NULL;
        }
        link = &(*link)->next;
    }
    return link;
}

list_node_t *list_remove_index(list_node_t *head, int index)
{
    if (index < 0) {
        return head;
    }

    list_node_t **link = link_to_index(&head, index);
    if (link == NULL || *link == NULL) {
        return head; /* out of range: leave the list unchanged */
    }

    list_node_t *removed = *link;
    *link = removed->next; /* unlink; updates `head` itself when index == 0 */
    destroy_node(removed);
    return head;
}

int list_insert_index_hard(list_node_t **head, int index, int data)
{
    if (head == NULL || index < 0) {
        return -1;
    }

    /* Check the index before claiming a node, so a bad index costs nothing. */
    list_node_t **link = link_to_index(head, index);
    if (link == NULL) {
        return -1;
    }

    list_node_t *node = create_node(data);
    if (node == NULL) {
        return -1;
    }

    node->next = *link;
    *link = node; /* updates the caller's head pointer when index == 0 */
    return 0;
}

list_node_t *list_insert_index(list_node_t *head, int index, int data)
{
    if (list_insert_index_hard(&head, index, data) != 0) {
        return NULL;
    }
    return head;
}
