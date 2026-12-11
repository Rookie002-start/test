#ifndef NODEFLOW_NODE_HPP_
#define NODEFLOW_NODE_HPP_

#include <stdint.h>
#include <zephyr/sys/iterable_sections.h>

namespace nodeflow {

struct Node {
	using Callback = int (*)(const Node &) noexcept;
	using Stop = void (*)(const Node &) noexcept;

	const char *name;
	Callback init;
	Callback start;
	Stop stop;
};

/* Run from thread context. Init all nodes, then start them in the same order.
 * Missing callbacks are no-ops. Init and start return zero or a negative errno.
 * A failed callback cleans its own partial work. On failure the manager stops
 * every initialized node in reverse order, including nodes that never started.
 * Start can be retried after rollback. An active or completed run returns -EALREADY.
 */
[[nodiscard]] int start_nodes() noexcept;

namespace detail {

consteval bool valid_node_order(const char *text)
{
	if (*text == '\0' || (*text == '0' && text[1] != '\0')) {
		return false;
	}
	unsigned int value = 0;
	for (; *text != '\0'; ++text) {
		if (*text < '0' || *text > '9') {
			return false;
		}
		value = value * 10 + (*text - '0');
		if (value > UINT16_MAX) {
			return false;
		}
	}
	return true;
}

} // namespace detail
} // namespace nodeflow

/* Use unique IDs and decimal orders from 0 to 65535. Equal orders sort by ID. */
#define NEW_FRAMEWORK_NODE_DEFINE(id, order, init_fn, start_fn, stop_fn)                         \
	static_assert(::nodeflow::detail::valid_node_order(STRINGIFY(order)),                   \
		      "Node order must be a decimal integer without leading zeroes (0..65535)"); \
	extern "C" {                                                                             \
	extern constexpr Z_DECL_ALIGN(::nodeflow::Node) nodeflow_node_##id                     \
		__attribute__((section("._nodeflow_node.static.p_" STRINGIFY(order) "_" #id))) \
		__used __noasan = {#id, (init_fn), (start_fn), (stop_fn)};                      \
	}

#endif /* NODEFLOW_NODE_HPP_ */
