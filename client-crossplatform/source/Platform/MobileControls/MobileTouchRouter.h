#pragma once

#include "Platform/MobileControls/MobileControlsTypes.h"
#include "Platform/MobileControls/MobileGestureRecognizer.h"

namespace platform
{
namespace mobile
{
	using OwnerResolver = TouchRouteDecision(*)(int32_t pointer_id, float x, float y, void* user_data);

	class MobileTouchRouter
	{
	public:
		MobileTouchRouter();

		void SetOwnerResolver(OwnerResolver resolver, void* user_data);
		void SetGestureConfig(const GestureConfig& config);
		void SetLongPressRightClickEnabled(bool enabled);

		bool OnPointerDown(int32_t pointer_id, float x, float y, int64_t timestamp_ms);
		bool OnPointerMove(int32_t pointer_id, float x, float y, int64_t timestamp_ms);
		bool OnPointerUp(int32_t pointer_id, float x, float y, int64_t timestamp_ms);
		bool OnPointerCancel(int32_t pointer_id);
		void ReleaseAllPointers();

		void SetVirtualRightButton(bool down);
		void TriggerRightClickPulse(float x, float y);

		TouchMouseProjection ConsumeFrameMouseProjection();
		TouchMouseProjection ConsumeFrameMouseProjection(int64_t now_ms);

		int GetActivePointerCount() const;
		int GetOwnerPointerCount(TouchOwner owner) const;
		const TouchPointState* FindPointer(int32_t pointer_id) const;
		const TouchPointState* FindPointerByOwner(TouchOwner owner, int32_t owner_tag = -1) const;
		int32_t GetPrimaryPointerId() const;
		const TwoFingerGestureDelta& GetLastTwoFingerDelta() const;
		TwoFingerGestureDelta ConsumeTwoFingerCameraDelta();

		static bool IsMouseMappedOwner(TouchOwner owner);

	private:
		int FindSlotIndex(int32_t pointer_id) const;
		int FindFreeSlotIndex() const;
		void UpdateTwoFingerTracking();

		TouchPointState slots_[kMaxTouchPointers];
		OwnerResolver resolver_ = nullptr;
		void* resolver_user_data_ = nullptr;
		MobileGestureRecognizer gesture_recognizer_;
		bool long_press_right_click_enabled_ = true;

		int32_t primary_pointer_id_ = -1;
		bool has_primary_coords_ = false;
		float primary_x_ = 0.0f;
		float primary_y_ = 0.0f;
		int64_t last_event_time_ms_ = 0;

		bool pending_left_push_ = false;
		bool pending_left_pop_ = false;

		bool virtual_right_down_ = false;
		bool long_press_right_active_ = false;
		bool pending_right_push_ = false;
		bool pending_right_pop_ = false;
		bool pending_right_coords_ = false;
		float right_x_ = 0.0f;
		float right_y_ = 0.0f;
		TwoFingerGestureDelta pending_camera_delta_;
	};
} // namespace mobile
} // namespace platform
