#ifndef NEW_FRAMEWORK_NODE_H_
#define NEW_FRAMEWORK_NODE_H_

#include <stdint.h>
#include <zephyr/sys/iterable_sections.h>

struct new_framework_node {
	const char *name;
	uint16_t order;
	int (*init)(const struct new_framework_node *node);
	int (*start)(const struct new_framework_node *node);
	void (*stop)(const struct new_framework_node *node);
};

/* IDs must be unique. Lower orders run first; ties are resolved by ID. */
#define NEW_FRAMEWORK_NODE_DEFINE(id, startup_order, init_fn, start_fn, stop_fn) \
	const STRUCT_SECTION_ITERABLE(new_framework_node, new_framework_node_##id) = { \
		.name = #id, \
		.order = (startup_order), \
		.init = (init_fn), \
		.start = (start_fn), \
		.stop = (stop_fn), \
	}

/*
 * Run from thread context. Initialize all nodes, then start them in the same order.
 * A missing callback is a no-op. Init and start return 0 or a negative errno.
 * On error, stop every successfully initialized node in reverse order. Stop must
 * handle both initialized and started nodes. A failing callback must undo its own
 * partial work; if start fails, stop still releases the initialized resources.
 * A failed attempt can be retried. Return -EALREADY during or after a successful run.
 */
int new_framework_nodes_start(void);

#endif /* NEW_FRAMEWORK_NODE_H_ */
