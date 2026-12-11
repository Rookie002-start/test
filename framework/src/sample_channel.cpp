#include <errno.h>

#include <new_framework/sample.hpp>
#include <zephyr/zbus/zbus.h>

namespace nodeflow {
namespace {

struct SampleMessage {
	Sample sample;
	bool has_sample;
};

/* A private snapshot channel with no observers. The claim protects the data and
 * validity bit together and lets readers and writers copy the sample directly.
 */
ZBUS_CHAN_DEFINE(nodeflow_sample_channel, SampleMessage, nullptr, nullptr,
		 ZBUS_OBSERVERS_EMPTY, ZBUS_MSG_INIT(.sample = {}, .has_sample = false));

class SampleClaim {
public:
	SampleClaim() noexcept : status_{zbus_chan_claim(&nodeflow_sample_channel, K_FOREVER)} {}
	SampleClaim(const SampleClaim &) = delete;
	SampleClaim &operator=(const SampleClaim &) = delete;

	~SampleClaim() noexcept
	{
		if (status_ == 0) {
			zbus_chan_finish(&nodeflow_sample_channel);
		}
	}

	int status() const noexcept { return status_; }
	SampleMessage &message() const noexcept
	{
		return *static_cast<SampleMessage *>(zbus_chan_msg(&nodeflow_sample_channel));
	}

private:
	int status_;
};

} // namespace

int publish_sample(const Sample &sample) noexcept
{
	const SampleClaim claim;
	if (claim.status() != 0) {
		return claim.status();
	}
	auto &message = claim.message();
	message.sample = sample;
	message.has_sample = true;
	return 0;
}

int read_latest_sample(Sample &sample) noexcept
{
	const SampleClaim claim;
	if (claim.status() != 0) {
		return claim.status();
	}
	const auto &message = claim.message();
	if (!message.has_sample) {
		return -ENODATA;
	}
	sample = message.sample;
	return 0;
}

} // namespace nodeflow
