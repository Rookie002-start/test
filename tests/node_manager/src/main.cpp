#include <errno.h>
#include <string.h>

#include <new_framework/node.hpp>
#include <zephyr/ztest.h>

static char trace[32];
static size_t trace_length;
static char fail_init_node;
static char fail_start_node;

static void record(char phase, const nodeflow::Node &node) noexcept
{
	zassert_true(trace_length + 2 < sizeof(trace));
	trace[trace_length++] = phase;
	trace[trace_length++] = node.name[0];
	trace[trace_length] = '\0';
}

static int test_node_init(const nodeflow::Node &node) noexcept
{
	record('i', node);
	return node.name[0] == fail_init_node ? -EIO : 0;
}

static int test_node_start(const nodeflow::Node &node) noexcept
{
	record('s', node);
	return node.name[0] == fail_start_node ? -ETIMEDOUT : 0;
}

static void test_node_stop(const nodeflow::Node &node) noexcept
{
	record('x', node);
}

NEW_FRAMEWORK_NODE_DEFINE(c_late, 20, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(b_middle, 10, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(z_early, 2, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(a_middle, 10, test_node_init, test_node_start, test_node_stop);
NEW_FRAMEWORK_NODE_DEFINE(y_1_last, 65535, test_node_init, test_node_start, test_node_stop);

ZTEST(node_manager, test_order_rollback_and_retry)
{
	fail_init_node = 'z';
	zassert_equal(nodeflow::start_nodes(), -EIO);
	zassert_equal(strcmp(trace, "iz"), 0, "first init failure trace: %s", trace);

	/* The failing init and all later nodes are excluded from cleanup. */
	trace_length = 0;
	fail_init_node = 'b';
	zassert_equal(nodeflow::start_nodes(), -EIO);
	zassert_equal(strcmp(trace, "iziaibxaxz"), 0, "init failure trace: %s", trace);

	/* All initialized nodes are cleaned, including nodes never started. */
	trace_length = 0;
	fail_init_node = '\0';
	fail_start_node = 'a';
	zassert_equal(nodeflow::start_nodes(), -ETIMEDOUT);
	zassert_equal(strcmp(trace, "iziaibiciyszsaxyxcxbxaxz"), 0, "start failure trace: %s", trace);

	trace_length = 0;
	fail_start_node = '\0';
	zassert_ok(nodeflow::start_nodes());
	zassert_equal(strcmp(trace, "iziaibiciyszsasbscsy"), 0, "success trace: %s", trace);

	zassert_equal(nodeflow::start_nodes(), -EALREADY);
	zassert_equal(strcmp(trace, "iziaibiciyszsasbscsy"), 0, "duplicate start trace: %s", trace);
}

ZTEST_SUITE(node_manager, NULL, NULL, NULL, NULL, NULL);
