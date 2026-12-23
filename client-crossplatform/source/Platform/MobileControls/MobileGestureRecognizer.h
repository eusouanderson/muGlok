#pragma once

#include "Platform/MobileControls/MobileControlsTypes.h"

namespace platform
{
namespace mobile
{
	class MobileGestureRecognizer
	{
	public:
		explicit MobileGestureRecognizer(const GestureConfig& config = GestureConfig{});

		void SetConfig(const GestureConfig& config);
		const GestureConfig& GetConfig() const;

		void OnPrimaryDown(int32_t pointer_id, float x, float y, int64_t timestamp_ms);
		void OnPrimaryMove(int32_t pointer_id, float x, float y, int64_t timestamp_ms);
		void OnPrimaryUp(int32_t pointer_id, float x, float y, int64_t timestamp_ms);
		void OnPrimaryCancel(int32_t pointer_id);
		void OnMultiTouchActive(bool active);

		void UpdateTwoFingerPointers(bool has_two_world_pointers, float x0, float y0, float x1, float y1);
		GestureFrameOutput ConsumeFrame(int64_t now_ms);
		void Reset();

		bool IsLongPressActive() const;
		const TwoFingerGestureDelta& GetLastTwoFingerDelta() const;

	private:
		GestureConfig config_;

		bool tracking_ = false;
		int32_t pointer_id_ = -1;
		float start_x_ = 0.0f;
		float start_y_ = 0.0f;
		float x_ = 0.0f;
		float y_ = 0.0f;
		int64_t down_time_ms_ = 0;
		bool moved_beyond_slop_ = false;
		bool multi_touch_suppressed_ = false;

		bool long_press_active_ = false;
		bool pending_long_press_released_ = false;
		float last_event_x_ = 0.0f;
		float last_event_y_ = 0.0f;

		bool has_last_tap_ = false;
		float last_tap_x_ = 0.0f;
		float last_tap_y_ = 0.0f;
		int64_t last_tap_time_ms_ = 0;
		bool pending_double_tap_ = false;
		float double_tap_x_ = 0.0f;
		float double_tap_y_ = 0.0f;

		bool two_finger_active_ = false;
		float prev_two_finger_dist_ = 0.0f;
		float prev_two_finger_angle_deg_ = 0.0f;
		TwoFingerGestureDelta pending_two_finger_;
		TwoFingerGestureDelta last_two_finger_;
	};
} // namespace mobile
} // namespace platform
