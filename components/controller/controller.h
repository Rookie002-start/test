#ifndef REFERENCE_CONTROLLER_H_
#define REFERENCE_CONTROLLER_H_

#include <stdbool.h>

enum controller_mode {
	CONTROLLER_PRESET,
	CONTROLLER_NORMAL,
};

enum controller_mode controller_mode_for_sample(bool sample_is_fresh);

#endif /* REFERENCE_CONTROLLER_H_ */
