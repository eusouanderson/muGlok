#pragma once

#include <cstdint>

namespace platform
{
namespace mobile
{
	constexpr int kMaxTouchPointers = 10;

	enum class TouchOwner : uint8_t
	{
		None = 0,
		HudJoystick,
		HudButton,
		NativeUi,
		WorldGesture,
		WorldTap
	};

	struct TouchRect
	{
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

		bool Contains(float px, float py) const
		{
			return width > 0.0f
				&& height > 0.0f
				&& px >= x
				&& px <= (x + width)
				&& py >= y
				&& py <= (y + height);
		}
	};

	struct TouchPointState
	{
		bool active = false;
		int32_t pointer_id = -1;
		TouchOwner owner = TouchOwner::None;
		int32_t owner_tag = -1;
		float start_x = 0.0f;
		float start_y = 0.0f;
		float x = 0.0f;
		float y = 0.0f;
		float last_x = 0.0f;
		float last_y = 0.0f;
		int64_t down_time_ms = 0;
		int64_t last_move_time_ms = 0;
	};

	struct TouchRouteDecision
	{
		TouchOwner owner = TouchOwner::WorldTap;
		int32_t owner_tag = -1;
		bool consumed = false;
	};

	struct TouchMouseProjection
	{
		bool has_primary_pointer = false;
		int32_t primary_pointer_id = -1;
		float x = 0.0f;
		float y = 0.0f;
		bool left_down = false;
		bool left_push = false;
		bool left_pop = false;
		bool right_down = false;
		bool right_push = false;
		bool right_pop = false;
		bool left_double_click = false;
		bool multi_touch_active = false;
	};

	struct GestureConfig
	{
		int64_t long_press_ms = 350;
		float move_slop_px = 14.0f;
		int64_t double_tap_window_ms = 300;
		float double_tap_slop_px = 24.0f;
	};

	struct TwoFingerGestureDelta
	{
		bool active = false;
		float pinch_scale_delta = 0.0f;
		float rotation_deg_delta = 0.0f;
		float center_x = 0.0f;
		float center_y = 0.0f;
	};

	struct GestureFrameOutput
	{
		bool long_press_triggered = false;
		bool long_press_active = false;
		bool long_press_released = false;
		bool double_tap_triggered = false;
		float event_x = 0.0f;
		float event_y = 0.0f;
		TwoFingerGestureDelta two_finger;
	};
} // namespace mobile
} // namespace platform
