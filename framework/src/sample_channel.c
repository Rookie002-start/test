#include <errno.h>
#include <stdbool.h>
#include <stddef.h>

#include <new_framework/sample.h>
#include <zephyr/zbus/zbus.h>

struct sample_message {
	struct new_framework_sample sample;
	bool has_sample;
};

ZBUS_CHAN_DEFINE(new_framework_sample_channel, struct sample_message, NULL, NULL,
		 ZBUS_OBSERVERS_EMPTY, ZBUS_MSG_INIT(.has_sample = false));

int new_framework_sample_publish(const struct new_framework_sample *sample)
{
	if (sample == NULL) {
		return -EINVAL;
	}

	const struct sample_message message = {
		.sample = *sample,
		.has_sample = true,
	};

	return zbus_chan_pub(&new_framework_sample_channel, &message, K_FOREVER);
}

int new_framework_sample_read_latest(struct new_framework_sample *sample)
{
	struct sample_message message;
	int err;

	if (sample == NULL) {
		return -EINVAL;
	}

	err = zbus_chan_read(&new_framework_sample_channel, &message, K_FOREVER);
	if (err != 0) {
		return err;
	}
	if (!message.has_sample) {
		return -ENODATA;
	}

	*sample = message.sample;
	return 0;
}
