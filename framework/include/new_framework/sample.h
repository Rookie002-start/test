#ifndef NEW_FRAMEWORK_SAMPLE_H_
#define NEW_FRAMEWORK_SAMPLE_H_

#include <stdint.h>

struct new_framework_sample {
	int32_t temperature_millicelsius;
	/* Set by the producer, incremented for each sample, and allowed to wrap. */
	uint32_t sequence;
	/* Monotonic uptime in milliseconds at the time of sampling. */
	int64_t sampled_at_ms;
};

/* Publish a copy from the single producer thread. Return 0 on success or a negative errno. */
int new_framework_sample_publish(const struct new_framework_sample *sample);

/*
 * Copy the most recently published sample. Intermediate samples may be overwritten.
 * Call from thread context. Return 0 on success or -ENODATA before the first
 * publication. Leave the output unchanged on error. Both functions return
 * -EINVAL for a null buffer.
 */
int new_framework_sample_read_latest(struct new_framework_sample *sample);

#endif /* NEW_FRAMEWORK_SAMPLE_H_ */
