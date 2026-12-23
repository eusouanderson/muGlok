#pragma once

#include <cstdint>

namespace platform
{
namespace mobile
{
	enum class ActiveInputDevice : uint8_t
	{
		Touch = 0,
		PhysicalMouse,
		PhysicalKeyboard
	};

	class MobileInputDevicePolicy
	{
	public:
		void OnTouchInput()
		{
			last_device_ = ActiveInputDevice::Touch;
		}

		void OnPhysicalMouseInput()
		{
			last_device_ = ActiveInputDevice::PhysicalMouse;
		}

		void OnPhysicalKeyboardInput()
		{
			last_device_ = ActiveInputDevice::PhysicalKeyboard;
		}

		ActiveInputDevice GetLastDevice() const
		{
			return last_device_;
		}

		bool ShouldShowTouchHud(
			bool hud_enabled,
			bool auto_hide_on_physical,
			bool manual_override) const
		{
			if (!hud_enabled)
			{
				return false;
			}
			if (manual_override || !auto_hide_on_physical)
			{
				return true;
			}
			return last_device_ == ActiveInputDevice::Touch;
		}

	private:
		ActiveInputDevice last_device_ = ActiveInputDevice::Touch;
	};
} // namespace mobile
} // namespace platform
