#include <errno.h>

#include <new_framework/node.hpp>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(new_framework_nodes);

extern "C" {
TYPE_SECTION_START_EXTERN(const nodeflow::Node, nodeflow_node);
TYPE_SECTION_END_EXTERN(const nodeflow::Node, nodeflow_node);
}

namespace nodeflow {
namespace {

constinit atomic_t startup_claimed{};

class StartupRollback {
public:
	StartupRollback() noexcept = default;
	StartupRollback(const StartupRollback &) = delete;
	StartupRollback &operator=(const StartupRollback &) = delete;

	~StartupRollback() noexcept
	{
		if (initialized_end_ == nullptr) {
			return;
		}
		while (initialized_end_ != TYPE_SECTION_START(nodeflow_node)) {
			const auto &node = *--initialized_end_;
			if (node.stop != nullptr) {
				node.stop(node);
			}
		}
		atomic_clear(&startup_claimed);
	}

	void initialized(const Node &node) noexcept { initialized_end_ = &node + 1; }
	void commit() noexcept { initialized_end_ = nullptr; }

private:
	const Node *initialized_end_ = TYPE_SECTION_START(nodeflow_node);
};

} // namespace

int start_nodes() noexcept
{
	if (!atomic_cas(&startup_claimed, 0, 1)) {
		return -EALREADY;
	}

	StartupRollback rollback;
	const auto *const begin = TYPE_SECTION_START(nodeflow_node);
	const auto *const end = TYPE_SECTION_END(nodeflow_node);
	for (auto *node = begin; node != end; ++node) {
		if (node->init != nullptr) {
			if (const int err = node->init(*node); err != 0) {
				LOG_ERR("Node %s init failed (%d)", node->name, err);
				return err;
			}
		}
		rollback.initialized(*node);
	}

	for (auto *node = begin; node != end; ++node) {
		if (node->start != nullptr) {
			if (const int err = node->start(*node); err != 0) {
				LOG_ERR("Node %s start failed (%d)", node->name, err);
				return err;
			}
		}
	}

	rollback.commit();
	return 0;
}

} // namespace nodeflow
