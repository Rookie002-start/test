#ifndef NODEFLOW_PERIODIC_HPP_
#define NODEFLOW_PERIODIC_HPP_

#include <stdint.h>
#include <zephyr/kernel.h>

namespace nodeflow {

class PeriodicSchedule {
public:
	/* Round the period up to kernel ticks. First release is one period later. */
	[[nodiscard]] int start(uint32_t period_ms) noexcept;

	/* Consume the next release. A release due now returns K_NO_WAIT.
	 * Earlier releases are skipped and counted. Keep each running schedule
	 * on its owning thread and call start() before next().
	 */
	[[nodiscard]] k_timeout_t next() noexcept;

	[[nodiscard]] int64_t period_ticks() const noexcept { return period_ticks_; }
	[[nodiscard]] int64_t next_release_ticks() const noexcept { return next_release_ticks_; }
	[[nodiscard]] uint64_t missed_releases() const noexcept { return missed_releases_; }

private:
	int64_t period_ticks_{};
	int64_t next_release_ticks_{};
	uint64_t missed_releases_{};
};

} // namespace nodeflow

#endif /* NODEFLOW_PERIODIC_HPP_ */
