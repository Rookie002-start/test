#ifndef NODEFLOW_REFERENCE_CONTROLLER_HPP_
#define NODEFLOW_REFERENCE_CONTROLLER_HPP_

#include <stdint.h>

namespace nodeflow::reference {

enum class ControlMode : uint8_t { preset, normal };

[[nodiscard]] constexpr ControlMode mode_for_sample(bool fresh) noexcept
{
	return fresh ? ControlMode::normal : ControlMode::preset;
}

} // namespace nodeflow::reference

#endif /* NODEFLOW_REFERENCE_CONTROLLER_HPP_ */
