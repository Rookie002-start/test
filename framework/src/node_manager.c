#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include <new_framework/node.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(new_framework_nodes);

static atomic_t startup_claimed;

static bool precedes(const struct new_framework_node *a, const struct new_framework_node *b,
		     bool reverse)
{
	if (a->order != b->order) {
		return reverse ? a->order > b->order : a->order < b->order;
	}

	int name_order = strcmp(a->name, b->name);

	return reverse ? name_order > 0 : name_order < 0;
}

/* Find the adjacent node without copying or modifying linker descriptors. */
static const struct new_framework_node *next_node(const struct new_framework_node *current,
						  bool reverse)
{
	const struct new_framework_node *next = NULL;

	TYPE_SECTION_FOREACH(const struct new_framework_node, new_framework_node, node) {
		if (current != NULL && !precedes(current, node, reverse)) {
			continue;
		}
		if (next == NULL || precedes(node, next, reverse)) {
			next = node;
		}
	}

	return next;
}

int new_framework_nodes_start(void)
{
	const struct new_framework_node *last_initialized = NULL;
	const struct new_framework_node *node;
	int err;

	if (!atomic_cas(&startup_claimed, 0, 1)) {
		return -EALREADY;
	}

	for (node = next_node(NULL, false); node != NULL; node = next_node(node, false)) {
		if (node->init != NULL) {
			err = node->init(node);
			if (err != 0) {
				LOG_ERR("Node %s init failed (%d)", node->name, err);
				goto rollback;
			}
		}
		last_initialized = node;
	}

	for (node = next_node(NULL, false); node != NULL; node = next_node(node, false)) {
		if (node->start != NULL) {
			err = node->start(node);
			if (err != 0) {
				LOG_ERR("Node %s start failed (%d)", node->name, err);
				goto rollback;
			}
		}
	}

	return 0;

rollback:
	for (node = last_initialized; node != NULL; node = next_node(node, true)) {
		if (node->stop != NULL) {
			node->stop(node);
		}
	}
	atomic_clear(&startup_claimed);
	return err;
}
