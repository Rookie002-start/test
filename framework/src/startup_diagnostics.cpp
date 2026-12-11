#include <new_framework/node.hpp>
#include <zephyr/sys/printk.h>

static int startup_diagnostics(const nodeflow::Node &) noexcept
{
	printk("NewFrameWork startup diagnostics enabled\n");
	return 0;
}

NEW_FRAMEWORK_NODE_DEFINE(startup_diagnostics, 100, nullptr, startup_diagnostics, nullptr);
