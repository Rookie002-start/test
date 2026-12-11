#include <inttypes.h>

#include <new_framework/node.h>
#include <new_framework/periodic.h>
#include <new_framework/sample.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

K_THREAD_STACK_DEFINE(sampler_stack, 1536);
K_SEM_DEFINE(sampler_stop, 0, 1);

static struct k_thread sampler_thread;
static struct new_framework_periodic sampler_schedule;
static bool sampler_started;

static uint32_t sequence;

static int publish_sample(void)
{
	const struct new_framework_sample sample = {
		.temperature_millicelsius = 25000,
		.sequence = ++sequence,
		.sampled_at_ms = k_uptime_get(),
	};

	return new_framework_sample_publish(&sample);
}

static void sampler_run(void *unused1, void *unused2, void *unused3)
{
	k_timeout_t deadline = K_NO_WAIT;
	uint64_t reported_misses = 0;
	bool stall_injected = false;

	ARG_UNUSED(unused1);
	ARG_UNUSED(unused2);
	ARG_UNUSED(unused3);

	while (k_sem_take(&sampler_stop, deadline) != 0) {
		if (sampler_schedule.missed_releases != reported_misses) {
			printk("Sampler overrun: skipped=%" PRIu64 ", total=%" PRIu64
			       ", resumed_at=%" PRId64 " ms\n",
			       sampler_schedule.missed_releases - reported_misses,
			       sampler_schedule.missed_releases, k_uptime_get());
			reported_misses = sampler_schedule.missed_releases;
		}

		int err = publish_sample();

		if (err != 0) {
			printk("Sampler publication failed (%d)\n", err);
		}

		if (IS_ENABLED(CONFIG_REFERENCE_SIM_INJECT_STALL) && !stall_injected &&
		    sequence == 3) {
			stall_injected = true;
			if (k_sem_take(&sampler_stop, K_MSEC(450)) == 0) {
				return;
			}
		}
		deadline = new_framework_periodic_next(&sampler_schedule);
	}
}

static int sim_sampler_start(const struct new_framework_node *node)
{
	ARG_UNUSED(node);
	int err = new_framework_periodic_init(&sampler_schedule, CONFIG_REFERENCE_SAMPLE_PERIOD_MS);

	if (err != 0) {
		return err;
	}

	k_sem_reset(&sampler_stop);
	k_thread_create(&sampler_thread, sampler_stack, K_THREAD_STACK_SIZEOF(sampler_stack),
			sampler_run, NULL, NULL, NULL, K_PRIO_PREEMPT(0), 0, K_NO_WAIT);
	sampler_started = true;
	return 0;
}

static void sim_sampler_stop(const struct new_framework_node *node)
{
	ARG_UNUSED(node);
	if (sampler_started) {
		k_sem_give(&sampler_stop);
		k_thread_join(&sampler_thread, K_FOREVER);
		sampler_started = false;
	}
}

NEW_FRAMEWORK_NODE_DEFINE(sim_sampler, 50, NULL, sim_sampler_start, sim_sampler_stop);
