#include <errno.h>
#include <inttypes.h>

#include "controller.hpp"
#include <new_framework/node.hpp>
#include <new_framework/periodic.hpp>
#include <new_framework/sample.hpp>
#include <zephyr/sys/printk.h>

using nodeflow::reference::ControlMode;
using nodeflow::reference::mode_for_sample;

static int sample_status(nodeflow::Sample &sample, int64_t &checked_at_ms) noexcept
{
	const int err = nodeflow::read_latest_sample(sample);

	checked_at_ms = k_uptime_get();
	if (err != 0) {
		return err;
	}
	if (sample.sampled_at_ms < 0 || sample.sampled_at_ms > checked_at_ms) {
		return -EINVAL;
	}
	if (checked_at_ms - sample.sampled_at_ms > CONFIG_REFERENCE_SAMPLE_MAX_AGE_MS) {
		return -ETIMEDOUT;
	}
	return 0;
}

int main(void)
{
	nodeflow::PeriodicSchedule check_schedule;
	nodeflow::Sample sample;
	auto previous_mode = ControlMode::preset;
	bool first_check = true;
	uint32_t sample_timeouts = 0;
	int64_t checked_at_ms;
	if (const int err = check_schedule.start(CONFIG_REFERENCE_CHECK_PERIOD_MS); err != 0) {
		return err;
	}
	if (const int err = nodeflow::start_nodes(); err != 0) {
		return err;
	}

	printk("NewFrameWork reference application started\n");
	while (true) {
		const auto previous_misses = check_schedule.missed_releases();
		const auto deadline = check_schedule.next();

		if (check_schedule.missed_releases() != previous_misses) {
			printk("Application check overrun: total=%" PRIu64 "\n",
			       check_schedule.missed_releases());
		}
		k_sleep(deadline);

		const int err = sample_status(sample, checked_at_ms);
		const auto mode = mode_for_sample(err == 0);

		if (first_check || mode != previous_mode) {
			if (mode == ControlMode::normal) {
				printk("Control state=NORMAL at=%" PRId64 " ms, sequence=%" PRIu32
				       ", temperature=%" PRId32 " mC, sampled_at=%" PRId64 " ms\n",
				       checked_at_ms, sample.sequence, sample.temperature_millicelsius,
				       sample.sampled_at_ms);
			} else if (err == -ETIMEDOUT) {
				++sample_timeouts;
				printk("Control state=PRESET at=%" PRId64
				       " ms, sample timeout, timeouts=%" PRIu32 "\n",
				       checked_at_ms, sample_timeouts);
			} else {
				printk("Control state=PRESET at=%" PRId64 " ms, sample error=%d\n",
				       checked_at_ms, err);
			}
			first_check = false;
			previous_mode = mode;
		}
	}
}
