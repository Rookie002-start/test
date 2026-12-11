#include <errno.h>

#include <new_framework/sample.h>
#include <zephyr/ztest.h>

ZTEST(sample_channel, test_latest_sample)
{
	struct new_framework_sample sample = {
		.temperature_millicelsius = -1,
		.sequence = 9,
		.sampled_at_ms = -1,
	};

	zassert_equal(new_framework_sample_publish(NULL), -EINVAL);
	zassert_equal(new_framework_sample_read_latest(NULL), -EINVAL);
	zassert_equal(new_framework_sample_read_latest(&sample), -ENODATA);
	zassert_equal(sample.temperature_millicelsius, -1);
	zassert_equal(sample.sequence, 9);
	zassert_equal(sample.sampled_at_ms, -1);

	const struct new_framework_sample first = {
		.temperature_millicelsius = 25000,
		.sequence = 1,
		.sampled_at_ms = 1,
	};

	zassert_ok(new_framework_sample_publish(&first));
	zassert_ok(new_framework_sample_read_latest(&sample));
	zassert_equal(sample.temperature_millicelsius, first.temperature_millicelsius);
	zassert_equal(sample.sequence, first.sequence);
	zassert_equal(sample.sampled_at_ms, first.sampled_at_ms);

	/* Two writes without a read must leave the latest full sample available. */
	const struct new_framework_sample previous = {
		.temperature_millicelsius = 31000,
		.sequence = UINT32_MAX,
		.sampled_at_ms = INT64_C(4294967296),
	};
	const struct new_framework_sample latest = {
		.temperature_millicelsius = -4000,
		.sequence = 0,
		.sampled_at_ms = previous.sampled_at_ms + 1,
	};

	zassert_ok(new_framework_sample_publish(&previous));
	zassert_ok(new_framework_sample_publish(&latest));
	zassert_ok(new_framework_sample_read_latest(&sample));
	zassert_equal(sample.temperature_millicelsius, latest.temperature_millicelsius);
	zassert_equal(sample.sequence, latest.sequence);
	zassert_equal(sample.sampled_at_ms, latest.sampled_at_ms);
}

ZTEST_SUITE(sample_channel, NULL, NULL, NULL, NULL, NULL);
