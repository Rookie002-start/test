#include <errno.h>

#include <new_framework/periodic.h>

int new_framework_periodic_init(struct new_framework_periodic *schedule, uint32_t period_ms)
{
	if (schedule == NULL || period_ms == 0) {
		return -EINVAL;
	}

	schedule->period_ticks = k_ms_to_ticks_ceil64(period_ms);
	schedule->next_release_ticks = k_uptime_ticks() + schedule->period_ticks;
	schedule->missed_releases = 0;
	return 0;
}

k_timeout_t new_framework_periodic_next(struct new_framework_periodic *schedule)
{
	int64_t release = schedule->next_release_ticks;
	const int64_t now = k_uptime_ticks();
	int64_t lateness = now - release;

	if (lateness > 0) {
		/* Round up so a release at the current tick can still run. */
		int64_t missed = 1 + (lateness - 1) / schedule->period_ticks;

		release += missed * schedule->period_ticks;
		schedule->missed_releases += missed;
	}

	schedule->next_release_ticks = release + schedule->period_ticks;
	if (release == now) {
		return K_NO_WAIT;
	}
	return K_TIMEOUT_ABS_TICKS(release);
}
