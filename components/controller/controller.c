#include "controller.h"

enum controller_mode controller_mode_for_sample(bool sample_is_fresh)
{
	return sample_is_fresh ? CONTROLLER_NORMAL : CONTROLLER_PRESET;
}
