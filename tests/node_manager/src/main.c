#include <errno.h>
#include <string.h>

#include <new_framework/node.h>
#include <zephyr/ztest.h>

static char trace[32];
static size_t trace_length;
static char fail_init_node;
static char fail_start_node;

static void record(char phase, const struct new_framework_node *node)
{
	zassert_true(trace_length + 2 < sizeof(trace));
	trace[trace_length++] = phase;
	trace[trace_length++] = node->name[0];
	trace[trace_length] = '\0';
}

static int test_node_init(const struct new_framework_node *node)
{
	record('i', node);
	return node->name[0] == fail_init_node ? -EIO : 0;
}

static int test_node_start(const struct new_framework_node *node)
{
	record('s', node);
	return node->name[0] == fail_start_node ? -ETIMEDOUT : 0;
}

static void test_node_stop(const struct new_framework_node *node)
{
	record('x', node);
}

NEW_FRAMEWORK_NODE_DEFINE(c_late, 20, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(b_middle, 10, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(z_early, 2, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(a_middle, 10, test_node_init, test_node_start, test_node_stop);

ZTEST(node_manager, test_order_rollback_and_retry)
{
	/* The failing init and all later nodes are excluded from cleanup. */
	fail_init_node = 'b';
	zassert_equal(new_framework_nodes_start(), -EIO);
	zassert_equal(strcmp(trace, "iziaibxaxz"), 0, "init failure trace: %s", trace);

	/* All initialized nodes are cleaned, including nodes never started. */
	trace_length = 0;
	fail_init_node = '\0';
	fail_start_node = 'a';
	zassert_equal(new_framework_nodes_start(), -ETIMEDOUT);
	zassert_equal(strcmp(trace, "iziaibicszsaxcxbxaxz"), 0, "start failure trace: %s", trace);

	trace_length = 0;
	fail_start_node = '\0';
	zassert_ok(new_framework_nodes_start());
	zassert_equal(strcmp(trace, "iziaibicszsasbsc"), 0, "success trace: %s", trace);

	zassert_equal(new_framework_nodes_start(), -EALREADY);
	zassert_equal(strcmp(trace, "iziaibicszsasbsc"), 0, "duplicate start trace: %s", trace);
}

ZTEST_SUITE(node_manager, NULL, NULL, NULL, NULL, NULL);
