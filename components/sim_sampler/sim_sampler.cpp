#include <inttypes.h>

#include <new_framework/node.hpp>
#include <new_framework/periodic.hpp>
#include <new_framework/sample.hpp>
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>

K_THREAD_STACK_DEFINE(sampler_stack, 1536);
K_SEM_DEFINE(sampler_stop, 0, 1);

static constinit k_thread sampler_thread{};
static constinit nodeflow::PeriodicSchedule sampler_schedule{};
static constinit bool sampler_started{};

static constinit uint32_t sequence{};

static int publish_simulated_sample() noexcept
{
	const nodeflow::Sample sample{
		.temperature_millicelsius = 25000,
		.sequence = ++sequence,
		.sampled_at_ms = k_uptime_get(),
	};

	return nodeflow::publish_sample(sample);
}

static void sampler_run(void *, void *, void *) noexcept
{
	k_timeout_t deadline = K_NO_WAIT;
	uint64_t reported_misses = 0;
	bool stall_injected = false;

	constexpr bool inject_stall = IS_ENABLED(CONFIG_REFERENCE_SIM_INJECT_STALL);

	while (k_sem_take(&sampler_stop, deadline) != 0) {
		if (sampler_schedule.missed_releases() != reported_misses) {
			printk("Sampler overrun: skipped=%" PRIu64 ", total=%" PRIu64
			       ", resumed_at=%" PRId64 " ms\n",
			       sampler_schedule.missed_releases() - reported_misses,
			       sampler_schedule.missed_releases(), k_uptime_get());
			reported_misses = sampler_schedule.missed_releases();
		}

		if (const int err = publish_simulated_sample(); err != 0) {
			printk("Sampler publication failed (%d)\n", err);
		}

		if constexpr (inject_stall) {
			if (!stall_injected && sequence == 3) {
				stall_injected = true;
				if (k_sem_take(&sampler_stop, K_MSEC(450)) == 0) {
					return;
				}
			}
		}
		deadline = sampler_schedule.next();
	}
}

static int sim_sampler_start(const nodeflow::Node &) noexcept
{
	if (const int err = sampler_schedule.start(CONFIG_REFERENCE_SAMPLE_PERIOD_MS); err != 0) {
		return err;
	}

	k_sem_reset(&sampler_stop);
	k_thread_create(&sampler_thread, sampler_stack, K_THREAD_STACK_SIZEOF(sampler_stack),
			sampler_run, nullptr, nullptr, nullptr, K_PRIO_PREEMPT(0), 0, K_NO_WAIT);
	sampler_started = true;
	return 0;
}

static void sim_sampler_stop(const nodeflow::Node &) noexcept
{
	if (sampler_started) {
		k_sem_give(&sampler_stop);
		k_thread_join(&sampler_thread, K_FOREVER);
		sampler_started = false;
	}
}

NEW_FRAMEWORK_NODE_DEFINE(sim_sampler, 50, nullptr, sim_sampler_start, sim_sampler_stop);
