#include <errno.h>

#include <new_framework/periodic.hpp>
#include <zephyr/ztest.h>

ZTEST(periodic, test_overrun_keeps_original_phase)
{
	nodeflow::PeriodicSchedule schedule;

	zassert_equal(schedule.start(0), -EINVAL);
	zassert_ok(schedule.start(100));

	const auto first_release = schedule.next_release_ticks();
	const auto period = schedule.period_ticks();

	k_sleep(schedule.next());
	zassert_equal(k_uptime_ticks(), first_release);
	zassert_equal(schedule.missed_releases(), 0);

	/* Finish the job between two of the original scheduled releases. */
	k_sleep(K_TIMEOUT_ABS_TICKS(first_release + 2 * period + period / 2));
	k_sleep(schedule.next());
	zassert_equal(k_uptime_ticks(), first_release + 3 * period);
	zassert_equal(schedule.missed_releases(), 2);

	k_sleep(schedule.next());
	zassert_equal(k_uptime_ticks(), first_release + 4 * period);
	zassert_equal(schedule.missed_releases(), 2);
}

ZTEST(periodic, test_due_release_is_immediate)
{
	nodeflow::PeriodicSchedule schedule;

	zassert_ok(schedule.start(100));
	const auto due = schedule.next_release_ticks() + schedule.period_ticks();

	k_sleep(K_TIMEOUT_ABS_TICKS(due));
	zassert_true(K_TIMEOUT_EQ(schedule.next(), K_NO_WAIT));
	zassert_equal(schedule.missed_releases(), 1);
	zassert_equal(schedule.next_release_ticks(), due + schedule.period_ticks());
}

ZTEST_SUITE(periodic, NULL, NULL, NULL, NULL, NULL);
