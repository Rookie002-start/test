#include <errno.h>

#include <new_framework/periodic.h>
#include <zephyr/ztest.h>

ZTEST(periodic, test_overrun_keeps_original_phase)
{
	struct new_framework_periodic schedule;

	zassert_equal(new_framework_periodic_init(&schedule, 0), -EINVAL);
	zassert_ok(new_framework_periodic_init(&schedule, 100));

	const int64_t first_release = schedule.next_release_ticks;
	const int64_t period = schedule.period_ticks;

	k_sleep(new_framework_periodic_next(&schedule));
	zassert_equal(k_uptime_ticks(), first_release);
	zassert_equal(schedule.missed_releases, 0);

	/* Finish the job between two of the original scheduled releases. */
	k_sleep(K_TIMEOUT_ABS_TICKS(first_release + 2 * period + period / 2));
	k_sleep(new_framework_periodic_next(&schedule));
	zassert_equal(k_uptime_ticks(), first_release + 3 * period);
	zassert_equal(schedule.missed_releases, 2);

	k_sleep(new_framework_periodic_next(&schedule));
	zassert_equal(k_uptime_ticks(), first_release + 4 * period);
	zassert_equal(schedule.missed_releases, 2);
}

ZTEST(periodic, test_due_release_is_immediate)
{
	struct new_framework_periodic schedule;

	zassert_ok(new_framework_periodic_init(&schedule, 100));
	const int64_t due = schedule.next_release_ticks + schedule.period_ticks;

	k_sleep(K_TIMEOUT_ABS_TICKS(due));
	zassert_true(K_TIMEOUT_EQ(new_framework_periodic_next(&schedule), K_NO_WAIT));
	zassert_equal(schedule.missed_releases, 1);
	zassert_equal(schedule.next_release_ticks, due + schedule.period_ticks);
}

ZTEST_SUITE(periodic, NULL, NULL, NULL, NULL, NULL);
