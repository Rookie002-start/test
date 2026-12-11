#include <errno.h>
#include <inttypes.h>

#include "controller.h"
#include <new_framework/node.h>
#include <new_framework/periodic.h>
#include <new_framework/sample.h>
#include <zephyr/sys/printk.h>

static int sample_status(struct new_framework_sample *sample, int64_t *checked_at_ms)
{
	int err = new_framework_sample_read_latest(sample);

	*checked_at_ms = k_uptime_get();
	if (err != 0) {
		return err;
	}
	if (sample->sampled_at_ms < 0 || sample->sampled_at_ms > *checked_at_ms) {
		return -EINVAL;
	}
	if (*checked_at_ms - sample->sampled_at_ms > CONFIG_REFERENCE_SAMPLE_MAX_AGE_MS) {
		return -ETIMEDOUT;
	}
	return 0;
}

int main(void)
{
	struct new_framework_periodic check_schedule;
	struct new_framework_sample sample;
	enum controller_mode previous_mode = CONTROLLER_PRESET;
	bool first_check = true;
	uint32_t sample_timeouts = 0;
	int64_t checked_at_ms;
	int err = new_framework_periodic_init(&check_schedule, CONFIG_REFERENCE_CHECK_PERIOD_MS);

	if (err != 0) {
		return err;
	}
	err = new_framework_nodes_start();
	if (err != 0) {
		return err;
	}

	printk("NewFrameWork reference application started\n");
	while (true) {
		uint64_t previous_misses = check_schedule.missed_releases;
		k_timeout_t deadline = new_framework_periodic_next(&check_schedule);

		if (check_schedule.missed_releases != previous_misses) {
			printk("Application check overrun: total=%" PRIu64 "\n",
			       check_schedule.missed_releases);
		}
		k_sleep(deadline);

		err = sample_status(&sample, &checked_at_ms);
		enum controller_mode mode = controller_mode_for_sample(err == 0);

		if (first_check || mode != previous_mode) {
			if (mode == CONTROLLER_NORMAL) {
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
