#include <errno.h>

#include <new_framework/periodic.hpp>

namespace nodeflow {

int PeriodicSchedule::start(uint32_t period_ms) noexcept
{
	if (period_ms == 0) {
		return -EINVAL;
	}

	period_ticks_ = k_ms_to_ticks_ceil64(period_ms);
	next_release_ticks_ = k_uptime_ticks() + period_ticks_;
	missed_releases_ = 0;
	return 0;
}

k_timeout_t PeriodicSchedule::next() noexcept
{
	int64_t release = next_release_ticks_;
	const int64_t now = k_uptime_ticks();

	if (now > release) {
		/* Round up so a release at the current tick can still run. */
		const int64_t missed = 1 + (now - release - 1) / period_ticks_;

		release += missed * period_ticks_;
		missed_releases_ += missed;
	}

	next_release_ticks_ = release + period_ticks_;
	if (release == now) {
		return K_NO_WAIT;
	}
	return K_TIMEOUT_ABS_TICKS(release);
}

} // namespace nodeflow
