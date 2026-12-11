#ifndef NEW_FRAMEWORK_PERIODIC_H_
#define NEW_FRAMEWORK_PERIODIC_H_

#include <stdint.h>
#include <zephyr/kernel.h>

struct new_framework_periodic {
	int64_t period_ticks;
	int64_t next_release_ticks;
	uint64_t missed_releases;
};

/* The first release is one period after init. A period rounds up to kernel ticks. */
int new_framework_periodic_init(struct new_framework_periodic *schedule, uint32_t period_ms);

/*
 * Consume the next release and return its absolute timeout for a Zephyr wait,
 * or K_NO_WAIT when the release is due at the current tick.
 * Releases strictly before the current tick are skipped and counted. Each
 * schedule is owned by one thread and must be initialized before use.
 */
k_timeout_t new_framework_periodic_next(struct new_framework_periodic *schedule);

#endif /* NEW_FRAMEWORK_PERIODIC_H_ */
