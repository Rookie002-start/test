#include <stddef.h>

#include <new_framework/node.h>
#include <zephyr/sys/printk.h>

static int startup_diagnostics(const struct new_framework_node *node)
{
	(void)node;
	printk("NewFrameWork startup diagnostics enabled\n");
	return 0;
}

NEW_FRAMEWORK_NODE_DEFINE(startup_diagnostics, 100, NULL, startup_diagnostics, NULL);
