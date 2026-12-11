#ifndef NODEFLOW_SAMPLE_HPP_
#define NODEFLOW_SAMPLE_HPP_

#include <stdint.h>

namespace nodeflow {

struct Sample {
	int32_t temperature_millicelsius;
	/* Incremented by the producer. Wraparound is valid. */
	uint32_t sequence;
	/* Monotonic uptime in milliseconds at the time of sampling. */
	int64_t sampled_at_ms;
};

/* Publish a copy from the single producer thread. */
[[nodiscard]] int publish_sample(const Sample &sample) noexcept;

/* Read the latest full snapshot from thread context. Intermediate samples may be
 * overwritten. Before the first publication, return -ENODATA. On error the
 * output remains unchanged. Both functions return zero on success.
 */
[[nodiscard]] int read_latest_sample(Sample &sample) noexcept;

} // namespace nodeflow

#endif /* NODEFLOW_SAMPLE_HPP_ */
