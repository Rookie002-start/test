#include <errno.h>

#include <new_framework/sample.hpp>
#include <zephyr/ztest.h>

ZTEST(sample_channel, test_latest_sample)
{
	nodeflow::Sample sample{
		.temperature_millicelsius = -1,
		.sequence = 9,
		.sampled_at_ms = -1,
	};

	zassert_equal(nodeflow::read_latest_sample(sample), -ENODATA);
	zassert_equal(sample.temperature_millicelsius, -1);
	zassert_equal(sample.sequence, 9);
	zassert_equal(sample.sampled_at_ms, -1);

	const nodeflow::Sample first{
		.temperature_millicelsius = 25000,
		.sequence = 1,
		.sampled_at_ms = 1,
	};

	zassert_ok(nodeflow::publish_sample(first));
	zassert_ok(nodeflow::read_latest_sample(sample));
	zassert_equal(sample.temperature_millicelsius, first.temperature_millicelsius);
	zassert_equal(sample.sequence, first.sequence);
	zassert_equal(sample.sampled_at_ms, first.sampled_at_ms);

	/* Two writes without a read must leave the latest full sample available. */
	const nodeflow::Sample previous{
		.temperature_millicelsius = 31000,
		.sequence = UINT32_MAX,
		.sampled_at_ms = INT64_C(4294967296),
	};
	const nodeflow::Sample latest{
		.temperature_millicelsius = -4000,
		.sequence = 0,
		.sampled_at_ms = previous.sampled_at_ms + 1,
	};

	zassert_ok(nodeflow::publish_sample(previous));
	zassert_ok(nodeflow::publish_sample(latest));
	zassert_ok(nodeflow::read_latest_sample(sample));
	zassert_equal(sample.temperature_millicelsius, latest.temperature_millicelsius);
	zassert_equal(sample.sequence, latest.sequence);
	zassert_equal(sample.sampled_at_ms, latest.sampled_at_ms);
}

ZTEST_SUITE(sample_channel, NULL, NULL, NULL, NULL, NULL);
