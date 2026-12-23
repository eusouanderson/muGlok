#include "Platform/MobileControls/MobileGestureRecognizer.h"

#include <cmath>

namespace platform
{
namespace mobile
{
	namespace
	{
		constexpr float kRadToDeg = 57.29577951308232f;

		float Distance(float x0, float y0, float x1, float y1)
		{
			const float dx = x1 - x0;
			const float dy = y1 - y0;
			return std::sqrt(dx * dx + dy * dy);
		}

		float NormalizeAngleDeltaDeg(float delta_deg)
		{
			while (delta_deg > 180.0f)
			{
				delta_deg -= 360.0f;
			}
			while (delta_deg < -180.0f)
			{
				delta_deg += 360.0f;
			}
			return delta_deg;
		}
	} // namespace

	MobileGestureRecognizer::MobileGestureRecognizer(const GestureConfig& config)
		: config_(config)
	{
	}

	void MobileGestureRecognizer::SetConfig(const GestureConfig& config)
	{
		config_ = config;
	}

	const GestureConfig& MobileGestureRecognizer::GetConfig() const
	{
		return config_;
	}

	void MobileGestureRecognizer::OnPrimaryDown(int32_t pointer_id, float x, float y, int64_t timestamp_ms)
	{
		if (pointer_id < 0)
		{
			return;
		}
		tracking_ = true;
		pointer_id_ = pointer_id;
		start_x_ = x;
		start_y_ = y;
		x_ = x;
		y_ = y;
		last_event_x_ = x;
		last_event_y_ = y;
		down_time_ms_ = timestamp_ms;
		moved_beyond_slop_ = false;
		multi_touch_suppressed_ = false;
		long_press_active_ = false;
	}

	void MobileGestureRecognizer::OnPrimaryMove(int32_t pointer_id, float x, float y, int64_t timestamp_ms)
	{
		(void)timestamp_ms;
		if (!tracking_ || pointer_id != pointer_id_)
		{
			return;
		}
		x_ = x;
		y_ = y;
		last_event_x_ = x;
		last_event_y_ = y;
		if (!moved_beyond_slop_ && Distance(start_x_, start_y_, x, y) > config_.move_slop_px)
		{
			moved_beyond_slop_ = true;
		}
	}

	void MobileGestureRecognizer::OnPrimaryUp(int32_t pointer_id, float x, float y, int64_t timestamp_ms)
	{
		if (!tracking_ || pointer_id != pointer_id_)
		{
			return;
		}
		x_ = x;
		y_ = y;
		last_event_x_ = x;
		last_event_y_ = y;

		if (!moved_beyond_slop_ && Distance(start_x_, start_y_, x, y) > config_.move_slop_px)
		{
			moved_beyond_slop_ = true;
		}

		if (long_press_active_)
		{
			long_press_active_ = false;
			pending_long_press_released_ = true;
			has_last_tap_ = false;
		}
		else if (!moved_beyond_slop_ && !multi_touch_suppressed_)
		{
			if (has_last_tap_
				&& (timestamp_ms - last_tap_time_ms_) >= 0
				&& (timestamp_ms - last_tap_time_ms_) <= config_.double_tap_window_ms
				&& Distance(last_tap_x_, last_tap_y_, x, y) <= config_.double_tap_slop_px)
			{
				pending_double_tap_ = true;
				double_tap_x_ = x;
				double_tap_y_ = y;
				has_last_tap_ = false;
			}
			else
			{
				has_last_tap_ = true;
				last_tap_x_ = x;
				last_tap_y_ = y;
				last_tap_time_ms_ = timestamp_ms;
			}
		}
		else
		{
			has_last_tap_ = false;
		}

		tracking_ = false;
		pointer_id_ = -1;
	}

	void MobileGestureRecognizer::OnPrimaryCancel(int32_t pointer_id)
	{
		if (!tracking_ || pointer_id != pointer_id_)
		{
			return;
		}
		tracking_ = false;
		pointer_id_ = -1;
		moved_beyond_slop_ = false;
		multi_touch_suppressed_ = false;
		long_press_active_ = false;
		pending_long_press_released_ = false;
		has_last_tap_ = false;
	}

	void MobileGestureRecognizer::OnMultiTouchActive(bool active)
	{
		if (active && tracking_ && !long_press_active_)
		{
			multi_touch_suppressed_ = true;
		}
	}

	void MobileGestureRecognizer::UpdateTwoFingerPointers(bool has_two_world_pointers, float x0, float y0, float x1, float y1)
	{
		if (!has_two_world_pointers)
		{
			two_finger_active_ = false;
			pending_two_finger_ = TwoFingerGestureDelta{};
			last_two_finger_ = TwoFingerGestureDelta{};
			return;
		}

		const float dx = x1 - x0;
		const float dy = y1 - y0;
		const float dist = std::sqrt(dx * dx + dy * dy);
		const float angle_deg = std::atan2(dy, dx) * kRadToDeg;
		const float center_x = (x0 + x1) * 0.5f;
		const float center_y = (y0 + y1) * 0.5f;

		if (!two_finger_active_)
		{
			two_finger_active_ = true;
			prev_two_finger_dist_ = dist;
			prev_two_finger_angle_deg_ = angle_deg;
			pending_two_finger_ = TwoFingerGestureDelta{};
			pending_two_finger_.active = true;
			pending_two_finger_.center_x = center_x;
			pending_two_finger_.center_y = center_y;
			last_two_finger_ = pending_two_finger_;
			return;
		}

		pending_two_finger_.active = true;
		pending_two_finger_.pinch_scale_delta += (dist - prev_two_finger_dist_);
		pending_two_finger_.rotation_deg_delta += NormalizeAngleDeltaDeg(angle_deg - prev_two_finger_angle_deg_);
		pending_two_finger_.center_x = center_x;
		pending_two_finger_.center_y = center_y;
		prev_two_finger_dist_ = dist;
		prev_two_finger_angle_deg_ = angle_deg;
		last_two_finger_ = pending_two_finger_;
	}

	GestureFrameOutput MobileGestureRecognizer::ConsumeFrame(int64_t now_ms)
	{
		GestureFrameOutput out;
		out.event_x = last_event_x_;
		out.event_y = last_event_y_;

		if (tracking_
			&& !long_press_active_
			&& !moved_beyond_slop_
			&& !multi_touch_suppressed_
			&& (now_ms - down_time_ms_) >= config_.long_press_ms)
		{
			long_press_active_ = true;
			out.long_press_triggered = true;
			out.event_x = x_;
			out.event_y = y_;
		}

		out.long_press_active = long_press_active_;

		if (pending_long_press_released_)
		{
			out.long_press_released = true;
			pending_long_press_released_ = false;
		}

		if (pending_double_tap_)
		{
			out.double_tap_triggered = true;
			out.event_x = double_tap_x_;
			out.event_y = double_tap_y_;
			pending_double_tap_ = false;
		}

		out.two_finger = pending_two_finger_;
		if (pending_two_finger_.active)
		{
			pending_two_finger_.pinch_scale_delta = 0.0f;
			pending_two_finger_.rotation_deg_delta = 0.0f;
		}

		return out;
	}

	void MobileGestureRecognizer::Reset()
	{
		tracking_ = false;
		pointer_id_ = -1;
		start_x_ = 0.0f;
		start_y_ = 0.0f;
		x_ = 0.0f;
		y_ = 0.0f;
		down_time_ms_ = 0;
		moved_beyond_slop_ = false;
		multi_touch_suppressed_ = false;
		long_press_active_ = false;
		pending_long_press_released_ = false;
		last_event_x_ = 0.0f;
		last_event_y_ = 0.0f;
		has_last_tap_ = false;
		last_tap_x_ = 0.0f;
		last_tap_y_ = 0.0f;
		last_tap_time_ms_ = 0;
		pending_double_tap_ = false;
		double_tap_x_ = 0.0f;
		double_tap_y_ = 0.0f;
		two_finger_active_ = false;
		prev_two_finger_dist_ = 0.0f;
		prev_two_finger_angle_deg_ = 0.0f;
		pending_two_finger_ = TwoFingerGestureDelta{};
		last_two_finger_ = TwoFingerGestureDelta{};
	}

	bool MobileGestureRecognizer::IsLongPressActive() const
	{
		return long_press_active_;
	}

	const TwoFingerGestureDelta& MobileGestureRecognizer::GetLastTwoFingerDelta() const
	{
		return last_two_finger_;
	}
} // namespace mobile
} // namespace platform
