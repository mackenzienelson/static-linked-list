# Static Linked List

A singly linked list in C that never calls `malloc`. Every node comes from a fixed-size **static node pool**, the same approach embedded and real-time systems use when dynamic allocation isn't allowed. Passes **46/46** of the course tests (all 13 functions) and runs clean under Valgrind.

## How It Works

```
NODE_LIST (pool of 25 nodes)
 ┌────────┬────────┬────────┬────────┬─────┐
 │ used:1 │ used:0 │ used:1 │ used:1 │ ... │
 │ data:1 │        │ data:3 │ data:5 │     │
 └───┬────┴────────┴───▲─┬──┴───▲────┴─────┘
     └─────────────────┘ └──────┘
 list: 1 → 3 → 5 → NULL
```

- `create_node()` claims the first unused slot and returns NULL when the pool is full.
- `destroy_node()` marks the slot unused so it can be reused.

Memory use is fixed and known at compile time, so running out of memory just means the pool is full, and there's no heap to fragment. In this design, a leak looks like a slot that's marked used but can't be reached from any list, which is why every failure path is careful to give back any node it already claimed.

## Pointer-to-Pointer Insert and Remove

The usual way to insert or remove a node needs a special case for the head, because changing the first node means the caller's `head` pointer has to change too. Instead, this implementation works with a **pointer to the link being changed**, which is either the head pointer itself or some node's `next` field:

```c
list_node_t **link = &head;          // the link that points at position 0
for (int i = 0; i < index; i++)
    link = &(*link)->next;           // the link that points at position i+1

node->next = *link;                  // insert: splice in
*link = node;                        // ...and if index == 0, head changes too
```

Since `link` can point at `head`, index 0 runs through the exact same code as every other index. One helper (`link_to_index`) handles insert, remove, and the "hard" insert that updates the caller's head through a `list_node_t **`.

## API

| Function | Description |
|---|---|
| `create_node(data)` / `destroy_node(node)` | Claim or release a pool slot |
| `link_nodes(a, b)` | Set `a->next = b` |
| `append_new_node(head, data)` | Add a node to the end |
| `list_length(head)` | Count the nodes |
| `list_statistics(head, &avg, &min, &max, &sum)` | Computes all four in one pass |
| `list_find(head, target)` | First node whose data equals `target` |
| `list_get_index(head, i)` | Node at position `i` |
| `list_insert_index(head, i, data)` | Insert at `i`; returns the new head, or NULL if `i` is out of range |
| `list_insert_index_hard(&head, i, data)` | Same, but updates `head` in place and returns 0 or -1 |
| `list_remove_index(head, i)` | Remove at `i` and return the node to the pool; returns the new head |
| `swap_int_values(&a, &b)` | Swap two ints through pointers |

Full documentation with examples is in `pointerlib.h`.

## Testing

```bash
make check      # builds and runs the test driver (426 checks across 13 functions)
make valgrind   # the same tests under Valgrind
```

## Key Files

| File | Description |
|---|---|
| `pointerlib.c` | Implementation (this project) |
| `pointerlib.h` | API, node struct, and pool size (provided by the course) |
| `driver.c` | Test driver (provided by the course) |

## Acknowledgments

Built for CMPSC 311 (Systems Programming) at Penn State. The header and test driver were provided by the course.
