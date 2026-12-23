#include "Platform/MobileControls/MobileTouchRouter.h"

namespace platform
{
namespace mobile
{
	MobileTouchRouter::MobileTouchRouter()
		: slots_{}
	{
	}

	void MobileTouchRouter::SetOwnerResolver(OwnerResolver resolver, void* user_data)
	{
		resolver_ = resolver;
		resolver_user_data_ = user_data;
	}

	void MobileTouchRouter::SetGestureConfig(const GestureConfig& config)
	{
		gesture_recognizer_.SetConfig(config);
	}

	void MobileTouchRouter::SetLongPressRightClickEnabled(bool enabled)
	{
		long_press_right_click_enabled_ = enabled;
	}

	bool MobileTouchRouter::IsMouseMappedOwner(TouchOwner owner)
	{
		return owner == TouchOwner::NativeUi || owner == TouchOwner::WorldTap;
	}

	int MobileTouchRouter::FindSlotIndex(int32_t pointer_id) const
	{
		if (pointer_id < 0)
		{
			return -1;
		}
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			if (slots_[i].active && slots_[i].pointer_id == pointer_id)
			{
				return i;
			}
		}
		return -1;
	}

	int MobileTouchRouter::FindFreeSlotIndex() const
	{
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			if (!slots_[i].active)
			{
				return i;
			}
		}
		return -1;
	}

	void MobileTouchRouter::UpdateTwoFingerTracking()
	{
		int found = 0;
		const TouchPointState* p0 = nullptr;
		const TouchPointState* p1 = nullptr;
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			if (!slots_[i].active)
			{
				continue;
			}
			if (slots_[i].owner == TouchOwner::WorldTap || slots_[i].owner == TouchOwner::WorldGesture)
			{
				if (found == 0)
				{
					p0 = &slots_[i];
				}
				else if (found == 1)
				{
					p1 = &slots_[i];
				}
				++found;
			}
		}

		if (found >= 2 && p0 != nullptr && p1 != nullptr)
		{
			gesture_recognizer_.UpdateTwoFingerPointers(true, p0->x, p0->y, p1->x, p1->y);
		}
		else
		{
			gesture_recognizer_.UpdateTwoFingerPointers(false, 0.0f, 0.0f, 0.0f, 0.0f);
		}
	}

	bool MobileTouchRouter::OnPointerDown(int32_t pointer_id, float x, float y, int64_t timestamp_ms)
	{
		if (pointer_id < 0)
		{
			return false;
		}
		last_event_time_ms_ = timestamp_ms;

		const int existing_index = FindSlotIndex(pointer_id);
		if (existing_index >= 0)
		{
			TouchPointState& slot = slots_[existing_index];
			slot.last_x = slot.x;
			slot.last_y = slot.y;
			slot.x = x;
			slot.y = y;
			slot.last_move_time_ms = timestamp_ms;
			if (pointer_id == primary_pointer_id_)
			{
				has_primary_coords_ = true;
				primary_x_ = x;
				primary_y_ = y;
				gesture_recognizer_.OnPrimaryMove(pointer_id, x, y, timestamp_ms);
			}
			UpdateTwoFingerTracking();
			return true;
		}

		const int free_index = FindFreeSlotIndex();
		if (free_index < 0)
		{
			return false;
		}

		TouchRouteDecision decision;
		if (resolver_ != nullptr)
		{
			decision = resolver_(pointer_id, x, y, resolver_user_data_);
		}

		TouchPointState& slot = slots_[free_index];
		slot = TouchPointState{};
		slot.active = true;
		slot.pointer_id = pointer_id;
		slot.owner = decision.owner;
		slot.owner_tag = decision.owner_tag;
		slot.start_x = x;
		slot.start_y = y;
		slot.x = x;
		slot.y = y;
		slot.last_x = x;
		slot.last_y = y;
		slot.down_time_ms = timestamp_ms;
		slot.last_move_time_ms = timestamp_ms;

		if (IsMouseMappedOwner(slot.owner) && primary_pointer_id_ < 0)
		{
			primary_pointer_id_ = pointer_id;
			has_primary_coords_ = true;
			primary_x_ = x;
			primary_y_ = y;
			pending_left_push_ = true;
			pending_left_pop_ = false;
			gesture_recognizer_.OnPrimaryDown(pointer_id, x, y, timestamp_ms);
		}
		else if (GetOwnerPointerCount(TouchOwner::WorldTap) + GetOwnerPointerCount(TouchOwner::WorldGesture) > 1)
		{
			gesture_recognizer_.OnMultiTouchActive(true);
		}

		UpdateTwoFingerTracking();
		return true;
	}

	bool MobileTouchRouter::OnPointerMove(int32_t pointer_id, float x, float y, int64_t timestamp_ms)
	{
		const int index = FindSlotIndex(pointer_id);
		if (index < 0)
		{
			return false;
		}
		last_event_time_ms_ = timestamp_ms;

		TouchPointState& slot = slots_[index];
		slot.last_x = slot.x;
		slot.last_y = slot.y;
		slot.x = x;
		slot.y = y;
		slot.last_move_time_ms = timestamp_ms;

		if (pointer_id == primary_pointer_id_)
		{
			has_primary_coords_ = true;
			primary_x_ = x;
			primary_y_ = y;
			gesture_recognizer_.OnPrimaryMove(pointer_id, x, y, timestamp_ms);
		}

		UpdateTwoFingerTracking();
		return true;
	}

	bool MobileTouchRouter::OnPointerUp(int32_t pointer_id, float x, float y, int64_t timestamp_ms)
	{
		const int index = FindSlotIndex(pointer_id);
		if (index < 0)
		{
			return false;
		}
		last_event_time_ms_ = timestamp_ms;

		if (pointer_id == primary_pointer_id_)
		{
			has_primary_coords_ = true;
			primary_x_ = x;
			primary_y_ = y;
			const bool was_long_press_right = long_press_right_active_ || gesture_recognizer_.IsLongPressActive();
			gesture_recognizer_.OnPrimaryUp(pointer_id, x, y, timestamp_ms);
			primary_pointer_id_ = -1;

			if (was_long_press_right)
			{
				pending_left_push_ = false;
				pending_left_pop_ = false;
				long_press_right_active_ = false;
				if (!virtual_right_down_)
				{
					pending_right_pop_ = true;
				}
			}
			else
			{
				pending_left_pop_ = true;
			}
		}

		slots_[index] = TouchPointState{};
		UpdateTwoFingerTracking();
		return true;
	}

	bool MobileTouchRouter::OnPointerCancel(int32_t pointer_id)
	{
		const int index = FindSlotIndex(pointer_id);
		if (index < 0)
		{
			return false;
		}

		if (pointer_id == primary_pointer_id_)
		{
			gesture_recognizer_.OnPrimaryCancel(pointer_id);
			primary_pointer_id_ = -1;
			pending_left_push_ = false;
			pending_left_pop_ = false;
			if (long_press_right_active_)
			{
				long_press_right_active_ = false;
				if (!virtual_right_down_)
				{
					pending_right_push_ = false;
					pending_right_pop_ = true;
				}
			}
		}

		slots_[index] = TouchPointState{};
		UpdateTwoFingerTracking();
		return true;
	}

	void MobileTouchRouter::ReleaseAllPointers()
	{
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			slots_[i] = TouchPointState{};
		}
		gesture_recognizer_.Reset();
		primary_pointer_id_ = -1;
		pending_left_push_ = false;
		pending_left_pop_ = false;
		virtual_right_down_ = false;
		long_press_right_active_ = false;
		pending_right_push_ = false;
		pending_right_pop_ = false;
		pending_right_coords_ = false;
		pending_camera_delta_ = TwoFingerGestureDelta{};
	}

	void MobileTouchRouter::SetVirtualRightButton(bool down)
	{
		if (down == virtual_right_down_)
		{
			return;
		}
		virtual_right_down_ = down;
		if (down)
		{
			pending_right_push_ = true;
			pending_right_pop_ = false;
		}
		else if (!long_press_right_active_)
		{
			pending_right_pop_ = true;
		}
	}

	void MobileTouchRouter::TriggerRightClickPulse(float x, float y)
	{
		pending_right_coords_ = true;
		right_x_ = x;
		right_y_ = y;
		pending_right_push_ = true;
		pending_right_pop_ = true;
	}

	TouchMouseProjection MobileTouchRouter::ConsumeFrameMouseProjection()
	{
		return ConsumeFrameMouseProjection(last_event_time_ms_);
	}

	TouchMouseProjection MobileTouchRouter::ConsumeFrameMouseProjection(int64_t now_ms)
	{
		const GestureFrameOutput gesture = gesture_recognizer_.ConsumeFrame(now_ms);
		pending_camera_delta_ = gesture.two_finger;
		if (gesture.two_finger.active)
		{
			pending_left_push_ = false;
			pending_left_pop_ = false;
		}
		if (long_press_right_click_enabled_)
		{
			if (gesture.long_press_triggered)
			{
				long_press_right_active_ = true;
				pending_left_push_ = false;
				pending_left_pop_ = false;
				pending_right_push_ = true;
				pending_right_pop_ = false;
			}
			if (gesture.long_press_released && long_press_right_active_)
			{
				long_press_right_active_ = false;
				if (!virtual_right_down_)
				{
					pending_right_pop_ = true;
				}
			}
		}

		TouchMouseProjection proj;
		proj.multi_touch_active = (GetActivePointerCount() > 1);
		proj.left_double_click = gesture.double_tap_triggered;

		if (pending_right_coords_)
		{
			proj.has_primary_pointer = true;
			proj.x = right_x_;
			proj.y = right_y_;
			if (!pending_right_push_ && !pending_right_pop_)
			{
				pending_right_coords_ = false;
			}
		}
		else
		{
			proj.has_primary_pointer = (primary_pointer_id_ >= 0) || has_primary_coords_;
			proj.x = primary_x_;
			proj.y = primary_y_;
		}
		proj.primary_pointer_id = primary_pointer_id_;

		if (pending_right_push_)
		{
			proj.right_down = true;
			proj.right_push = true;
			proj.right_pop = false;
			pending_right_push_ = false;
		}
		else if (pending_right_pop_)
		{
			proj.right_down = false;
			proj.right_push = false;
			proj.right_pop = true;
			pending_right_pop_ = false;
			pending_right_coords_ = false;
		}
		else
		{
			proj.right_down = virtual_right_down_ || long_press_right_active_;
			proj.right_push = false;
			proj.right_pop = false;
		}

		// Attack() in ZzzInterface.cpp requires !(MouseLButtonPush || MouseLButton) when casting skills.
		// Also suppress left-click movement while two-finger camera gesture is active on world.
		const bool suppress_left = gesture.two_finger.active || proj.right_down || proj.right_push || proj.right_pop || long_press_right_active_ || virtual_right_down_;
		if (suppress_left)
		{
			proj.left_down = false;
			proj.left_push = false;
			proj.left_pop = false;
		}
		else if (pending_left_push_)
		{
			proj.left_down = true;
			proj.left_push = true;
			proj.left_pop = false;
			pending_left_push_ = false;
		}
		else if (pending_left_pop_)
		{
			proj.left_down = false;
			proj.left_push = false;
			proj.left_pop = true;
			pending_left_pop_ = false;
		}
		else
		{
			proj.left_down = (primary_pointer_id_ >= 0);
			proj.left_push = false;
			proj.left_pop = false;
		}

		return proj;
	}

	int MobileTouchRouter::GetActivePointerCount() const
	{
		int count = 0;
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			if (slots_[i].active)
			{
				++count;
			}
		}
		return count;
	}

	int MobileTouchRouter::GetOwnerPointerCount(TouchOwner owner) const
	{
		int count = 0;
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			if (slots_[i].active && slots_[i].owner == owner)
			{
				++count;
			}
		}
		return count;
	}

	const TouchPointState* MobileTouchRouter::FindPointer(int32_t pointer_id) const
	{
		const int index = FindSlotIndex(pointer_id);
		return index >= 0 ? &slots_[index] : nullptr;
	}

	const TouchPointState* MobileTouchRouter::FindPointerByOwner(TouchOwner owner, int32_t owner_tag) const
	{
		for (int i = 0; i < kMaxTouchPointers; ++i)
		{
			if (slots_[i].active && slots_[i].owner == owner)
			{
				if (owner_tag < 0 || slots_[i].owner_tag == owner_tag)
				{
					return &slots_[i];
				}
			}
		}
		return nullptr;
	}

	int32_t MobileTouchRouter::GetPrimaryPointerId() const
	{
		return primary_pointer_id_;
	}

	const TwoFingerGestureDelta& MobileTouchRouter::GetLastTwoFingerDelta() const
	{
		return gesture_recognizer_.GetLastTwoFingerDelta();
	}

	TwoFingerGestureDelta MobileTouchRouter::ConsumeTwoFingerCameraDelta()
	{
		const TwoFingerGestureDelta out = pending_camera_delta_;
		pending_camera_delta_ = TwoFingerGestureDelta{};
		return out;
	}
} // namespace mobile
} // namespace platform
